#include <algorithm>
#include <cmath>
#include <coresim/physics/PhysicsSystem.hpp>
#include <coresim/studio/BuildBreak.hpp>
#include <emscripten/bind.h>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <vector>

namespace {
using emscripten::val;
coresim::World world;
coresim::BuildBreak game(world);
coresim::PhysicsSystem physics;
constexpr double step = 1.0 / 120.0;
double accumulator{}, dropped{};
unsigned ticks{};
glm::mat4 vp(1);
glm::vec3 eye{};
bool camera_ready{};

val state() {
    auto s = val::object();
    s.set("phase", static_cast<int>(game.phase()));
    s.set("blocks", game.blocks().size());
    s.set("round", game.round());
    s.set("builder", game.builder());
    s.set("attacker", game.attacker());
    s.set("shots", game.shots());
    s.set("remaining", game.remaining());
    s.set("outside", game.outside());
    s.set("score1", game.score(1));
    s.set("score2", game.score(2));
    s.set("undo", game.can_undo());
    s.set("message", game.message());
    s.set("ticks", ticks);
    s.set("droppedSeconds", dropped);
    return s;
}
void tick(double seconds) {
    if (!std::isfinite(seconds) || seconds < 0)
        return;
    if (!game.running()) {
        accumulator = 0;
        return;
    }
    // No background-tab catch-up spiral. Simulation seconds still govern shots.
    dropped += std::max(0.0, seconds - .1);
    accumulator += std::min(seconds, .1);
    physics.enable_rest(true);
    int count = 0;
    while (accumulator >= step && count++ < 12 && game.running()) {
        physics.step(world, static_cast<float>(step)); // No worker pool on web.
        game.after_step(static_cast<float>(step));
        accumulator -= step;
        ++ticks;
    }
    if (!game.running())
        accumulator = 0;
}
std::string action(const std::string& name, float a, float b, float c) {
    try {
        if (name == "add" || name == "remove") {
            if (!std::isfinite(a) || !std::isfinite(b) || std::abs(a) > 2 || std::abs(b) > 2 ||
                std::floor(a) != a || std::floor(b) != b)
                return "Select a foundation cell";
            if (name == "add")
                game.add(static_cast<int>(a), static_cast<int>(b));
            else
                game.remove(static_cast<int>(a), static_cast<int>(b));
        } else if (name == "starter")
            game.starter();
        else if (name == "clear")
            game.clear();
        else if (name == "undo")
            game.undo();
        else if (name == "attack")
            game.start_attack();
        else if (name == "fire")
            game.fire(a, b, c);
        else if (name == "swap")
            game.swap_roles();
        else if (name == "restart")
            game.restart();
        else
            return "Unknown action";
        accumulator = 0;
        return {};
    } catch (const std::exception& error) {
        return error.what();
    }
}
val camera(float aspect, float azimuth, float elevation, float distance) {
    if (!std::isfinite(aspect) || aspect <= 0 || !std::isfinite(azimuth) ||
        !std::isfinite(elevation) || !std::isfinite(distance))
        return val::null();
    elevation = std::clamp(elevation, .15F, 1.4F);
    distance = std::clamp(distance, 8.F, 40.F);
    const glm::vec3 target(0, 2, 0);
    eye =
        target + distance * glm::vec3(std::cos(elevation) * std::sin(azimuth), std::sin(elevation),
                                      std::cos(elevation) * std::cos(azimuth));
    vp = glm::perspective(glm::radians(45.F), aspect, .1F, 120.F) *
         glm::lookAt(eye, target, glm::vec3(0, 1, 0));
    camera_ready = true;
    return val(emscripten::typed_memory_view(16, glm::value_ptr(vp)));
}
val pick(float x, float y) {
    if (!camera_ready || !std::isfinite(x) || !std::isfinite(y) || std::abs(x) > 1 ||
        std::abs(y) > 1)
        return val::null();
    auto far = glm::inverse(vp) * glm::vec4(x, y, 1, 1);
    auto p = game.placement(eye, glm::vec3(far) / far.w - eye);
    if (!p)
        return val::null();
    auto result = val::object();
    result.set("x", p->x);
    result.set("z", p->z);
    result.set("height", p->center.y);
    result.set("valid", p->valid());
    result.set("reason", std::string(p->rejection ? p->rejection : ""));
    return result;
}
val instances() {
    // 16 column-major matrix floats, RGB, then geometry (0 cube / 1 sphere).
    static std::vector<float> data;
    data.clear();
    for (const auto& entry : world.meshes()) {
        const auto* t = world.transform(entry.entity);
        if (!t)
            continue;
        const auto matrix = t->matrix();
        data.insert(data.end(), glm::value_ptr(matrix), glm::value_ptr(matrix) + 16);
        const auto* mesh = world.mesh(entry.entity);
        glm::vec3 color(.27F, .34F, .40F);
        if (mesh->finish == coresim::Finish::wood)
            color = {.75F, .47F, .23F};
        if (mesh->finish == coresim::Finish::plastic)
            color = {.25F, .85F, .75F};
        if (mesh->finish == coresim::Finish::steel)
            color = {.8F, .85F, .93F};
        if (game.phase() != coresim::BuildBreak::Phase::build && game.block_outside(entry.entity))
            color = {1.F, .7F, .15F};
        data.insert(data.end(), {color.r, color.g, color.b,
                                 mesh->kind == coresim::MeshKind::sphere ? 1.F : 0.F});
    }
    return val(emscripten::typed_memory_view(data.size(), data.data()));
}
} // namespace
EMSCRIPTEN_BINDINGS(coresim_browser) {
    emscripten::function("state", &state);
    emscripten::function("tick", &tick);
    emscripten::function("action", &action);
    emscripten::function("camera", &camera);
    emscripten::function("pick", &pick);
    emscripten::function("instances", &instances);
}
