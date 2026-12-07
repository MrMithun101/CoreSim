#include <algorithm>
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
        ImGui::TextUnformatted("Point at arena: preview a block.\nLeft-click: place | Right-click: "
                               "remove\nCtrl/Cmd+Z: undo. RMB drag: look.");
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
        ImGui::SameLine();
        ImGui::BeginDisabled(!game.can_undo());
        if (ImGui::Button("Undo"))
            action([&] { game.undo(); });
        ImGui::EndDisabled();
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
        ImGui::Text("SHOT %d / 3 IN PROGRESS", game.shots());
        ImGui::Text("%.1f seconds remaining", game.remaining());
        ImGui::ProgressBar(std::clamp(game.remaining() / 6.F, 0.F, 1.F), {-1, 12}, "");
        ImGui::TextWrapped(game.shots() == 3 ? "Final score locks when this timer ends."
                                             : "Wait for the timer, then aim your next shot.");
    } else {
        ImGui::TextUnformatted(game.round() == 0 ? "ROUND COMPLETE" : "MATCH COMPLETE");
        ImGui::Text("Player %d attack: %d / 20", game.attacker(), game.score(game.attacker()));
        ImGui::TextWrapped("The score is locked. Review the highlighted blocks and continue using "
                           "the result card.");
    }
    ImGui::Separator();
    if (game.round() == 0 && game.phase() != Phase::result)
        ImGui::TextUnformatted("Attack scores: both players pending");
    else if (game.round() == 0 || game.phase() != Phase::result)
        ImGui::Text("Attack scores: P1 pending | P2 %d", game.score(2));
    else
        ImGui::Text("Attack scores: P1 %d | P2 %d", game.score(1), game.score(2));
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
    if (game.phase() == Phase::result) {
        const float left = display.x > 700 ? 334.F : 12.F;
        const float width = std::max(220.F, std::min(430.F, display.x - left - 12.F));
        ImGui::SetNextWindowPos({left + (display.x - left) * .5F, display.y - 20.F},
                                ImGuiCond_Always, {.5F, 1.F});
        ImGui::SetNextWindowSize({width, 0});
        ImGui::SetNextWindowBgAlpha(.97F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {22, 22});
        ImGui::Begin("Match result", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                         ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize |
                         ImGuiWindowFlags_NoSavedSettings);
        if (game.round() == 0) {
            ImGui::TextColored({1, .75F, .3F, 1}, "ROUND 1 COMPLETE");
            ImGui::SetWindowFontScale(1.6F);
            ImGui::Text("PLAYER 2: %d / 20", game.score(2));
            ImGui::SetWindowFontScale(1);
            ImGui::TextWrapped("Attack score locked. Now Player 2 builds and Player 1 attacks.");
        } else {
            const int p1 = game.score(1), p2 = game.score(2);
            ImGui::TextColored({1, .75F, .3F, 1}, "MATCH COMPLETE");
            ImGui::SetWindowFontScale(1.6F);
            if (p1 == p2)
                ImGui::TextUnformatted("IT'S A DRAW");
            else
                ImGui::Text("PLAYER %d WINS", p1 > p2 ? 1 : 2);
            ImGui::SetWindowFontScale(1);
            ImGui::Text("Player 1 attack: %d / 20", p1);
            ImGui::Text("Player 2 attack: %d / 20", p2);
            ImGui::TextWrapped(
                "Higher attack score wins. Both players used the same block and shot budgets.");
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::TextWrapped("Orange outlines mark blocks outside the foundation. The score counts "
                           "block centers, not edges.");
        ImGui::Spacing();
        const bool first = game.round() == 0;
        if (ImGui::Button(first ? "SWAP ROLES - ROUND 2" : "PLAY AGAIN", {-1, 46})) {
            action([&] {
                if (first)
                    game.swap_roles();
                else
                    game.restart();
            });
            shot_yaw_ = 0;
            shot_elevation_ = 8;
            shot_speed_ = 18;
            camera = session.scene().camera();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }
    build_break_placement(session, camera);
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
void StudioPanel::build_break_placement(StudioSession& session, Camera& camera) {
    auto& game = *session.scene().game();
    auto& io = ImGui::GetIO();
    const bool popup =
        ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    if (game.phase() != BuildBreak::Phase::build || popup) {
        remove_pressed_ = false;
        remove_column_.reset();
        return;
    }
    if ((io.KeyCtrl || io.KeySuper) && !io.WantTextInput &&
        ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
        game.undo();
        error_.clear();
    }
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0)
        return;
    const glm::vec2 mouse{io.MousePos.x, io.MousePos.y};
    const bool arena = !io.WantCaptureMouse &&
                       !ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) && mouse.x >= 0 &&
                       mouse.y >= 0 && mouse.x < io.DisplaySize.x && mouse.y < io.DisplaySize.y;
    std::optional<BuildBreak::Placement> target;
    if (arena) {
        const auto ray = camera_ray(
            camera, {2 * mouse.x / io.DisplaySize.x - 1, 1 - 2 * mouse.y / io.DisplaySize.y},
            io.DisplaySize.x / io.DisplaySize.y);
        target = game.placement(ray.origin, ray.direction);
    }
    if (ImGui::IsMouseClicked(1) && arena) {
        remove_pressed_ = true;
        remove_dragged_ = false;
        remove_start_ = mouse;
        remove_column_ = target ? std::optional<glm::ivec2>({target->x, target->z}) : std::nullopt;
    }
    if (remove_pressed_) {
        if (glm::distance(mouse, remove_start_) > 4 || ImGui::IsMouseDragging(1, 4))
            remove_dragged_ = true;
        placement_capture_ = ImGui::IsMouseDown(1) && !remove_dragged_;
        if (ImGui::IsMouseReleased(1)) {
            if (!remove_dragged_ && arena && remove_column_) {
                game.remove(remove_column_->x, remove_column_->y);
                error_.clear();
            }
            remove_pressed_ = false;
            remove_column_.reset();
        } else if (!ImGui::IsMouseDown(1)) {
            remove_pressed_ = false;
            remove_column_.reset();
        }
    }
    if (!arena || ImGui::IsMouseDown(1) || !target)
        return;
    if (ImGui::IsMouseClicked(0) && !io.KeyAlt && !io.KeyCtrl && !io.KeySuper) {
        if (target->valid()) {
            game.add(target->x, target->z);
            error_.clear();
        } else
            error_ = target->rejection;
        // Reflect the new height/budget immediately after a placement.
        const auto ray = camera_ray(
            camera, {2 * mouse.x / io.DisplaySize.x - 1, 1 - 2 * mouse.y / io.DisplaySize.y},
            io.DisplaySize.x / io.DisplaySize.y);
        target = game.placement(ray.origin, ray.direction);
        if (!target)
            return;
    }
    const auto vp = camera.projection(io.DisplaySize.x / io.DisplaySize.y) * camera.view();
    const auto project = [&](glm::vec3 point) -> std::optional<ImVec2> {
        const auto clip = vp * glm::vec4(point, 1);
        if (clip.w <= .1F || clip.z < -clip.w)
            return {};
        return ImVec2((1 + clip.x / clip.w) * io.DisplaySize.x * .5F,
                      (1 - clip.y / clip.w) * io.DisplaySize.y * .5F);
    };
    auto* draw = ImGui::GetBackgroundDrawList();
    const ImU32 edge = target->valid() ? IM_COL32(80, 240, 180, 255) : IM_COL32(255, 100, 90, 255);
    const ImU32 fill = target->valid() ? IM_COL32(80, 240, 180, 55) : IM_COL32(255, 100, 90, 55);
    // A projected translucent ghost is an overlay, not a physics body. Draw only
    // faces toward the camera; a near-plane crossing hides that face safely.
    for (int axis = 0; axis < 3; ++axis)
        for (int sign : {-1, 1}) {
            if ((camera.position()[axis] - target->center[axis]) * static_cast<float>(sign) <= .5F)
                continue;
            const int a = (axis + 1) % 3, b = (axis + 2) % 3;
            std::array<ImVec2, 4> points;
            bool visible = true;
            constexpr int corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            for (int i = 0; i < 4; ++i) {
                auto p = target->center;
                p[axis] += .5F * static_cast<float>(sign);
                p[a] += .5F * static_cast<float>(corners[i][0]);
                p[b] += .5F * static_cast<float>(corners[i][1]);
                auto screen = project(p);
                if (!screen) {
                    visible = false;
                    break;
                }
                points[static_cast<std::size_t>(i)] = *screen;
            }
            if (visible) {
                // ImGui anti-aliased convex filling expects clockwise screen-space winding.
                const auto cross = (points[1].x - points[0].x) * (points[2].y - points[1].y) -
                                   (points[1].y - points[0].y) * (points[2].x - points[1].x);
                if (cross < 0)
                    std::reverse(points.begin(), points.end());
                draw->AddConvexPolyFilled(points.data(), 4, fill);
                draw->AddPolyline(points.data(), 4, edge, ImDrawFlags_Closed, 2);
            }
        }
    ImGui::BeginTooltip();
    ImGui::TextColored(target->valid() ? ImVec4(.3F, 1, .7F, 1) : ImVec4(1, .4F, .35F, 1), "%s",
                       target->valid() ? "Click to place" : target->rejection);
    ImGui::Text("Column (%d, %d) | height %d / 8", target->x, target->z,
                game.height(target->x, target->z));
    if (game.height(target->x, target->z) > 0)
        ImGui::TextUnformatted("Right-click: remove top block");
    ImGui::EndTooltip();
}
void StudioPanel::draw_game_feedback(const StudioSession& session, const Camera& camera) {
    const auto* game = session.scene().game();
    using Phase = BuildBreak::Phase;
    if (!game || game->phase() == Phase::build)
        return;
    const auto size = ImGui::GetIO().DisplaySize;
    if (size.x <= 0 || size.y <= 0)
        return;
    const bool locked = game->phase() == Phase::result;
    const int count = locked ? game->score(game->attacker()) : game->outside();
    const float left = size.x > 700 ? 334.F : 12.F;
    ImGui::SetNextWindowPos({left, 12});
    ImGui::SetNextWindowSize({std::max(220.F, size.x - left - 12), 0});
    ImGui::SetNextWindowBgAlpha(.92F);
    ImGui::Begin("Match feedback", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::SetWindowFontScale(1.3F);
    if (locked)
        ImGui::Text("LOCKED ATTACK SCORE: %d / 20", count);
    else
        ImGui::Text("BLOCKS OUTSIDE: %d / 20  |  LIVE", count);
    ImGui::SetWindowFontScale(1);
    if (game->phase() == Phase::aim) {
        if (game->shots() == 0)
            ImGui::Text("PLAYER %d - READY FOR SHOT 1 / 3", game->attacker());
        else
            ImGui::Text("READY FOR NEXT SHOT - %d / 3", game->shots() + 1);
    } else if (game->phase() == Phase::flight) {
        ImGui::Text("SHOT %d / 3  |  %.1f s remaining%s", game->shots(), game->remaining(),
                    game->shots() == 3 ? "  |  FINAL SHOT" : "");
        ImGui::ProgressBar(std::clamp(game->remaining() / 6.F, 0.F, 1.F), {-1, 10}, "");
    } else if (game->phase() == Phase::settle)
        ImGui::Text("STABILITY CHECK  |  %.1f s remaining", game->remaining());
    if (!locked)
        ImGui::TextWrapped("Live count can rise or fall. Your attack score locks after shot 3.");
    else
        ImGui::TextUnformatted(
            "Round finished. Orange outlines identify blocks outside the foundation.");
    ImGui::End();
    if (game->phase() == Phase::settle)
        return;
    const auto vp = camera.projection(size.x / size.y) * camera.view();
    auto* draw = ImGui::GetBackgroundDrawList();
    // Clip edges in homogeneous space before perspective division. This keeps
    // highlights safe when the camera is inside a block or looking away.
    const auto line = [&](glm::vec3 from, glm::vec3 to) {
        auto a = vp * glm::vec4(from, 1), b = vp * glm::vec4(to, 1);
        for (int axis = 0; axis < 3; ++axis)
            for (int sign : {-1, 1}) {
                const float fa = a.w + static_cast<float>(sign) * a[axis],
                            fb = b.w + static_cast<float>(sign) * b[axis];
                if (fa < 0 && fb < 0)
                    return;
                if (fa < 0 || fb < 0) {
                    const auto cut = a + (b - a) * (fa / (fa - fb));
                    if (fa < 0)
                        a = cut;
                    else
                        b = cut;
                }
            }
        if (a.w <= 1e-5F || b.w <= 1e-5F)
            return;
        draw->AddLine({(1 + a.x / a.w) * size.x * .5F, (1 - a.y / a.w) * size.y * .5F},
                      {(1 + b.x / b.w) * size.x * .5F, (1 - b.y / b.w) * size.y * .5F},
                      IM_COL32(255, 180, 65, 255), 3);
    };
    draw->PushClipRect({left, 12}, {size.x, size.y}, true);
    for (auto id : game->blocks()) {
        if (!game->block_outside(id))
            continue;
        const auto& t = *session.scene().world().transform(id);
        const auto matrix = t.matrix();
        bool finite = true;
        for (int col = 0; col < 4; ++col)
            for (int row = 0; row < 4; ++row)
                finite = finite && std::isfinite(matrix[col][row]);
        if (!finite)
            continue;
        for (int bits = 0; bits < 8; ++bits)
            for (int axis = 0; axis < 3; ++axis)
                if (!(bits & (1 << axis))) {
                    glm::vec3 a{bits & 1 ? 1.F : -1.F, bits & 2 ? 1.F : -1.F,
                                bits & 4 ? 1.F : -1.F};
                    auto b = a;
                    b[axis] = 1;
                    line(glm::vec3(matrix * glm::vec4(a, 1)), glm::vec3(matrix * glm::vec4(b, 1)));
                }
    }
    draw->PopClipRect();
}
} // namespace coresim
