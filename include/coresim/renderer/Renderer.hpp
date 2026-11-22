#pragma once

#include <coresim/renderer/Mesh.hpp>
#include <coresim/renderer/Shader.hpp>
#include <filesystem>
#include <glm/mat4x4.hpp>
#include <vector>
#include <memory>
#include <array>
#include <coresim/particles/ParticleSimulation.hpp>

namespace coresim {
class World;
enum class RenderMode { individual, instanced };
struct RenderStats {
    std::size_t objects{}, draw_calls{}, uploaded_bytes{};
};
class Renderer {
public:
    explicit Renderer(const std::filesystem::path& shader_directory);
    ~Renderer();
    void draw(int framebuffer_width, int framebuffer_height, const glm::mat4& view_projection,
              const World& world, RenderMode mode = RenderMode::instanced, glm::vec3 eye = {9,7,12});
    void draw_particles(int width, int height, const glm::mat4& view_projection,
                        std::span<const particles::Particle> particles, bool collisions=false);
    [[nodiscard]] const RenderStats& stats() const noexcept { return stats_; }
private:
    struct Shadows;
    std::unique_ptr<Shadows> shadows_;
    std::filesystem::path shaders_;
    struct Lighting { int vp, light, eye, round, depth; };
    Lighting individual_light_{}, instance_light_{};
    Shader shader_;
    Shader instanced_shader_;
    Shader particle_shader_;
    std::array<std::vector<std::array<float, 16>>, 12> batches_;
    RenderStats stats_;
    Mesh cube_;
    Mesh sphere_;
    Mesh particle_sphere_;
    int transform_location_{}, finish_location_{}, instance_finish_{};
};
} // namespace coresim
