#include <algorithm>
#include <array>
#include <coresim/studio/StudioSession.hpp>
#include <coresim/ui/StudioPanel.hpp>
#include <exception>
#include <imgui.h>
namespace coresim {
bool StudioPanel::draw(StudioSession& session, Camera& camera) {
    placement_capture_=false;
    if(!session.scene().game()){remove_pressed_=false;remove_column_.reset();}
    frame_ms_[frame_index_] = ImGui::GetIO().DeltaTime * 1000.F;
    frame_index_ = (frame_index_ + 1) % frame_ms_.size();
    frame_count_ = std::min(frame_count_ + 1, frame_ms_.size());
    if (session.scene().game()) return build_break_controls(session,camera);
    if (session.scene().editor())
        return editor_.draw(session, camera);
    bool camera_reset = false;
    ImGui::SetNextWindowPos({12, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({350, session.particle_lab() ? 610.F : 270.F}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin(session.particle_lab() ? "CoreSim Particle Lab" : "CoreSim Studio")) {
        ImGui::TextUnformatted("Interactive 3D systems-performance laboratory");
        constexpr std::array names{"Tower",   "Rain",           "Particle Storm", "Collision demo",
                                   "Sandbox", "Structural Lab", "Particle Lab"};
        constexpr std::array kinds{SceneKind::stress_tower,   SceneKind::sphere_rain,
                                   SceneKind::particle_storm, SceneKind::collision_demo,
                                   SceneKind::sandbox,        SceneKind::structural_lab,
                                   SceneKind::particle_lab};
        int current = 0;
        for (int i = 0; i < 7; ++i) {
            if (session.scene().config().kind == kinds[static_cast<std::size_t>(i)]) {
                current = i;
            }
        }
        ImGui::SetNextItemWidth(200);
        if (ImGui::Combo("Simulation", &current, names.data(), static_cast<int>(names.size()))) {
            try {
                session.select(scene_config(scene_name(kinds[static_cast<std::size_t>(current)])));
                error_.clear();
                camera_reset = true;
            } catch (const std::exception& error) {
                error_ = error.what();
            }
        }
        if (ImGui::Button(session.paused() ? "Resume" : "Pause")) {
            session.set_paused(!session.paused());
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(!session.paused());
        if (ImGui::Button("Single step")) {
            session.request_step();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Reset")) {
            session.reset();
            camera_reset = true;
        }
        ImGui::Text("%s | %llu ticks | %.3f s", session.paused() ? "Paused" : "Running",
                    static_cast<unsigned long long>(session.ticks()),
                    static_cast<double>(session.ticks()) * FixedStepper::step_seconds);
        ImGui::Text("Objects: %zu | Seed: %u", session.scene().config().objects,
                    session.scene().config().seed);
        ImGui::TextWrapped("Single step advances 1/120 s while paused. Switching scenes loads "
                           "default counts and seed. Editor and Particle Lab scenes start paused.");
        if (session.scene().config().kind == SceneKind::collision_demo) {
            ImGui::TextWrapped(
                "Original mixed-body collision preset. Choose Sandbox to build an experiment.");
        }
        if (const auto* lab = session.particle_lab()) {
            ImGui::Separator();
            ImGui::TextUnformatted("PARTICLE LAB | CPU simulation");
            constexpr std::array counts{1000U, 10000U, 100000U};
            constexpr std::array labels{"1K", "10K", "100K"};
            for (std::size_t i = 0; i < counts.size(); ++i) {
                if (i)
                    ImGui::SameLine();
                if (ImGui::Button(labels[i])) {
                    try {
                        session.select(
                            scene_config("particle-lab", counts[i], session.scene().config().seed));
                        camera_reset = true;
                        error_.clear();
                    } catch (const std::exception& e) {
                        error_ = e.what();
                    }
                }
            }
            // Presets replace the state; never retain the earlier span/pointer.
            lab = session.particle_lab();
            int backend = session.particle_parallel() ? 1 : 0;
            constexpr const char* backends[]{"Serial CPU", "Worker-pool CPU"};
            if (ImGui::Combo("Backend", &backend, backends, 2))
                session.set_particle_parallel(backend == 1);
            ImGui::Text("FPS %.1f | frame %.2f ms", ImGui::GetIO().Framerate,
                        1000.F / ImGui::GetIO().Framerate);
            ImGui::PlotLines("Frame ms", frame_ms_.data(), static_cast<int>(frame_count_),
                             frame_count_ == frame_ms_.size() ? static_cast<int>(frame_index_) : 0,
                             nullptr, 0, 50, {240, 40});
            ImGui::Text("Last tick %.4f ms | pool %zu", session.particle_tick_ms(),
                        session.particle_workers());
            ImGui::Text("CPU render submission %.3f ms", submission_ms_);
            ImGui::Text("Particle buffers %.2f MiB",
                        static_cast<double>(lab->owned_capacity_bytes()) / (1024 * 1024));
            ImGui::Text("Instanced particles | %zu objects", lab->state().size());
            ImGui::Text("Dropped simulation time %.3f s", session.dropped_seconds());
            ImGui::TextWrapped("120 Hz, zero gravity. Integration uses the selected backend; collisions are serial. Reset replays the seed. Presets restart paused with spatial hashing.");
            ImGui::TextWrapped(
                "Live timings include system noise. Render submission is CPU work, not GPU time. "
                "Use the standalone benchmark for measured comparisons.");
        }
        ImGui::Separator();
        ImGui::TextWrapped("WASD move | Q/E down/up | Right-drag look | R reset | Esc close");
        if (!error_.empty()) {
            ImGui::TextWrapped("Control change failed: %s", error_.c_str());
        }
    }
    ImGui::End();
    if(session.particle_lab())collision_controls(session,camera);
    return camera_reset;
}
} // namespace coresim
