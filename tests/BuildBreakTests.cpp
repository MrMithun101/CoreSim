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
