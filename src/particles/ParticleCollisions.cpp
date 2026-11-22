#include <algorithm>
#include <chrono>
#include <cmath>
#include <coresim/particles/ParticleCollisions.hpp>
#include <coresim/particles/ParticleSimulation.hpp>
#include <limits>
#include <stdexcept>
#include <unordered_map>
namespace coresim::particles {
namespace {
using Clock = std::chrono::steady_clock;
using Cell = std::array<int, 3>;
double elapsed(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
struct Hash {
    std::size_t operator()(const Cell& cell) const noexcept {
        std::size_t h = 0;
        for (int v : cell)
            h ^= std::hash<int>{}(v) + 0x9e3779b9U + (h << 6) + (h >> 2);
        return h;
    }
};
Cell cell_of(const Particle& p) {
    return {static_cast<int>(std::floor(p.x / collision_cell_size)),
            static_cast<int>(std::floor(p.y / collision_cell_size)),
            static_cast<int>(std::floor(p.z / collision_cell_size))};
}
} // namespace
ParticleCollisionReport detect_particle_contacts(std::span<const Particle> p, CollisionMode mode,
                                                 std::size_t selected, bool inspection) {
    if (mode != CollisionMode::off && mode != CollisionMode::naive &&
        mode != CollisionMode::spatial)
        throw std::invalid_argument("Unknown particle collision mode");
    if (p.size() > maximum_particles)
        throw std::invalid_argument("Particle count exceeds 100000");
    ParticleCollisionReport out;
    if (mode == CollisionMode::off)
        return out;
    if (mode == CollisionMode::naive && p.size() > naive_limit)
        throw std::invalid_argument("Naive collision detection is limited to 2000 particles");
    for (const auto& v : p)
        for (float x : {v.x, v.y, v.z, v.vx, v.vy, v.vz})
            if (!std::isfinite(x) || std::abs(x) > 10000)
                throw std::invalid_argument(
                    "Particle collision positions/velocities must be finite and bounded by 10000");
    const auto candidate = [&](std::size_t a, std::size_t b) {
        if (++out.stats.candidates > 20000000)
            throw std::runtime_error("Particle collision candidate budget exceeded");
        if (inspection) {
            if (a == selected)
                out.selected_candidates.push_back(b);
            else if (b == selected)
                out.selected_candidates.push_back(a);
        }
        const auto& x = p[a];
        const auto& y = p[b];
        const float dx = y.x - x.x, dy = y.y - x.y, dz = y.z - x.z;
        const float distance2 = dx * dx + dy * dy + dz * dz;
        constexpr float diameter = 2 * collision_radius;
        if (distance2 >= diameter * diameter)
            return;
        const float distance = std::sqrt(distance2);
        const std::array<float, 3> normal =
            distance > 0 ? std::array<float, 3>{dx / distance, dy / distance, dz / distance}
                         : std::array<float, 3>{1, 0, 0};
        if (out.contacts.size() >= 1000000)
            throw std::runtime_error("Particle contact budget exceeded");
        out.contacts.push_back({a, b, normal, diameter - distance});
    };
    auto start = Clock::now();
    if (mode == CollisionMode::naive) {
        for (std::size_t a = 0; a < p.size(); ++a)
            for (std::size_t b = a + 1; b < p.size(); ++b)
                candidate(a, b);
    } else {
        constexpr auto end = std::numeric_limits<std::size_t>::max();
        std::unordered_map<Cell, std::size_t, Hash> heads;
        heads.reserve(p.size());
        std::vector<std::size_t> next(p.size(), end);
        for (std::size_t i = 0; i < p.size(); ++i) {
            auto [it, inserted] = heads.try_emplace(cell_of(p[i]), i);
            if (!inserted) {
                next[i] = it->second;
                it->second = i;
            }
        }
        out.stats.occupied_cells = heads.size();
        out.stats.grid_ms = elapsed(start);
        start = Clock::now();
        for (std::size_t a = 0; a < p.size(); ++a) {
            const auto c = cell_of(p[a]);
            for (int x = -1; x <= 1; ++x)
                for (int y = -1; y <= 1; ++y)
                    for (int z = -1; z <= 1; ++z) {
                        const auto it = heads.find({c[0] + x, c[1] + y, c[2] + z});
                        if (it == heads.end())
                            continue;
                        for (auto b = it->second; b != end; b = next[b])
                            if (b > a)
                                candidate(a, b);
                    }
        }
        if (inspection) {
            for (const auto& [c, head] : heads) {
                (void)head;
                out.cells.push_back(c);
            }
            std::sort(out.cells.begin(), out.cells.end());
        }
    }
    std::sort(out.contacts.begin(), out.contacts.end(),
              [](const auto& a, const auto& b) { return a.a < b.a || (a.a == b.a && a.b < b.b); });
    std::sort(out.selected_candidates.begin(), out.selected_candidates.end());
    out.stats.contacts = out.contacts.size();
    out.stats.detection_ms = elapsed(start);
    return out;
}
ParticleCollisionStats collide_particles(std::span<Particle> particles, CollisionMode mode) {
    auto report = detect_particle_contacts(particles, mode);
    if (mode == CollisionMode::off)
        return report.stats;
    const auto start = Clock::now();
    for (const auto& c : report.contacts) {
        auto& a = particles[c.a];
        auto& b = particles[c.b];
        const auto& n = c.normal;
        const float closing = (b.vx - a.vx) * n[0] + (b.vy - a.vy) * n[1] + (b.vz - a.vz) * n[2];
        const float impulse = closing < 0 ? -.95F * closing : 0;
        a.vx -= impulse * n[0];
        a.vy -= impulse * n[1];
        a.vz -= impulse * n[2];
        b.vx += impulse * n[0];
        b.vy += impulse * n[1];
        b.vz += impulse * n[2];
        const float correction = c.penetration * .5F;
        a.x -= correction * n[0];
        a.y -= correction * n[1];
        a.z -= correction * n[2];
        b.x += correction * n[0];
        b.y += correction * n[1];
        b.z += correction * n[2];
    }
    const auto wall = [&](float& x, float& v) {
        constexpr float limit = container_extent - collision_radius;
        if (x < -limit) {
            x = -limit;
            if (v < 0)
                v = -v * .9F;
            ++report.stats.wall_hits;
        } else if (x > limit) {
            x = limit;
            if (v > 0)
                v = -v * .9F;
            ++report.stats.wall_hits;
        }
    };
    for (auto& p : particles) {
        wall(p.x, p.vx);
        wall(p.y, p.vy);
        wall(p.z, p.vz);
    }
    report.stats.solve_ms = elapsed(start);
    return report.stats;
}
} // namespace coresim::particles
