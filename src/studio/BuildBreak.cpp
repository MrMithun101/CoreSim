#include <algorithm>
#include <cmath>
#include <coresim/studio/BuildBreak.hpp>
#include <limits>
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
BuildBreak::BuildBreak(World& world, Mode mode) : world_(world), mode_(mode) {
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
    if (mode_ == Mode::protect_core) {
        box(world_, {0, .5F, 0}, {.5F, .5F, .5F}, 0, Finish::plastic);
        rebuild();
    }
}
void BuildBreak::require(Phase p) const {
    if (phase_ != p)
        throw std::logic_error("Action unavailable in this phase");
}
int BuildBreak::height(int x, int z) const {
    return static_cast<int>(std::count(layout_.begin(), layout_.end(), glm::ivec2(x, z)));
}
std::optional<BuildBreak::Placement> BuildBreak::placement(glm::vec3 origin,
                                                           glm::vec3 direction) const {
    if (phase_ != Phase::build)
        return {};
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(origin[i]) || !std::isfinite(direction[i]))
            return {};
    const float length = glm::length(direction);
    if (!std::isfinite(length) || length < 1e-6F)
        return {};
    direction /= length;
    float nearest = std::numeric_limits<float>::infinity();
    std::optional<glm::ivec2> column;
    // Authored blocks are axis-aligned during build. Use their actual extents so
    // side faces select the visible column instead of the floor behind it.
    for (std::size_t index = 0; index < blocks_.size(); ++index) {
        const auto center = world_.transform(blocks_[index])->position;
        float enter = 0, leave = std::numeric_limits<float>::infinity();
        for (int axis = 0; axis < 3; ++axis) {
            const float low = center[axis] - .5F, high = center[axis] + .5F;
            if (std::abs(direction[axis]) < 1e-6F) {
                if (origin[axis] < low || origin[axis] > high) {
                    leave = -1;
                    break;
                }
            } else {
                float a = (low - origin[axis]) / direction[axis],
                      b = (high - origin[axis]) / direction[axis];
                if (a > b)
                    std::swap(a, b);
                enter = std::max(enter, a);
                leave = std::min(leave, b);
            }
        }
        if (enter <= leave && leave >= 0 && enter < nearest) {
            nearest = enter;
            column = layout_[index];
        }
    }
    if (direction.y < -1e-6F && origin.y >= 0) {
        const float t = -origin.y / direction.y;
        if (t < nearest) {
            const auto p = origin + direction * t;
            // Bound conversion before rounding: rays far beyond the arena are not targets.
            if (std::abs(p.x) > 4 || std::abs(p.z) > 4)
                return {};
            column = glm::ivec2(static_cast<int>(std::round(p.x / 1.02F)),
                                static_cast<int>(std::round(p.z / 1.02F)));
        }
    }
    if (!column)
        return {};
    const int x = column->x, z = column->y, h = height(x, z);
    const char* why = nullptr;
    if (!cell(x, z))
        why = "Outside foundation";
    else if (mode_ == Mode::protect_core && x == 0 && z == 0)
        why = "Core pedestal: build around it";
    else if (layout_.size() >= block_budget)
        why = "20-block budget reached";
    else if (h >= 8)
        why = "Maximum 8 blocks per column";
    return Placement{x,
                     z,
                     {static_cast<float>(x) * 1.02F, .501F + 1.002F * static_cast<float>(h),
                      static_cast<float>(z) * 1.02F},
                     why};
}
void BuildBreak::remember() {
    // Bound memory even when a player repeatedly clears/rebuilds a structure.
    if (undo_.size() == 128)
        undo_.erase(undo_.begin());
    undo_.push_back(layout_);
}
void BuildBreak::undo() {
    require(Phase::build);
    if (undo_.empty())
        return;
    layout_ = std::move(undo_.back());
    undo_.pop_back();
    rebuild();
    message_.clear();
}
void BuildBreak::rebuild() {
    for (auto id : blocks_)
        world_.destroy(id);
    for (auto id : projectiles_)
        world_.destroy(id);
    blocks_.clear();
    projectiles_.clear();
    if (mode_ == Mode::protect_core) {
        world_.destroy(core_);
        core_ = box(world_, {0, 1.451F, 0}, {.45F, .45F, .45F}, 1.25F, Finish::plastic);
        core_lost_ = false;
        round_winner_ = 0;
    }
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
    if ((mode_ == Mode::protect_core && x == 0 && z == 0) || !cell(x, z) || layout_.size() >= block_budget || height(x, z) >= 8)
        throw std::invalid_argument("Use a foundation cell, at most 20 blocks and 8 per column");
    remember();
    layout_.push_back({x, z});
    rebuild();
    message_.clear();
}
void BuildBreak::remove(int x, int z) {
    require(Phase::build);
    auto it = std::find(layout_.rbegin(), layout_.rend(), glm::ivec2(x, z));
    if (it != layout_.rend()) {
        remember();
        layout_.erase(std::next(it).base());
        rebuild();
    }
}
void BuildBreak::clear() {
    require(Phase::build);
    if (layout_.empty())
        return;
    remember();
    layout_.clear();
    rebuild();
    message_.clear();
}
void BuildBreak::starter() {
    require(Phase::build);
    remember();
    layout_.clear();
    if (mode_ == Mode::protect_core) {
        // Two-high perimeter, then reinforce the wall facing the launcher.
        for (int y = 0; y < 2; ++y)
            for (int x = -1; x <= 1; ++x)
                for (int z = -1; z <= 1; ++z)
                    if (x || z) layout_.push_back({x, z});
        for (int z = -2; z <= 1; ++z) layout_.push_back({-2, z});
    } else {
        for (int y = 0; y < 5; ++y)
            for (int x = 0; x < 2; ++x)
                for (int z = 0; z < 2; ++z) layout_.push_back({x, z});
    }
    rebuild();
}
bool BuildBreak::block_outside(Entity entity) const {
    // One predicate drives the score, live counter, and visual feedback.
    if (std::find(blocks_.begin(), blocks_.end(), entity) == blocks_.end())
        return false;
    const auto* transform = world_.transform(entity);
    if (!transform)
        return false;
    const auto p = transform->position;
    return !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) ||
           std::abs(p.x) > 2.75F || std::abs(p.z) > 2.75F || p.y < -.5F;
}
int BuildBreak::outside() const {
    return static_cast<int>(std::count_if(blocks_.begin(), blocks_.end(),
                                          [&](Entity id) { return block_outside(id); }));
}
void BuildBreak::start_attack() {
    require(Phase::build);
    // Equal budgets prevent winning by submitting an almost-empty structure.
    if (layout_.size() != block_budget)
        throw std::logic_error("Place all 20 blocks before handing over");
    round_start_scores_ = scores_;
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
    if (mode_ == Mode::protect_core && phase_ == Phase::flight && !core_lost_ && core_displaced()) {
        core_lost_ = true;
        remaining_ = .35F; // Short simulated aftermath; the browser presents it in slow motion.
        return;
    }
    remaining_ = std::max(0.F, remaining_ - seconds);
    if (remaining_ > 0)
        return;
    if (phase_ == Phase::settle) {
        const bool unstable =
            (mode_ == Mode::protect_core && core_displaced()) || outside() != 0 || std::any_of(blocks_.begin(), blocks_.end(), [&](Entity id) {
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
    } else if (mode_ == Mode::protect_core && core_lost_)
        finish_core_round(attacker());
    else if (shots_ < shot_budget)
        phase_ = Phase::aim;
    else if (mode_ == Mode::protect_core)
        finish_core_round(builder());
    else {
        scores_[static_cast<std::size_t>(attacker() - 1)] = outside();
        phase_ = Phase::result;
    }
}
bool BuildBreak::core_displaced() const {
    const auto* t = world_.transform(core_);
    if (!t) return true;
    const auto p = t->position;
    // Center crosses the pedestal's safety boundary or drops below its top.
    return !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z) ||
           std::abs(p.x) > .8F || std::abs(p.z) > .8F || p.y < 1.F;
}
void BuildBreak::finish_core_round(int winner) {
    round_winner_ = winner;
    ++scores_[static_cast<std::size_t>(winner - 1)];
    phase_ = Phase::result;
    remaining_ = 0;
}
void BuildBreak::retry_defense() {
    require(Phase::result);
    if (mode_ != Mode::protect_core) throw std::logic_error("Retry is a Protect the Core action");
    scores_ = round_start_scores_;
    shots_ = 0;
    remaining_ = 0;
    phase_ = Phase::build;
    undo_.clear();
    rebuild();
    message_ = "Defense restored. Improve it, then hand over again.";
}
void BuildBreak::swap_roles() {
    require(Phase::result);
    if (round_ != 0)
        throw std::logic_error("Match complete; start a new match");
    undo_.clear();
    round_ = 1;
    phase_ = Phase::build;
    shots_ = 0;
    remaining_ = 0;
    layout_.clear();
    rebuild();
    message_.clear();
}
void BuildBreak::restart() {
    undo_.clear();
    round_ = shots_ = 0;
    scores_ = {};
    round_start_scores_ = {};
    phase_ = Phase::build;
    remaining_ = 0;
    layout_.clear();
    rebuild();
    message_.clear();
}
} // namespace coresim
