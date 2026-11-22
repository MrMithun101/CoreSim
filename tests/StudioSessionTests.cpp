#include <coresim/studio/StudioSession.hpp>
#include <coresim/jobs/JobSystem.hpp>
#include <catch2/catch_test_macros.hpp>
#include <limits>
using namespace coresim;
TEST_CASE("Studio pause, step and resume exclude paused wall time") {
    REQUIRE(scene_config("sandbox").kind==SceneKind::sandbox);
    StudioSession session(scene_config("sphere-rain",8,7));
    session.advance(FixedStepper::step_seconds);
    REQUIRE(session.ticks()==1);
    const auto entity=session.scene().world().rigid_bodies().front().entity;
    const auto position=session.scene().world().transform(entity)->position;
    session.set_paused(true);
    session.advance(100);
    REQUIRE(session.ticks()==1);
    REQUIRE(session.scene().world().transform(entity)->position==position);
    session.request_step();
    session.request_step(); // One command per frame, not a hidden backlog.
    session.advance(100);
    REQUIRE(session.ticks()==2);
    REQUIRE(session.scene().world().transform(entity)->position!=position);
    REQUIRE(session.paused());
    session.advance(100);
    REQUIRE(session.ticks()==2);
    session.set_paused(false);
    session.advance(100);
    REQUIRE(session.ticks()==2);
    REQUIRE(session.dropped_seconds()==0);
    session.request_step(); // Disabled while running.
    session.advance(FixedStepper::step_seconds);
    REQUIRE(session.ticks()==3);
}
TEST_CASE("Studio switches scenes transactionally and resets gravity and clocks") {
    StudioSession session(scene_config("sphere-rain",8,7));
    JobSystem jobs(2);
    for (const auto name:{"stress-tower","particle-storm","sphere-rain","collision-demo"}) {
        session.set_paused(true);
        session.request_step();
        const auto config=scene_config(name,std::string_view(name)=="collision-demo" ? 100 : 8,7);
        session.select(config);
        REQUIRE(session.paused());
        REQUIRE(session.ticks()==0);
        session.advance(100);
        REQUIRE(session.ticks()==0);
        const auto entity=session.scene().world().rigid_bodies().front().entity;
        const auto initial=*session.scene().world().transform(entity);
        const auto velocity=session.scene().world().rigid_body(entity)->velocity;
        session.request_step();
        session.advance(0,nullptr,&jobs);
        REQUIRE(session.ticks()==1);
        const auto actual=session.scene().world().rigid_body(entity)->velocity;
        if (config.kind==SceneKind::particle_storm) { REQUIRE(actual==velocity); }
        if (config.kind==SceneKind::sphere_rain) { REQUIRE(actual.y<velocity.y); }
        session.reset();
        REQUIRE(session.ticks()==0);
        REQUIRE(session.paused());
        REQUIRE(session.scene().world().transform(entity)->position==initial.position);
        REQUIRE(session.scene().world().rigid_body(entity)->velocity==velocity);
    }
    const auto* active=&session.scene();
    REQUIRE_THROWS(session.select(scene_config("stress-tower",1001)));
    REQUIRE(&session.scene()==active);
    REQUIRE_THROWS(session.select({SceneKind::sphere_rain,0,1}));
    REQUIRE(&session.scene()==active);
}
TEST_CASE("Studio reset clears residual time and pending steps") {
    StudioSession session(scene_config("sphere-rain",8));
    session.advance(FixedStepper::step_seconds*0.75);
    session.reset();
    session.advance(100);
    session.advance(100); // Includes time spent building/resetting the preceding frame.
    REQUIRE(session.ticks()==0);
    REQUIRE(session.dropped_seconds()==0);
    session.advance(FixedStepper::step_seconds*0.5);
    REQUIRE(session.ticks()==0);
    session.advance(FixedStepper::step_seconds*0.5);
    REQUIRE(session.ticks()==1);
    session.set_paused(true);
    session.request_step();
    session.reset();
    session.advance(0);
    REQUIRE(session.ticks()==0);
    REQUIRE_THROWS(session.advance(-1));
    REQUIRE_THROWS(session.advance(std::numeric_limits<double>::quiet_NaN()));
}

TEST_CASE("Sandbox authors supported physical shapes and restores the experiment after stepping") {
    StudioSession session(scene_config("sandbox"));
    REQUIRE(session.paused());auto& e=*session.scene().editor();
    REQUIRE(e.items().size()==3);
    const Camera camera=session.scene().camera();
    REQUIRE(glm::distance(camera_ray(camera,{0,0},1.5F).direction,camera.direction())<.0001F);
    for(auto shape:{Primitive::cube,Primitive::sphere,Primitive::platform,Primitive::ramp,Primitive::wall,Primitive::plane}){
        auto spec=primitive_spec(shape,{4,3,-4});
        auto id=e.create(spec);
        REQUIRE(e.selected()->entity==id);REQUIRE(e.world().collider(id)!=nullptr);
        spec.pose.scale={2,1,3};spec.gravity=false;e.change(spec);
        if(shape==Primitive::sphere)REQUIRE(std::get<SphereCollider>(*e.world().collider(id)).radius==2);
        else if(shape==Primitive::plane)REQUIRE(e.world().rigid_body(id)->inverse_mass()==0);
        else REQUIRE(std::get<BoxCollider>(*e.world().collider(id)).half_extents==spec.pose.scale);
        REQUIRE_FALSE(e.world().rigid_body(id)->gravity_enabled);
        e.duplicate();auto copy=e.selected()->entity;REQUIRE(copy!=id);
        e.erase();REQUIRE_FALSE(e.world().alive(copy));REQUIRE(e.selected()==nullptr);
        e.select(id);e.erase();
    }
    auto o=primitive_spec(Primitive::sphere,{0,5,0});o.velocity={1,0,0};
    auto id=e.create(o);e.pick({{0,5,5},{0,0,-1}});REQUIRE(e.selected()->entity==id);
    auto bad=o;bad.pose.scale.x=-1;REQUIRE_THROWS(e.change(bad));REQUIRE(e.world().transform(id)->scale==o.pose.scale);
    session.request_step();session.advance(0);REQUIRE(session.ticks()==1);
    REQUIRE(e.world().transform(id)->position!=o.pose.position);REQUIRE_THROWS(e.erase());
    session.reset();REQUIRE(e.building());REQUIRE(session.paused());REQUIRE(session.ticks()==0);
    REQUIRE(e.world().transform(id)->position==o.pose.position);REQUIRE(e.world().rigid_body(id)->velocity==o.velocity);
    e.pick({{0,100,0},{0,1,0}});REQUIRE(e.selected()==nullptr);
}

TEST_CASE("Supported sandbox bodies settle, wake under force, and fall if support is removed") {
    StudioSession session(scene_config("sandbox"));auto& e=*session.scene().editor();
    auto bottom=e.create(primitive_spec(Primitive::cube,{4,.65F,0}));
    auto top=e.create(primitive_spec(Primitive::cube,{4,1.95F,0}));
    auto floor=e.items()[0].entity;
    session.set_paused(false);
    for(int i=0;i<720;++i)session.advance(FixedStepper::step_seconds);
    REQUIRE(e.world().rigid_body(bottom)->sleeping());
    REQUIRE(e.world().rigid_body(top)->sleeping());
    REQUIRE(e.world().transform(bottom)->position.y>.62F);
    e.world().rigid_body(top)->add_force({240,0,0});
    session.advance(FixedStepper::step_seconds);
    REQUIRE_FALSE(e.world().rigid_body(top)->sleeping());
    REQUIRE(e.world().rigid_body(top)->velocity.x>0);
    REQUIRE(e.world().destroy(floor));
    for(int i=0;i<20;++i)session.advance(FixedStepper::step_seconds);
    REQUIRE_FALSE(e.world().rigid_body(bottom)->sleeping());
    REQUIRE(e.world().rigid_body(bottom)->velocity.y<0);
}

TEST_CASE("Structural Lab holds a stable tower then transfers projectile momentum and resets") {
    StudioSession s(scene_config("structural-lab"));auto& e=*s.scene().editor();REQUIRE(e.items().size()==27);
    REQUIRE(e.launch_ready());auto projectile=e.projectile();auto start=e.world().transform(projectile)->position;
    s.collect_analysis(true);s.set_paused(false);
    for(int i=0;i<240;++i)s.advance(FixedStepper::step_seconds);
    REQUIRE(e.world().transform(projectile)->position==start);
    float drift=0;
    for(const auto& item:e.items())if(item.authored.finish==Finish::wood)
        drift=std::max(drift,glm::distance(e.world().transform(item.entity)->position,item.authored.pose.position));
    REQUIRE(drift<.15F);REQUIRE(s.collision_stats().contacts>0);REQUIRE(s.collision_stats().candidate_pairs>=s.collision_stats().collision_checks);
    e.launch();REQUIRE_FALSE(e.launch_ready());
    for(int i=0;i<240;++i)s.advance(FixedStepper::step_seconds);
    int displaced=0;
    for(const auto& item:e.items())if(item.authored.finish==Finish::wood){
        auto p=e.world().transform(item.entity)->position;REQUIRE(std::isfinite(glm::length(p)));REQUIRE(p.y>-.5F);
        if(glm::distance(p,item.authored.pose.position)>1)++displaced;
    }
    CAPTURE(s.ticks(),e.world().transform(projectile)->position.x,e.world().transform(projectile)->position.y,e.world().rigid_body(projectile)->velocity.x,drift);
    REQUIRE(displaced>=6);
    s.reset();REQUIRE(e.launch_ready());REQUIRE(e.world().transform(projectile)->position==start);
    for(const auto& item:e.items())REQUIRE(e.world().transform(item.entity)->position==item.authored.pose.position);
}

#include <coresim/studio/SceneFile.hpp>
#include <fstream>
#include <chrono>
#include <cstdlib>
TEST_CASE("History coalesces axis gestures and reconstructs deleted entities without stale selection") {
    StudioSession s(scene_config("structural-lab"));auto& e=*s.scene().editor();REQUIRE_FALSE(e.can_undo());
    auto original=e.projectile();auto spec=e.selected()->authored;auto initial=spec.pose;
    e.begin_gesture();for(int i=1;i<=4;++i){spec.pose.position.x=static_cast<float>(i);e.change(spec);}e.end_gesture();
    e.undo();REQUIRE(e.selected()->authored.pose.position==initial.position);REQUIRE_FALSE(e.can_undo());
    e.redo();REQUIRE(e.selected()->authored.pose.position.x==4);
    e.erase();REQUIRE_FALSE(e.launch_ready());REQUIRE_FALSE(e.world().alive(original));
    e.undo();REQUIRE(e.launch_ready());REQUIRE(e.selected()->entity!=original);REQUIRE(e.selected()->entity==e.projectile());
    e.redo();REQUIRE_FALSE(e.launch_ready());e.undo();e.duplicate();
    REQUIRE_FALSE(e.can_redo());REQUIRE(e.selected()->entity!=e.projectile());e.undo();REQUIRE(e.selected()->entity==e.projectile());
    s.set_paused(false);REQUIRE_FALSE(e.can_undo());s.reset();REQUIRE(e.can_undo());
}
TEST_CASE("Scene serialization restores authored experiment and rejects corrupt replacements atomically") {
    auto path=std::filesystem::temp_directory_path()/("coresim-scene-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".json");
    struct Clean{std::filesystem::path p;~Clean(){std::error_code ec;std::filesystem::remove(p,ec);}} clean{path};
    StudioSession s(scene_config("structural-lab"));auto& e=*s.scene().editor();
    if(const char* sample=std::getenv("CORESIM_SAMPLE_SCENE"))write_scene_file(sample,SceneKind::structural_lab,e,s.scene().camera());
    auto o=e.selected()->authored;o.pose.position={-8,2,1};o.mass=36;o.gravity=false;o.friction=.31F;o.angular={1,2,3};e.change(o);
    e.set_launch_velocity({12,2,0});
    Camera camera({1,8,9},-.8F,-.3F);write_scene_file(path,SceneKind::structural_lab,e,camera);
    auto doc=read_scene_file(path);REQUIRE(glm::distance(doc.camera.direction(),camera.direction())<1e-5F);
    REQUIRE(doc.camera.position()==camera.position());
    s.select(scene_config("sandbox"));s.load(doc);auto* restored=s.scene().editor();
    REQUIRE(s.paused());REQUIRE(s.ticks()==0);REQUIRE(restored->items().size()==27);
    auto projectile=restored->projectile();REQUIRE(restored->launch_ready());
    REQUIRE(restored->world().rigid_body(projectile)->mass()==36);
    REQUIRE(restored->world().rigid_body(projectile)->angular_velocity==o.angular);
    REQUIRE(restored->world().transform(projectile)->position==o.pose.position);
    REQUIRE(restored->launch_velocity()==glm::vec3(12,2,0));REQUIRE_FALSE(restored->can_undo());
    doc.objects.back().mass=-1;REQUIRE_THROWS(s.load(doc));REQUIRE(s.scene().editor()==restored);REQUIRE(restored->world().alive(projectile));
    for(const auto& invalid:std::vector<std::string>{"{}","{} false","[]","{\"schema\":200}",std::string(100,'[')}){
        {std::ofstream f(path);f<<invalid;}REQUIRE_THROWS(read_scene_file(path));
    }
}

TEST_CASE("Launch velocity edits coalesce, validate and replay without moving the projectile") {
    StudioSession session(scene_config("structural-lab"));
    auto& editor=*session.scene().editor();
    const auto original=editor.launch_velocity();
    editor.begin_gesture();
    editor.set_launch_velocity({12,2,0});
    editor.set_launch_velocity({15,3,0});
    editor.end_gesture();
    editor.undo();
    REQUIRE(editor.launch_velocity()==original);
    REQUIRE_FALSE(editor.can_undo());
    REQUIRE_THROWS_AS(editor.set_launch_velocity({101,0,0}),std::invalid_argument);
    editor.set_launch_velocity(original);
    REQUIRE(editor.can_redo());
    editor.redo();
    REQUIRE(editor.launch_velocity()==glm::vec3(15,3,0));
    auto* body=editor.world().rigid_body(editor.projectile());
    REQUIRE(body->velocity==glm::vec3(0));
    session.set_paused(false);
    REQUIRE_THROWS_AS(editor.set_launch_velocity({1,0,0}),std::logic_error);
    editor.launch();
    REQUIRE(body->velocity==glm::vec3(15,3,0));
}

TEST_CASE("Particle Lab replays seeded presets and preserves exact CPU parity across switches") {
    JobSystem jobs(3);
    for(const auto count:{1000U,10000U,100000U}) {
        StudioSession session(scene_config("particle-lab",count,7));
        session.set_particle_collisions(particles::CollisionMode::off);
        REQUIRE(session.paused());
        REQUIRE(session.scene().world().size()==0);
        REQUIRE(session.particle_lab()->state().size()==count);
        particles::ParticleSimulation reference({count,7,{0,0,0}});
        session.advance(60);
        REQUIRE(session.ticks()==0);
        for(int tick=0;tick<12;++tick){
            session.set_particle_parallel(tick%2==1);
            session.request_step();session.advance(1,nullptr,&jobs);
            (void)reference.step_serial();
            REQUIRE(particles::compare(reference.state(),session.particle_lab()->state()).equal);
            REQUIRE(session.ticks()==reference.ticks());
            REQUIRE(session.particle_workers()==(tick%2==1?3:0));
        }
        session.reset();reference.reset();
        REQUIRE(session.paused());REQUIRE(session.ticks()==0);
        REQUIRE(particles::compare(reference.state(),session.particle_lab()->state()).equal);
        REQUIRE(session.particle_tick_ms()==0);
        session.request_step();
        REQUIRE_THROWS(session.advance(0)); // No silent serial fallback when a pool is missing.
        REQUIRE(session.ticks()==0);
        REQUIRE(session.particle_lab()->ticks()==0);
        REQUIRE_THROWS(session.select(scene_config("particle-lab",100001)));
        REQUIRE(session.particle_lab()->state().size()==count);
        session.set_particle_parallel(false);
        session.set_paused(false);
        session.advance(FixedStepper::step_seconds,nullptr,&jobs); // Rebase after Resume.
        session.advance(FixedStepper::step_seconds,nullptr,&jobs);
        (void)reference.step_serial();
        session.set_particle_parallel(true);
        session.advance(FixedStepper::step_seconds,nullptr,&jobs);
        (void)reference.step_serial();
        REQUIRE_FALSE(session.paused());
        REQUIRE(session.ticks()==2);
        REQUIRE(particles::compare(reference.state(),session.particle_lab()->state()).equal);
        session.select(scene_config("sandbox"));
        REQUIRE(session.particle_lab()==nullptr);
    }
}

TEST_CASE("Particle Lab collision mode changes preserve state and enforce the naive limit") {
    using particles::CollisionMode;
    StudioSession session(scene_config("particle-lab",1000,7));
    REQUIRE(session.particle_lab()->collision_mode()==CollisionMode::spatial);
    const auto seeded=particles::digest(session.particle_lab()->state());
    session.set_particle_collisions(CollisionMode::naive);
    REQUIRE(particles::digest(session.particle_lab()->state())==seeded);
    session.request_step();session.advance(0);
    REQUIRE(session.particle_lab()->collision_stats().candidates==499500);
    const auto stepped=particles::digest(session.particle_lab()->state());
    session.set_particle_collisions(CollisionMode::spatial);
    REQUIRE(particles::digest(session.particle_lab()->state())==stepped);
    REQUIRE(session.ticks()==1);
    session.reset();
    REQUIRE(particles::digest(session.particle_lab()->state())==seeded);
    REQUIRE(session.particle_lab()->collision_mode()==CollisionMode::spatial);
    session.select(scene_config("particle-lab",10000,7));
    const auto larger=particles::digest(session.particle_lab()->state());
    REQUIRE_THROWS(session.set_particle_collisions(CollisionMode::naive));
    REQUIRE(session.particle_lab()->collision_mode()==CollisionMode::spatial);
    REQUIRE(particles::digest(session.particle_lab()->state())==larger);
}
