#include <chrono>
#include <cmath>
#include <coresim/jobs/JobSystem.hpp>
#include <coresim/studio/SceneFile.hpp>
#include <coresim/studio/StudioSession.hpp>
#include <stdexcept>
namespace coresim {
static_assert(particles::timestep == static_cast<float>(FixedStepper::step_seconds));
StudioSession::StudioSession(SceneConfig config)
    : state_(std::make_unique<State>(config)),
      paused_(state_->scene.editor() != nullptr || state_->scene.game() != nullptr || particle_lab() != nullptr) {}
void StudioSession::restart_clock() noexcept {
    clock_.reset();
    ticks_ = 0;
    collision_ = {};
    physics_ms_ = 0;
    particle_tick_ms_ = 0;
    particle_workers_ = 0;
    dropped_ = 0;
    step_requested_ = false;
    discard_frames_ = 2;
}
void StudioSession::select(SceneConfig config) {
    // Construct first: validation/allocation failures leave the active scene intact.
    auto replacement = std::make_unique<State>(config);
    state_.swap(replacement);
    if (state_->scene.editor() || state_->scene.game() || particle_lab())
        paused_ = true;
    restart_clock();
}
void StudioSession::load(const SceneDocument& doc) {
    if (doc.kind != SceneKind::sandbox && doc.kind != SceneKind::structural_lab)
        throw std::invalid_argument("Not an editor document");
    auto next = std::make_unique<State>(scene_config(scene_name(doc.kind)));
    next->scene.editor()->replace_objects(doc.objects, doc.projectile, doc.launch);
    state_.swap(next);
    paused_ = true;
    restart_clock();
}
void StudioSession::reset() {
    state_->scene.reset_physics();
    if (state_->particles) {
        state_->particles->reset();
        paused_ = true;
    }
    if (state_->scene.editor() || state_->scene.game())
        paused_ = true;
    restart_clock();
}
void StudioSession::set_paused(bool paused) {
    if (paused_ == paused) {
        return;
    }
    if (!paused && state_->scene.editor())
        state_->scene.editor()->simulate();
    paused_ = paused;
    clock_.reset();
    step_requested_ = false;
    discard_frames_ = 1;
}
void StudioSession::request_step() noexcept {
    if (paused_) {
        if (state_->scene.editor())
            state_->scene.editor()->simulate();
        step_requested_ = true;
    }
}
void StudioSession::set_particle_collisions(particles::CollisionMode mode) {
    if(!state_->particles)throw std::logic_error("Particle Lab is not active");
    state_->particles->set_collision_mode(mode);particle_tick_ms_=0;
}
void StudioSession::set_particle_parallel(bool parallel) noexcept {
    if (particle_parallel_ == parallel)
        return;
    particle_parallel_ = parallel;
    particle_tick_ms_ = 0;
    particle_workers_ = 0;
}
void StudioSession::advance(double seconds, Profiler* profiler, JobSystem* jobs) {
    if (!std::isfinite(seconds) || seconds < 0) {
        throw std::invalid_argument("Invalid Studio frame duration");
    }
    auto* game=state_->scene.game();
    if(game) paused_=!game->running();
    const auto tick = [&](float step) {
        if(game && !game->running()) return;
        using Clock = std::chrono::steady_clock;
        if (state_->particles) {
            if (particle_parallel_ && !jobs)
                throw std::logic_error("Parallel Particle Lab requires a worker pool");
            const auto start = Clock::now();
            if (particle_parallel_)
                (void)state_->particles->step_parallel(*jobs);
            else
                (void)state_->particles->step_serial();
            particle_tick_ms_ =
                std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            particle_workers_ = particle_parallel_ ? jobs->worker_count() : 0;
            ++ticks_;
            return;
        }
        const auto begin = collect_ ? Clock::now() : Clock::time_point{};
        state_->physics.step(state_->scene.world(), step, collect_ ? &collision_ : nullptr,
                             profiler, jobs);
        if (collect_)
            physics_ms_ = std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
        state_->scene.update(step);
        if(game) game->after_step(step);
        ++ticks_;
    };
    const bool discard = discard_frames_ > 0;
    if (discard) {
        --discard_frames_;
    }
    if (paused_) {
        if (std::exchange(step_requested_, false)) {
            tick(static_cast<float>(FixedStepper::step_seconds));
        }
        return;
    }
    if (discard) {
        return;
    } // Rebase both the control frame and the following frame containing rebuild work.
    const auto result = clock_.advance(seconds, tick);
    dropped_ += result.dropped_seconds;
}
} // namespace coresim
