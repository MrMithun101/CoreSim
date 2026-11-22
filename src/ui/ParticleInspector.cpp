#include <algorithm>
#include <cmath>
#include <coresim/studio/StudioSession.hpp>
#include <coresim/ui/StudioPanel.hpp>
#include <imgui.h>
#include <limits>
namespace coresim {
void StudioPanel::collision_controls(StudioSession& session, Camera& camera) {
    const auto* lab = session.particle_lab();
    auto size = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({std::max(370.F, size.x - 350), 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({338, 510}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Collision inspector")) {
        int mode = static_cast<int>(lab->collision_mode());
        constexpr const char* modes[]{"Free flight", "Naive all-pairs", "Spatial hash"};
        if (ImGui::Combo("Algorithm", &mode, modes, 3)) {
            try {
                session.set_particle_collisions(static_cast<particles::CollisionMode>(mode));
                error_.clear();
            } catch (const std::exception& e) {
                error_ = e.what();
            }
        }
        ImGui::TextWrapped("Naive limit: 2,000. Choose 1K to compare. Switching preserves state; "
                           "presets use Spatial hash.");
        const auto& s = lab->collision_stats();
        ImGui::Separator();
        ImGui::TextUnformatted("Last completed tick");
        ImGui::Text("Candidates: %zu | contacts: %zu", s.candidates, s.contacts);
        ImGui::Text("Occupied cells: %zu | wall hits: %zu", s.occupied_cells, s.wall_hits);
        ImGui::Text("Grid build %.3f ms", s.grid_ms);
        ImGui::Text("Detection %.3f ms | solve %.3f ms", s.detection_ms, s.solve_ms);
        ImGui::TextWrapped("Equal-mass spheres, radius 0.1 m, restitution 0.9. Container half-size "
                           "8.5 m. Discrete contacts; no CCD or gravity.");
        ImGui::Separator();
        inspected_ = std::clamp(inspected_, 0, static_cast<int>(lab->state().size()) - 1);
        ImGui::SliderInt("Particle ID", &inspected_, 0, static_cast<int>(lab->state().size()) - 1);
        if (ImGui::Button("Frame particle")) {
            const auto& p = lab->state()[static_cast<std::size_t>(inspected_)];
            camera = Camera({p.x + 2, p.y + 1.5F, p.z + 3}, -2.1588F, -.3942F);
        }
        ImGui::Checkbox("Occupied cells (spatial only)", &show_grid_);
        ImGui::Checkbox("Candidate neighbors (blue)", &show_neighbors_);
        ImGui::Checkbox("Contacts / normals (red)", &show_contacts_);
        ImGui::TextWrapped(
            "Pause to inspect the current snapshot. Yellow = selected. Overlay is x-ray, not "
            "depth-tested. Up to 256 cells and 256 candidate links shown.");
        if (session.paused() && lab->collision_mode() != particles::CollisionMode::off) {
            try {
                const auto seed = session.scene().config().seed;
                if (inspected_count_ != lab->state().size() || inspected_lab_ != lab ||
                    inspected_tick_ != lab->ticks() || inspected_seed_ != seed ||
                    cached_selected_ != inspected_ || inspected_mode_ != lab->collision_mode()) {
                    inspection_ = particles::detect_particle_contacts(
                        lab->state(), lab->collision_mode(), static_cast<std::size_t>(inspected_),
                        true);
                    inspected_count_ = lab->state().size();
                    inspected_lab_ = lab;
                    inspected_tick_ = lab->ticks();
                    inspected_seed_ = seed;
                    cached_selected_ = inspected_;
                    inspected_mode_ = lab->collision_mode();
                }
                ImGui::Text("Snapshot: %zu candidates for ID %d",
                            inspection_.selected_candidates.size(), inspected_);
                ImGui::Text("Snapshot contacts (all): %zu", inspection_.contacts.size());
                if (!inspection_.contacts.empty() && ImGui::Button("Inspect first contact"))
                    inspected_ = static_cast<int>(inspection_.contacts.front().a);
            } catch (const std::exception& e) {
                error_ = e.what();
                inspected_lab_ = nullptr;
            }
        }
        if (!error_.empty())
            ImGui::TextWrapped("%s", error_.c_str());
    }
    ImGui::End();
}
void StudioPanel::draw_particle_debug(const StudioSession& session, const Camera& camera) {
    const auto* lab = session.particle_lab();
    if (!lab || lab->collision_mode() == particles::CollisionMode::off)
        return;
    const auto size = ImGui::GetIO().DisplaySize;
    if (size.x <= 0 || size.y <= 0)
        return;
    const auto vp = camera.projection(size.x / size.y) * camera.view();
    auto* draw = ImGui::GetBackgroundDrawList();
    const auto project = [&](glm::vec3 p, ImVec2& out) {
        auto c = vp * glm::vec4(p, 1);
        if (c.w <= 0 || c.z < -c.w || c.z > c.w)
            return false;
        out = {(1 + c.x / c.w) * size.x * .5F, (1 - c.y / c.w) * size.y * .5F};
        return true;
    };
    const auto line = [&](glm::vec3 a, glm::vec3 b, ImU32 color, float width = 1.F) {
        ImVec2 x, y;
        if (project(a, x) && project(b, y))
            draw->AddLine(x, y, color, width);
    };
    const auto box = [&](glm::vec3 lo, glm::vec3 hi, ImU32 color) {
        for (int axis = 0; axis < 3; ++axis)
            for (int a = 0; a < 2; ++a)
                for (int b = 0; b < 2; ++b) {
                    auto p = lo;
                    p[(axis + 1) % 3] = a ? hi[(axis + 1) % 3] : lo[(axis + 1) % 3];
                    p[(axis + 2) % 3] = b ? hi[(axis + 2) % 3] : lo[(axis + 2) % 3];
                    auto q = p;
                    q[axis] = hi[axis];
                    line(p, q, color);
                }
    };
    box(glm::vec3(-particles::container_extent), glm::vec3(particles::container_extent),
        IM_COL32(90, 130, 160, 140));
    // Inspector capture precedes simulation update; display it only if it still matches.
    if (!session.paused() || inspected_lab_ != lab || inspected_tick_ != lab->ticks() ||
        inspected_mode_ != lab->collision_mode() || cached_selected_ < 0)
        return;
    const auto points = lab->state();
    const auto selected = static_cast<std::size_t>(cached_selected_);
    if (selected >= points.size())
        return;
    const auto position = [&](std::size_t i) {
        const auto& p = points[i];
        return glm::vec3(p.x, p.y, p.z);
    };
    const auto center = position(selected);
    ImVec2 screen;
    if (project(center, screen))
        draw->AddCircle(screen, 8, IM_COL32(255, 225, 70, 255), 16, 2);
    if (show_grid_) {
        std::size_t shown = 0;
        for (const auto& cell : inspection_.cells) {
            const glm::vec3 lo =
                glm::vec3(cell[0], cell[1], cell[2]) * particles::collision_cell_size;
            const auto distance =
                glm::abs(lo + glm::vec3(particles::collision_cell_size * .5F) - center);
            if (distance.x > 1 || distance.y > 1 || distance.z > 1)
                continue;
            box(lo, lo + glm::vec3(particles::collision_cell_size), IM_COL32(65, 175, 165, 90));
            if (++shown == 256)
                break;
        }
    }
    if (show_neighbors_) {
        std::size_t shown = 0;
        for (auto i : inspection_.selected_candidates) {
            line(center, position(i), IM_COL32(70, 155, 255, 180));
            if (++shown == 256)
                break;
        }
    }
    if (show_contacts_)
        for (const auto& c : inspection_.contacts) {
            if (c.a != selected && c.b != selected)
                continue;
            line(position(c.a), position(c.b), IM_COL32(255, 80, 80, 255), 2);
            const auto midpoint = (position(c.a) + position(c.b)) * .5F;
            line(midpoint, midpoint + glm::vec3(c.normal[0], c.normal[1], c.normal[2]) * .35F,
                 IM_COL32(255, 120, 80, 255), 2);
        }
}
} // namespace coresim
