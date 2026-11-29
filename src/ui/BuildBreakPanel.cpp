#include <cmath>
#include <coresim/studio/StudioSession.hpp>
#include <coresim/ui/StudioPanel.hpp>
#include <imgui.h>
namespace coresim {
bool StudioPanel::build_break_controls(StudioSession& session, Camera& camera) {
    auto& game = *session.scene().game();
    using Phase = BuildBreak::Phase;
    const auto phase = game.phase();
    auto action = [&](auto fn) {
        try {
            fn();
            error_.clear();
        } catch (const std::exception& e) {
            error_ = e.what();
        }
    };
    const auto display = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({12, 12});
    ImGui::SetNextWindowSize({310, display.y - 24});
    ImGui::Begin("BUILD IT / BREAK IT", nullptr,
                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);
    ImGui::Text("ROUND %d / 2", game.round() + 1);
    ImGui::Text("Builder: Player %d   Attacker: Player %d", game.builder(), game.attacker());
    ImGui::Separator();
    if (phase == Phase::build) {
        ImGui::Text("BUILD  %zu / 20 blocks", game.blocks().size());
        ImGui::TextWrapped("Click a foundation cell to stack a block. Right-click removes its top "
                           "block. Each number is the column height.");
        ImGui::TextDisabled("Top view: -Z at top; launcher at left");
        for (int z = -2; z <= 2; ++z) {
            for (int x = -2; x <= 2; ++x) {
                if (x != -2)
                    ImGui::SameLine();
                ImGui::PushID((z + 2) * 5 + x + 2);
                const auto label = std::to_string(game.height(x, z));
                if (ImGui::Button(label.c_str(), {46, 38}))
                    action([&] { game.add(x, z); });
                if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
                    action([&] { game.remove(x, z); });
                ImGui::PopID();
            }
        }
        if (ImGui::Button("Starter tower"))
            action([&] { game.starter(); });
        ImGui::SameLine();
        if (ImGui::Button("Clear"))
            action([&] { game.clear(); });
        ImGui::TextWrapped("Use all 20 identical blocks. Maximum 8 per column. The structure must "
                           "stand under gravity.");
        ImGui::BeginDisabled(game.blocks().size() != 20);
        if (ImGui::Button("Test & switch to attacker", {280, 38}))
            action([&] { game.start_attack(); });
        ImGui::EndDisabled();
    } else if (phase == Phase::settle) {
        ImGui::Text("TESTING STRUCTURE  %.1f s", game.remaining());
        ImGui::TextWrapped("Checking that the build stands on its own before handing over.");
    } else if (phase == Phase::aim) {
        ImGui::Text("PASS TO PLAYER %d", game.attacker());
        ImGui::Text("Shots left: %d / 3", 3 - game.shots());
        ImGui::TextWrapped(
            "Aim from the fixed launcher. The dotted line previews the shot before collisions.");
        ImGui::SliderFloat("Aim", &shot_yaw_, -25, 25, "%.1f deg");
        ImGui::SliderFloat("Elevation", &shot_elevation_, 0, 35, "%.1f deg");
        ImGui::SliderFloat("Power", &shot_speed_, 8, 22, "%.1f m/s");
        if (ImGui::Button("FIRE", {280, 44}))
            action([&] { game.fire(shot_yaw_, shot_elevation_, shot_speed_); });
    } else if (phase == Phase::flight) {
        ImGui::Text("SHOT %d / 3   %.1f s left", game.shots(), game.remaining());
        ImGui::TextWrapped(
            "Physics runs for six seconds per shot. Aim again when the timer finishes.");
    } else {
        ImGui::Text("PLAYER %d SCORED %d / 20", game.attacker(), game.score(game.attacker()));
        if (game.round() == 0) {
            if (ImGui::Button("Swap roles - round 2", {280, 40}))
                action([&] {
                    game.swap_roles();
                    shot_yaw_ = 0;
                    shot_elevation_ = 8;
                    shot_speed_ = 18;
                });
        } else {
            const int a = game.score(1), b = game.score(2);
            if (a == b)
                ImGui::Text("MATCH DRAW");
            else
                ImGui::Text("PLAYER %d WINS", a > b ? 1 : 2);
            if (ImGui::Button("Play again", {280, 40}))
                action([&] { game.restart(); });
        }
    }
    ImGui::Separator();
    ImGui::Text("Attack scores: P1 %d   P2 %d", game.score(1), game.score(2));
    ImGui::TextWrapped("Score: block centers outside the foundation after shot 3. Higher attack "
                       "score wins. Ground and projectiles never count.");
    if (!game.message().empty())
        ImGui::TextWrapped("%s", game.message().c_str());
    if (!error_.empty())
        ImGui::TextWrapped("%s", error_.c_str());
    ImGui::Separator();
    if (ImGui::Button("Reset camera"))
        camera = session.scene().camera();
    if (ImGui::Button("Restart match"))
        ImGui::OpenPopup("Restart match?");
    if (ImGui::BeginPopupModal("Restart match?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Discard both scores and this build?");
        if (ImGui::Button("Restart")) {
            game.restart();
            error_.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::Button("Back to Structural Lab")) {
        session.select(scene_config("structural-lab"));
        ImGui::End();
        return true;
    }
    ImGui::TextWrapped("WASD move | Q/E vertical\nRight-drag look | Esc close");
    ImGui::End();
    if (phase == Phase::aim) {
        const auto vp = camera.projection(display.x / display.y) * camera.view();
        const float yaw = glm::radians(shot_yaw_), e = glm::radians(shot_elevation_);
        const auto v = shot_speed_ * glm::vec3(std::cos(e) * std::cos(yaw), std::sin(e),
                                               std::cos(e) * std::sin(yaw));
        auto* draw = ImGui::GetBackgroundDrawList();
        for (int i = 0; i < 45; ++i) {
            const float t = static_cast<float>(i) * .04F;
            const auto p = glm::vec3(-9, 1.5F, 0) + v * t + glm::vec3(0, -4.905F * t * t, 0);
            if (p.y < .05F)
                break;
            const auto clip = vp * glm::vec4(p, 1);
            if (clip.w > .1F)
                draw->AddCircleFilled({(1 + clip.x / clip.w) * display.x * .5F,
                                       (1 - clip.y / clip.w) * display.y * .5F},
                                      3, IM_COL32(255, 200, 90, 230));
        }
    }
    return false;
}
} // namespace coresim
