#pragma once
#include <array>
#include <optional>
#include <coresim/particles/ParticleCollisions.hpp>
#include <coresim/ui/EditorPanel.hpp>
#include <string>
namespace coresim {
class StudioSession;
class StudioPanel {
  public:
    // Called after ImGui NewFrame, before simulation update. True resets the camera.
    bool draw(StudioSession& session, Camera& camera);
    void draw_game_feedback(const StudioSession& session, const Camera& camera);
    void draw_particle_debug(const StudioSession& session, const Camera& camera);
    void set_submission_ms(double ms) {
        editor_.submission_ms = ms;
        submission_ms_ = ms;
    }
    float sensitivity() const { return editor_.sensitivity; }
    bool analyze() const { return editor_.analyze; }
    bool placement_captures_mouse() const { return placement_capture_; }

  private:
    void build_break_placement(StudioSession& session, Camera& camera);
    bool placement_capture_{}, remove_pressed_{}, remove_dragged_{};
    glm::vec2 remove_start_{};
    std::optional<glm::ivec2> remove_column_;
    bool build_break_controls(StudioSession& session, Camera& camera);
    float shot_yaw_{}, shot_elevation_{8}, shot_speed_{18};
    void collision_controls(StudioSession& session, Camera& camera);
    int inspected_{};
    bool show_grid_{true}, show_neighbors_{true}, show_contacts_{true};
    particles::ParticleCollisionReport inspection_;
    const void* inspected_lab_{};
    std::uint64_t inspected_tick_{};
    std::uint32_t inspected_seed_{};
    int cached_selected_{-1};
    std::size_t inspected_count_{};
    particles::CollisionMode inspected_mode_{};
    EditorPanel editor_;
    double submission_ms_{};
    std::array<float, 120> frame_ms_{};
    std::size_t frame_index_{}, frame_count_{};
    std::string error_;
};
} // namespace coresim
