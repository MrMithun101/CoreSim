#include <coresim/core/Window.hpp>
#include <coresim/jobs/JobSystem.hpp>
#include <coresim/ui/ProfilerPanel.hpp>
#include <coresim/ui/StudioPanel.hpp>
#include <coresim/studio/StudioSession.hpp>
#include <coresim/renderer/Renderer.hpp>
#include <imgui.h>
#include <imgui_internal.h>
#include <glad/gl.h>
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <fstream>
#include <vector>
using namespace coresim;
TEST_CASE("Studio controls select scenes and drive paused simulation through the UI") {
    GlfwRuntime runtime;
    Window window(runtime,1280,720,false);
    ProfilerPanel ui(window);
    StudioPanel panel;
    StudioSession session;
    JobSystem jobs(3);
    Renderer renderer(CORESIM_SHADER_DIR);
    auto camera=session.scene().camera();
    Profiler profiler;
    GLuint framebuffer{},texture{},depth{};
    glGenFramebuffers(1,&framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1280,720,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    glGenRenderbuffers(1,&depth);
    glBindRenderbuffer(GL_RENDERBUFFER,depth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,1280,720);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
    REQUIRE(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    const auto frame=[&] {
        ui.begin_frame();
        ImGui::GetIO().DisplaySize={1280,720};
        ImGui::GetIO().DisplayFramebufferScale={1,1};
        if (panel.draw(session,camera)) { camera=session.scene().camera(); }
        session.advance(0,nullptr,&jobs);
        const auto render_start=Profiler::Clock::now();
        if(const auto* lab=session.particle_lab())renderer.draw_particles(1280,720,camera.projection(1280.F/720.F)*camera.view(),lab->state(),lab->collision_mode()!=particles::CollisionMode::off);
        else renderer.draw(1280,720,camera.projection(1280.F/720.F)*camera.view(),session.scene().world());
        panel.set_submission_ms(std::chrono::duration<double,std::milli>(Profiler::Clock::now()-render_start).count());
        if((!session.scene().editor() && !session.scene().game() && !session.particle_lab()) || panel.analyze()) ui.draw(profiler,true);
        panel.draw_particle_debug(session,camera);
        panel.draw_game_feedback(session,camera);
        ui.render();
        REQUIRE(ImGui::GetDrawData()->TotalVtxCount>0);
        REQUIRE(glGetError()==GL_NO_ERROR);
    };
    for (int i=0;i<3;++i) { frame(); }
    const auto click=[&](float x,float y) {
        for (const bool down:{true,false}) {
            ImGui::GetIO().AddMousePosEvent(x,y);
            ImGui::GetIO().AddMouseButtonEvent(0,down);
            frame();
        }
    };
    click(40,87);
    REQUIRE(session.paused());
    click(120,87);
    REQUIRE(session.ticks()==1);
    frame();
    REQUIRE(session.ticks()==1);
    click(200,87);
    REQUIRE(session.ticks()==0);
    REQUIRE(session.paused());
    if (const auto* path=std::getenv("CORESIM_STUDIO_IMAGE")) {
        std::vector<unsigned char> pixels(1280*720*4);
        glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        std::ofstream image(path,std::ios::binary);
        image << "P6\n1280 720\n255\n";
        for (int y=719;y>=0;--y) {
            for (int x=0;x<1280;++x) {
                image.write(reinterpret_cast<const char*>(pixels.data()+static_cast<std::size_t>((y*1280+x)*4)),3);
            }
        }
        REQUIRE(image.good());
    }
    for (int index=0;index<4;++index) {
        click(210,65);
        frame();
        click(55,85.F+static_cast<float>(index)*17.F);
        const SceneKind expected[]={SceneKind::stress_tower,SceneKind::sphere_rain,SceneKind::particle_storm,SceneKind::collision_demo};
        REQUIRE(session.scene().config().kind==expected[index]);
        REQUIRE(session.paused());
        REQUIRE(session.ticks()==0);
    }
    click(40,87);
    REQUIRE_FALSE(session.paused());
    session.select(scene_config("sandbox"));camera=session.scene().camera();
    frame();frame();
    auto& editor=*session.scene().editor();
    const auto sphere=editor.items().back().entity;
    auto pos=editor.world().transform(sphere)->position;
    auto clip=camera.projection(1280.F/720.F)*camera.view()*glm::vec4(pos,1);
    click((1+clip.x/clip.w)*640,(1-clip.y/clip.w)*360);
    REQUIRE(editor.selected()!=nullptr);
    REQUIRE(editor.selected()->entity==sphere);
    if(const auto* path=std::getenv("CORESIM_EDITOR_IMAGE")) {
        frame();
        std::vector<unsigned char> pixels(1280*720*4);
        glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        std::ofstream image(path,std::ios::binary);image<<"P6\n1280 720\n255\n";
        for(int y=719;y>=0;--y)for(int x=0;x<1280;++x)
            image.write(reinterpret_cast<const char*>(pixels.data()+static_cast<std::size_t>((y*1280+x)*4)),3);
        REQUIRE(image.good());
    }
    const auto count=editor.items().size();
    click(35,228); // Cube in the creation palette.
    REQUIRE(editor.items().size()==count+1);REQUIRE(editor.selected()->authored.primitive==Primitive::cube);
    const auto held=editor.selected()->entity;
    const auto before=editor.selected()->authored.pose.position;
    auto project=[&](glm::vec3 p){auto c=camera.projection(1280.F/720.F)*camera.view()*glm::vec4(p,1);return glm::vec2((1+c.x/c.w)*640,(1-c.y/c.w)*360);};
    auto origin=project(before);
    auto arm=project(before+glm::vec3(std::clamp(glm::distance(camera.position(),before)*.12F,.3F,15.F),0,0))-origin;
    auto handle=origin+arm*.8F;auto end=handle+glm::normalize(arm)*38.F;
    auto& io=ImGui::GetIO();io.AddMousePosEvent(handle.x,handle.y);frame();
    io.AddMouseButtonEvent(0,true);frame();io.AddMousePosEvent(end.x,end.y);frame();
    io.AddMouseButtonEvent(0,false);frame();
    REQUIRE(editor.selected()->entity==held);REQUIRE(editor.selected()->authored.pose.position.x>before.x+.15F);
    editor.undo();REQUIRE(editor.selected()->authored.pose.position==before);
    session.select(scene_config("structural-lab"));camera=session.scene().camera();frame();frame();
    auto capture_lab=[&](const char* path){
        if(!path)return;
        frame();std::vector<unsigned char> pixels(1280*720*4);
        glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        std::ofstream image(path,std::ios::binary);image<<"P6\n1280 720\n255\n";
        for(int y=719;y>=0;--y)for(int x=0;x<1280;++x)
            image.write(reinterpret_cast<const char*>(pixels.data()+static_cast<std::size_t>((y*1280+x)*4)),3);
        REQUIRE(image.good());
    };
    capture_lab(std::getenv("CORESIM_LAB_IMAGE"));
    session.set_paused(false);session.scene().editor()->launch();
    for(int i=0;i<120;++i)session.advance(FixedStepper::step_seconds);
    capture_lab(std::getenv("CORESIM_IMPACT_IMAGE"));
    session.select(scene_config("particle-lab",100000,7));camera=session.scene().camera();
    frame();frame();
    REQUIRE(renderer.stats().objects==100000);
    REQUIRE(renderer.stats().draw_calls==1);
    REQUIRE(renderer.stats().uploaded_bytes==100000*16*sizeof(float));
    std::vector<unsigned char> particle_pixels(1280*720*4);
    glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,particle_pixels.data());
    std::size_t colored=0;
    for(int y=0;y<720;++y)for(int x=400;x<900;++x){
        const auto i=static_cast<std::size_t>((y*1280+x)*4);
        if(particle_pixels[i]>40 || particle_pixels[i+1]>40 || particle_pixels[i+2]>40)++colored;
    }
    REQUIRE(colored>1000); // Geometry is visible outside the control panel.
    click(30,209);REQUIRE(session.particle_lab()->state().size()==1000);
    click(63,209);REQUIRE(session.particle_lab()->state().size()==10000);
    click(105,209);REQUIRE(session.particle_lab()->state().size()==100000);
    const auto seeded=particles::digest(session.particle_lab()->state());
    click(230,232);frame();click(90,272); // Allow the popup to settle before choosing a row.
    REQUIRE(session.particle_parallel());
    REQUIRE(particles::digest(session.particle_lab()->state())==seeded);
    session.request_step();frame();REQUIRE(session.particle_workers()==3);
    ImGui::GetIO().AddMousePosEvent(1200,650);frame();
    capture_lab(std::getenv("CORESIM_PARTICLE_LAB_IMAGE"));
    session.reset();frame();
    click(40,87);REQUIRE_FALSE(session.paused());
    click(40,87);REQUIRE(session.paused());
    click(120,87);REQUIRE(session.ticks()==1);
    click(200,87);REQUIRE(session.ticks()==0);
    // Rejected expensive mode changes preserve the live scene.
    const auto before_rejection=particles::digest(session.particle_lab()->state());
    click(1145,48);frame();click(1000,89);
    REQUIRE(session.particle_lab()->collision_mode()==particles::CollisionMode::spatial);
    REQUIRE(particles::digest(session.particle_lab()->state())==before_rejection);
    click(30,209);
    click(1145,48);frame();click(1000,89);
    REQUIRE(session.particle_lab()->collision_mode()==particles::CollisionMode::naive);
    click(120,87);
    REQUIRE(session.particle_lab()->collision_stats().candidates==499500);
    const auto before_switch=particles::digest(session.particle_lab()->state());
    click(1145,48);frame();click(1000,106);
    REQUIRE(session.particle_lab()->collision_mode()==particles::CollisionMode::spatial);
    REQUIRE(particles::digest(session.particle_lab()->state())==before_switch);
    click(200,87); // Inspect initial overlaps, before the solver separates them.
    click(1020,455);frame(); // Inspect first contact.
    const auto previous_camera=camera.position();
    click(1000,273); // Frame particle.
    REQUIRE(glm::distance(previous_camera,camera.position())>1);
    ImGui::GetIO().AddMousePosEvent(1200,650);frame();
    capture_lab(std::getenv("CORESIM_PARTICLE_COLLISION_IMAGE"));
    std::vector<unsigned char> inspection_pixels(1280*720*4);
    glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,inspection_pixels.data());
    std::size_t red=0;
    for(int y=0;y<720;++y)for(int x=400;x<900;++x){
        const auto i=static_cast<std::size_t>((y*1280+x)*4);
        if(inspection_pixels[i]>200 && inspection_pixels[i+1]<150 && inspection_pixels[i+2]<150)++red;
    }
    REQUIRE(red>5); // Actual contact/normal overlay appears outside both panels.
    session.select(scene_config("build-break")); camera=session.scene().camera();
    frame(); frame();
    auto& game=*session.scene().game();
    click(42,174); REQUIRE(game.blocks().size()==1);
    for(const bool down:{true,false}) {
        ImGui::GetIO().AddMousePosEvent(42,174);
        ImGui::GetIO().AddMouseButtonEvent(1,down);frame();
    }
    REQUIRE(game.blocks().empty());
    const auto aim_mouse=[&](glm::vec3 p) {auto pixel=project(p);ImGui::GetIO().AddMousePosEvent(pixel.x,pixel.y);frame();frame();return pixel;};
    auto placement_pixel=aim_mouse({0,0,0});
    capture_lab(std::getenv("CORESIM_PLACEMENT_IMAGE"));
    click(placement_pixel.x,placement_pixel.y); REQUIRE(game.height(0,0)==1);
    placement_pixel=aim_mouse({0,1.001F,0});
    click(placement_pixel.x,placement_pixel.y); REQUIRE(game.height(0,0)==2);
    placement_pixel=aim_mouse({0,2.003F,0});
    for(const bool down:{true,false}) {
        ImGui::GetIO().AddMouseButtonEvent(1,down);frame();
        if(down) REQUIRE(panel.placement_captures_mouse());
    }
    REQUIRE(game.height(0,0)==1);
    // Right drag belongs to the camera and must never remove a block.
    placement_pixel=aim_mouse({0,1.001F,0});
    ImGui::GetIO().AddMouseButtonEvent(1,true);frame();
    ImGui::GetIO().AddMousePosEvent(placement_pixel.x+12,placement_pixel.y);frame();
    REQUIRE_FALSE(panel.placement_captures_mouse());
    ImGui::GetIO().AddMouseButtonEvent(1,false);frame();
    REQUIRE(game.height(0,0)==1);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl,true);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Z,true);frame();
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Z,false);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl,false);frame();
    REQUIRE(game.height(0,0)==2);
    // Undo button is the same model history as direct placement.
    click(195,374);REQUIRE(game.height(0,0)==1);
    click(195,374);REQUIRE(game.blocks().empty());
    // Invalid ground targets cannot consume the budget.
    placement_pixel=aim_mouse({3.06F,0,0});
    click(placement_pixel.x,placement_pixel.y);REQUIRE(game.blocks().empty());
    capture_lab(std::getenv("CORESIM_PLACEMENT_INVALID_IMAGE"));
    click(70,374); REQUIRE(game.blocks().size()==20);frame();
    capture_lab(std::getenv("CORESIM_BUILD_BREAK_IMAGE"));
    click(160,450); REQUIRE(game.phase()==BuildBreak::Phase::settle);
    for(int i=0;i<400;++i)session.advance(FixedStepper::step_seconds);
    REQUIRE(game.phase()==BuildBreak::Phase::aim);
    frame();frame();
    capture_lab(std::getenv("CORESIM_BUILD_BREAK_AIM_IMAGE"));
    click(160,230); REQUIRE(game.phase()==BuildBreak::Phase::flight);
    for(int i=0;i<120;++i)session.advance(FixedStepper::step_seconds);
    frame();capture_lab(std::getenv("CORESIM_MATCH_FLIGHT_IMAGE"));
    for(int i=0;i<610;++i)session.advance(FixedStepper::step_seconds);
    REQUIRE(game.shots()==1);REQUIRE(game.phase()==BuildBreak::Phase::aim);
    frame();capture_lab(std::getenv("CORESIM_MATCH_READY_IMAGE"));
    for(int shot=1;shot<3;++shot) {
        click(160,230);REQUIRE(game.phase()==BuildBreak::Phase::flight);
        for(int i=0;i<730;++i)session.advance(FixedStepper::step_seconds);
        frame();
    }
    REQUIRE(game.phase()==BuildBreak::Phase::result);
    REQUIRE(game.score(2)>0);
    capture_lab(std::getenv("CORESIM_MATCH_ROUND_IMAGE"));
    std::vector<unsigned char> match_pixels(1280*720*4);
    glReadPixels(0,0,1280,720,GL_RGBA,GL_UNSIGNED_BYTE,match_pixels.data());
    std::size_t amber=0;
    for(int y=0;y<500;++y)for(int x=334;x<1280;++x) {
        const auto i=static_cast<std::size_t>((y*1280+x)*4);
        if(match_pixels[i]>245 && match_pixels[i+1]>175 && match_pixels[i+1]<185 && match_pixels[i+2]>60 && match_pixels[i+2]<70)++amber;
    }
    REQUIRE(amber>20);
    const auto result_action=[&] {
        frame();frame(); // Let the new auto-sized card settle before clicking.
        const auto* card=ImGui::FindWindowByName("Match result");REQUIRE(card!=nullptr);
        click(card->Pos.x+card->Size.x*.5F,card->Pos.y+card->Size.y-45);
    };
    result_action();REQUIRE(game.round()==1);REQUIRE(game.phase()==BuildBreak::Phase::build);
    REQUIRE(game.blocks().empty());
    click(70,374);click(160,450);
    for(int i=0;i<400;++i)session.advance(FixedStepper::step_seconds);
    frame();REQUIRE(game.phase()==BuildBreak::Phase::aim);
    for(int shot=0;shot<3;++shot) {
        click(160,230);REQUIRE(game.phase()==BuildBreak::Phase::flight);
        for(int i=0;i<730;++i)session.advance(FixedStepper::step_seconds);
        frame();
    }
    REQUIRE(game.phase()==BuildBreak::Phase::result);
    capture_lab(std::getenv("CORESIM_MATCH_FINAL_IMAGE"));
    result_action();REQUIRE(game.round()==0);REQUIRE(game.phase()==BuildBreak::Phase::build);
    REQUIRE(game.score(1)==0);REQUIRE(game.score(2)==0);REQUIRE(game.blocks().empty());
    frame();REQUIRE_FALSE(ImGui::FindWindowByName("Match result")->Active);
    glDeleteRenderbuffers(1,&depth);
    glDeleteTextures(1,&texture);
    glDeleteFramebuffers(1,&framebuffer);
}
