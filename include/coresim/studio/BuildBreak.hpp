#pragma once
#include <array>
#include <coresim/scene/World.hpp>
#include <optional>
#include <string>
#include <vector>
namespace coresim {
// Local hot-seat rules. Physics is advanced only during settling and flight.
class BuildBreak {
  public:
    enum class Phase { build, settle, aim, flight, result };
    static constexpr int block_budget = 20, shot_budget = 3;
    enum class Mode { classic, protect_core };
    explicit BuildBreak(World& world, Mode mode = Mode::classic);
    Mode mode() const { return mode_; }
    Entity core() const { return core_; }
    bool core_lost() const { return core_lost_; }
    int round_winner() const { return round_winner_; }
    void retry_defense();
    Phase phase() const { return phase_; }
    bool running() const { return phase_ == Phase::settle || phase_ == Phase::flight; }
    int builder() const { return round_ == 0 ? 1 : 2; }
    int attacker() const { return 3 - builder(); }
    int round() const { return round_; }
    int shots() const { return shots_; }
    int score(int player) const { return scores_.at(static_cast<std::size_t>(player - 1)); }
    float remaining() const { return remaining_; }
    const std::string& message() const { return message_; }
    const std::vector<Entity>& blocks() const { return blocks_; }
    struct Placement {
        int x{}, z{};
        glm::vec3 center{};
        const char* rejection{};
        bool valid() const { return rejection == nullptr; }
    };
    // Pick the nearest authored block or the ground, then snap to its column.
    std::optional<Placement> placement(glm::vec3 origin, glm::vec3 direction) const;
    bool can_undo() const { return phase_ == Phase::build && !undo_.empty(); }
    void undo();
    int height(int x, int z) const;
    void add(int x, int z);
    void remove(int x, int z);
    void clear();
    void starter();
    void start_attack();
    void fire(float yaw_degrees, float elevation_degrees, float speed);
    void after_step(float seconds);
    void swap_roles();
    void restart();
    int outside() const;
    bool block_outside(Entity entity) const;

  private:
    void require(Phase phase) const;
    void rebuild();
    void remember();
    bool core_displaced() const;
    void finish_core_round(int winner);
    World& world_;
    Mode mode_;
    Entity core_{};
    bool core_lost_{};
    int round_winner_{};
    std::array<int, 2> round_start_scores_{};
    Phase phase_{Phase::build};
    std::vector<glm::ivec2> layout_;
    std::vector<std::vector<glm::ivec2>> undo_;
    std::vector<Entity> blocks_;
    std::vector<Entity> projectiles_;
    int round_{}, shots_{};
    std::array<int, 2> scores_{};
    float remaining_{};
    std::string message_;
};
} // namespace coresim
