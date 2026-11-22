#pragma once
#include <array>
#include <cstddef>
#include <span>
#include <vector>
namespace coresim::particles {
struct Particle;
enum class CollisionMode { off, naive, spatial };
inline constexpr float collision_radius = .1F;
inline constexpr float collision_cell_size = .25F;
inline constexpr float container_extent = 8.5F;
inline constexpr std::size_t naive_limit = 2000;
struct ParticleContact {
    std::size_t a{}, b{};
    std::array<float, 3> normal{}; // a -> b; +X for coincident centers.
    float penetration{};
    bool operator==(const ParticleContact&) const = default;
};
struct ParticleCollisionStats {
    std::size_t candidates{}, contacts{}, occupied_cells{}, wall_hits{};
    double grid_ms{}, detection_ms{}, solve_ms{};
};
struct ParticleCollisionReport {
    ParticleCollisionStats stats;
    std::vector<ParticleContact> contacts;
    // Captured only when inspection=true. Sorted for reproducible visualization.
    std::vector<std::array<int, 3>> cells;
    std::vector<std::size_t> selected_candidates;
};
// Detects against an immutable snapshot. Each candidate/contact pair is visited once.
// Rejects naive workloads >2000, invalid positions, and pathological work budgets.
[[nodiscard]] ParticleCollisionReport detect_particle_contacts(std::span<const Particle> particles,
                                                               CollisionMode mode,
                                                               std::size_t selected = 0,
                                                               bool inspection = false);
// Equal masses, restitution .9, frictionless discrete impulses and overlap correction.
// Detection finishes before any state is changed. This is not a CCD or stacking solver.
[[nodiscard]] ParticleCollisionStats collide_particles(std::span<Particle> particles,
                                                       CollisionMode mode);
} // namespace coresim::particles
