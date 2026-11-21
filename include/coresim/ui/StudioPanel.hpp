#pragma once
#include <array>
#include <coresim/ui/EditorPanel.hpp>
#include <string>
namespace coresim {
class StudioSession;
class StudioPanel {
  public:
    // Called after ImGui NewFrame, before simulation update. True resets the camera.
    bool draw(StudioSession& session, Camera& camera);
    void set_submission_ms(double ms) {
        editor_.submission_ms = ms;
        submission_ms_ = ms;
    }
    float sensitivity() const { return editor_.sensitivity; }
    bool analyze() const { return editor_.analyze; }

  private:
    EditorPanel editor_;
    double submission_ms_{};
    std::array<float, 120> frame_ms_{};
    std::size_t frame_index_{}, frame_count_{};
    std::string error_;
};
} // namespace coresim
