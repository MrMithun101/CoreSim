#include <catch2/catch_test_macros.hpp>
#include <coresim/studio/StudioSession.hpp>
#include <limits>
using namespace coresim;
TEST_CASE("Build break enforces build budget and locks construction") {
    StudioSession session(scene_config("build-break"));
    auto& g = *session.scene().game();
    REQUIRE_THROWS(g.start_attack());
    REQUIRE_THROWS(g.add(3, 0));
    g.starter();
    REQUIRE(g.blocks().size() == 20);
    REQUIRE_THROWS(g.add(-1, 0));
    g.remove(0, 0);
    REQUIRE(g.blocks().size() == 19);
    REQUIRE_THROWS(g.start_attack());
    g.add(0, 0);
    g.start_attack();
    REQUIRE_THROWS(g.add(-1, 0));
    REQUIRE_THROWS(g.fire(0, 8, 18));
}
TEST_CASE("Build break tests stability, three shots, scores and swaps on real physics") {
    StudioSession s(scene_config("build-break"));
    auto& g = *s.scene().game();
    g.starter();
    g.start_attack();
    for (int i = 0; i < 400; ++i)
        s.advance(1.0 / 120);
    REQUIRE(g.phase() == BuildBreak::Phase::aim);
    REQUIRE(g.outside() == 0);
    REQUIRE_THROWS(g.fire(0, 0, 23));
    REQUIRE_THROWS(g.fire(std::numeric_limits<float>::quiet_NaN(), 0, 18));
    REQUIRE(g.shots() == 0);
    for (int shot = 0; shot < 3; ++shot) {
        g.fire(0, 8, 18);
        REQUIRE_THROWS(g.fire(0, 8, 18));
        for (int i = 0; i < 730; ++i)
            s.advance(1.0 / 120);
        REQUIRE(g.shots() == shot + 1);
    }
    REQUIRE(g.phase() == BuildBreak::Phase::result);
    REQUIRE(g.score(2) == g.outside());
    REQUIRE(g.score(2) > 0);
    REQUIRE(g.score(2) <= 20);
    REQUIRE_THROWS(g.fire(0, 8, 18));
    const auto score = g.score(2);
    g.swap_roles();
    REQUIRE(g.builder() == 2);
    REQUIRE(g.attacker() == 1);
    REQUIRE(g.blocks().empty());
    REQUIRE(g.shots() == 0);
    REQUIRE(g.score(2) == score);
    g.starter();
    g.start_attack();
    for (int i = 0; i < 400; ++i)
        s.advance(1.0 / 120);
    REQUIRE(g.phase() == BuildBreak::Phase::aim);
    for (int shot = 0; shot < 3; ++shot) {
        g.fire(0, 8, 18);
        for (int i = 0; i < 730; ++i)
            s.advance(1.0 / 120);
    }
    REQUIRE(g.phase() == BuildBreak::Phase::result);
    REQUIRE(g.score(1) == g.outside());
    REQUIRE_THROWS(g.swap_roles());
    s.reset();
    REQUIRE(g.phase() == BuildBreak::Phase::build);
    REQUIRE(g.blocks().empty());
    REQUIRE(g.score(1) == 0);
    REQUIRE(g.score(2) == 0);
    REQUIRE(g.round() == 0);
}
TEST_CASE("Build break scoring uses centers and ignores non-block bodies") {
    World world;
    BuildBreak g(world);
    g.starter();
    world.transform(g.blocks()[0])->position.x = 2.75F;
    REQUIRE(g.outside() == 0);
    world.transform(g.blocks()[0])->position.x = 2.751F;
    REQUIRE(g.outside() == 1);
    world.transform(g.blocks()[1])->position.z = -2.751F;
    REQUIRE(g.outside() == 2);
    g.start_attack();
    g.after_step(3.1F);
    REQUIRE(g.phase() == BuildBreak::Phase::build);
    REQUIRE(g.outside() == 0);
    REQUIRE_FALSE(g.message().empty());
}
TEST_CASE("Build break simulation stays frozen during build and handover") {
    StudioSession s(scene_config("build-break"));
    auto& g = *s.scene().game();
    g.starter();
    for (int i = 0; i < 20; ++i)
        s.advance(.1);
    REQUIRE(s.ticks() == 0);
    g.start_attack();
    for (int i = 0; i < 400; ++i)
        s.advance(1.0 / 120);
    REQUIRE(g.phase() == BuildBreak::Phase::aim);
    const auto ticks = s.ticks();
    for (int i = 0; i < 20; ++i)
        s.advance(.1);
    REQUIRE(s.ticks() == ticks);
}
TEST_CASE("Build break ray placement selects ground and nearest visible column") {
    World world;
    BuildBreak g(world);
    auto ground = g.placement({1.02F, 10, -2.04F}, {0, -2, 0});
    REQUIRE(ground);
    REQUIRE(ground->valid());
    REQUIRE(ground->x == 1);
    REQUIRE(ground->z == -2);
    REQUIRE(ground->center.y == .501F);
    g.add(0, 0);
    g.add(0, 0);
    g.add(1, 0);
    const auto side = g.placement({-5, .8F, 0}, {1, 0, 0});
    REQUIRE(side);
    REQUIRE(side->x == 0);
    REQUIRE(side->z == 0);
    REQUIRE(side->center.y == .501F + 2 * 1.002F);
    const auto top = g.placement({0, 10, 0}, {0, -1, 0});
    REQUIRE(top);
    REQUIRE(top->center == side->center);
    REQUIRE_FALSE(g.placement({0, 10, 0}, {0, 1, 0}));
    REQUIRE_FALSE(g.placement({0, 10, 0}, {0, 0, 0}));
    REQUIRE_FALSE(g.placement({0, 10, 0}, {std::numeric_limits<float>::quiet_NaN(), 0, 0}));
    REQUIRE_FALSE(g.placement({1000000, 10, 0}, {0, -1, 0}));
    const auto outside = g.placement({3.06F, 10, 0}, {0, -1, 0});
    REQUIRE(outside);
    REQUIRE_FALSE(outside->valid());
    REQUIRE(g.can_undo()); // Picking does not change the authored layout.
    REQUIRE(g.blocks().size() == 3);
}
TEST_CASE("Build break previews enforce column budget and phase limits") {
    World world;
    BuildBreak g(world);
    for (int i = 0; i < 8; ++i)
        g.add(0, 0);
    REQUIRE_FALSE(g.placement({0, 20, 0}, {0, -1, 0})->valid());
    REQUIRE_THROWS(g.add(0, 0));
    g.undo();
    REQUIRE(g.height(0, 0) == 7);
    REQUIRE(g.placement({0, 20, 0}, {0, -1, 0})->valid());
    g.starter();
    REQUIRE_FALSE(g.placement({-2, 10, 0}, {0, -1, 0})->valid());
    g.start_attack();
    REQUIRE_FALSE(g.can_undo());
    REQUIRE_FALSE(g.placement({0, 20, 0}, {0, -1, 0}));
    REQUIRE_THROWS(g.undo());
}
TEST_CASE("Build break undo restores edits atomically and does not cross matches") {
    World world;
    BuildBreak g(world);
    REQUIRE_FALSE(g.can_undo());
    g.remove(0, 0);
    g.clear();
    REQUIRE_FALSE(g.can_undo());
    g.add(0, 0);
    g.add(0, 0);
    g.remove(0, 0);
    g.undo();
    REQUIRE(g.height(0, 0) == 2);
    g.clear();
    REQUIRE(g.blocks().empty());
    g.undo();
    REQUIRE(g.height(0, 0) == 2);
    g.starter();
    REQUIRE(g.blocks().size() == 20);
    g.undo();
    REQUIRE(g.blocks().size() == 2);
    g.undo();
    REQUIRE(g.blocks().size() == 1);
    g.undo();
    REQUIRE(g.blocks().empty());
    REQUIRE_FALSE(g.can_undo());
    g.undo();
    REQUIRE(g.blocks().empty());
    g.starter();
    g.restart();
    REQUIRE_FALSE(g.can_undo());
    REQUIRE(g.blocks().empty());
}
TEST_CASE("Build break live feedback shares scoring boundaries and does not latch early") {
    World world;
    BuildBreak game(world);
    game.starter();
    const auto block = game.blocks().front();
    const auto original = world.transform(block)->position;
    const auto other = world.create();
    world.set_transform(other).position = {9, 1, 0};
    REQUIRE_FALSE(game.block_outside(other));
    world.transform(block)->position.x = 2.75F;
    REQUIRE_FALSE(game.block_outside(block));
    REQUIRE(game.outside() == 0);
    world.transform(block)->position.x = 2.76F;
    REQUIRE(game.block_outside(block));
    REQUIRE(game.outside() == 1);
    world.transform(block)->position = original;
    REQUIRE_FALSE(game.block_outside(block));
    REQUIRE(game.outside() == 0);
    game.start_attack();
    game.after_step(3.1F);
    REQUIRE(game.phase() == BuildBreak::Phase::aim);
    for (int shot = 0; shot < 3; ++shot) {
        game.fire(0, 8, 18);
        world.transform(block)->position.x = 4;
        REQUIRE(game.outside() == 1);
        REQUIRE(game.score(2) == 0);
        if (shot < 2) {
            world.transform(block)->position = original;
            game.after_step(6.1F);
            REQUIRE(game.outside() == 0);
            REQUIRE(game.score(2) == 0);
        } else
            game.after_step(6.1F);
    }
    REQUIRE(game.phase() == BuildBreak::Phase::result);
    REQUIRE(game.score(2) == 1);
    world.transform(block)->position = original;
    REQUIRE(game.outside() == 0);
    REQUIRE(game.score(2) == 1);
    game.swap_roles();
    REQUIRE(game.outside() == 0);
    REQUIRE(game.score(2) == 1);
    REQUIRE_FALSE(game.block_outside(block));
    game.restart();
    REQUIRE(game.outside() == 0);
    REQUIRE(game.score(2) == 0);
}
