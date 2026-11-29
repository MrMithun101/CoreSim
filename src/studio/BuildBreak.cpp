#include <algorithm>
#include <cmath>
#include <coresim/studio/BuildBreak.hpp>
#include <stdexcept>
namespace coresim {
namespace {
Entity box(World& world, glm::vec3 p, glm::vec3 scale, float mass, Finish finish) {
    auto id = world.create();
    Transform t;
    t.position = p;
    t.scale = scale;
    world.set_transform(id, t);
    world.set_mesh(id, {MeshKind::cube, finish});
    world.set_collider(id, BoxCollider(scale));
    world.set_rigid_body(id, RigidBody(mass, .04F, .75F));
    return id;
}
bool cell(int x, int z) { return x >= -2 && x <= 2 && z >= -2 && z <= 2; }
} // namespace
BuildBreak::BuildBreak(World& world) : world_(world) {
    const auto ground = box(world_, {0, -.25F, 0}, {18, .25F, 14}, 0, Finish::concrete);
    world_.set_collider(ground, PlaneCollider({0, 1, 0}, .25F));
    // Visual foundation strips have no collider: the line is a scoring boundary, not a wall.
    for (int side : {-1, 1}) {
        auto a = box(world_, {static_cast<float>(side) * 2.75F, .012F, 0}, {.035F, .012F, 2.78F}, 0,
                     Finish::plastic);
        auto b = box(world_, {0, .012F, static_cast<float>(side) * 2.75F}, {2.78F, .012F, .035F}, 0,
                     Finish::plastic);
        world_.remove_collider(a);
        world_.remove_collider(b);
    }
}
void BuildBreak::require(Phase p) const {
    if (phase_ != p)
        throw std::logic_error("Action unavailable in this phase");
}
int BuildBreak::height(int x, int z) const {
    return static_cast<int>(std::count(layout_.begin(), layout_.end(), glm::ivec2(x, z)));
}
void BuildBreak::rebuild() {
    for (auto id : blocks_)
        world_.destroy(id);
    for (auto id : projectiles_)
        world_.destroy(id);
    blocks_.clear();
    projectiles_.clear();
    std::array<int, 25> heights{};
    for (auto c : layout_) {
        auto& h = heights[static_cast<std::size_t>((c.y + 2) * 5 + c.x + 2)];
        blocks_.push_back(
            box(world_,
                {static_cast<float>(c.x) * 1.02F, .501F + 1.002F * static_cast<float>(h++),
                 static_cast<float>(c.y) * 1.02F},
                {.5F, .5F, .5F}, 1.25F, Finish::wood));
    }
}
void BuildBreak::add(int x, int z) {
    require(Phase::build);
    if (!cell(x, z) || layout_.size() >= block_budget || height(x, z) >= 8)
        throw std::invalid_argument("Use a foundation cell, at most 20 blocks and 8 per column");
    layout_.push_back({x, z});
    rebuild();
    message_.clear();
}
void BuildBreak::remove(int x, int z) {
    require(Phase::build);
    auto it = std::find(layout_.rbegin(), layout_.rend(), glm::ivec2(x, z));
    if (it != layout_.rend()) {
        layout_.erase(std::next(it).base());
        rebuild();
    }
}
void BuildBreak::clear() {
    require(Phase::build);
    layout_.clear();
    rebuild();
    message_.clear();
}
void BuildBreak::starter() {
    clear();
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 2; ++x)
            for (int z = 0; z < 2; ++z)
                layout_.push_back({x, z});
    rebuild();
}
int BuildBreak::outside() const {
    return static_cast<int>(std::count_if(blocks_.begin(), blocks_.end(), [&](Entity id) {
        const auto p = world_.transform(id)->position;
        return !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) ||
               std::abs(p.x) > 2.75F || std::abs(p.z) > 2.75F || p.y < -.5F;
    }));
}
void BuildBreak::start_attack() {
    require(Phase::build);
    // Equal budgets prevent winning by submitting an almost-empty structure.
    if (layout_.size() != block_budget)
        throw std::logic_error("Place all 20 blocks before handing over");
    phase_ = Phase::settle;
    remaining_ = 3;
    message_.clear();
}
void BuildBreak::fire(float yaw, float elevation, float speed) {
    require(Phase::aim);
    if (!std::isfinite(yaw) || !std::isfinite(elevation) || !std::isfinite(speed) || yaw < -25 ||
        yaw > 25 || elevation < 0 || elevation > 35 || speed < 8 || speed > 22 ||
        shots_ >= shot_budget)
        throw std::invalid_argument("Shot must use the allowed aim and power range");
    auto id = world_.create();
    Transform t;
    t.position = {-9, 1.5F, 0};
    t.scale = glm::vec3(.55F);
    world_.set_transform(id, t);
    world_.set_mesh(id, {MeshKind::sphere, Finish::steel});
    world_.set_collider(id, SphereCollider(.55F));
    RigidBody body(10, .12F, .5F);
    const float y = glm::radians(yaw), e = glm::radians(elevation);
    body.velocity =
        speed * glm::vec3(std::cos(e) * std::cos(y), std::sin(e), std::cos(e) * std::sin(y));
    world_.set_rigid_body(id, body);
    projectiles_.push_back(id);
    ++shots_;
    phase_ = Phase::flight;
    remaining_ = 6;
}
void BuildBreak::after_step(float seconds) {
    if (!std::isfinite(seconds) || seconds < 0)
        throw std::invalid_argument("Invalid game timestep");
    if (!running())
        return;
    remaining_ = std::max(0.F, remaining_ - seconds);
    if (remaining_ > 0)
        return;
    if (phase_ == Phase::settle) {
        const bool unstable =
            outside() != 0 || std::any_of(blocks_.begin(), blocks_.end(), [&](Entity id) {
                const auto& b = *world_.rigid_body(id);
                return !std::isfinite(glm::length(b.velocity)) || glm::length(b.velocity) > .35F ||
                       glm::length(b.angular_velocity) > .35F;
            });
        if (unstable) {
            phase_ = Phase::build;
            rebuild();
            message_ = "Structure did not settle. Try a wider, lower build.";
            return;
        }
        phase_ = Phase::aim;
    } else if (shots_ < shot_budget)
        phase_ = Phase::aim;
    else {
        scores_[static_cast<std::size_t>(attacker() - 1)] = outside();
        phase_ = Phase::result;
    }
}
void BuildBreak::swap_roles() {
    require(Phase::result);
    if (round_ != 0)
        throw std::logic_error("Match complete; start a new match");
    round_ = 1;
    phase_ = Phase::build;
    shots_ = 0;
    remaining_ = 0;
    layout_.clear();
    rebuild();
    message_.clear();
}
void BuildBreak::restart() {
    round_ = shots_ = 0;
    scores_ = {};
    phase_ = Phase::build;
    remaining_ = 0;
    layout_.clear();
    rebuild();
    message_.clear();
}
} // namespace coresim
