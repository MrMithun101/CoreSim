#include <coresim/studio/BuildBreak.hpp>
#include <coresim/physics/PhysicsSystem.hpp>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace coresim;
void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
template<class F> void rejects(F action) { bool threw=false;try{action();}catch(const std::exception&){threw=true;}check(threw,"action should be rejected"); }
void settle(BuildBreak& g) { g.starter();g.start_attack();g.after_step(3.1F);check(g.phase()==BuildBreak::Phase::aim,"aim after stable layout"); }
void lose(World& w, BuildBreak& g) { g.fire(0,8,16);w.transform(g.core())->position.x=.801F;g.after_step(.01F);check(g.core_lost(),"core loss latches");w.transform(g.core())->position={0,1.45F,0};g.after_step(.36F);check(g.phase()==BuildBreak::Phase::result,"early loss finishes round"); }
int main() {
    try {
        World w;BuildBreak g(w,BuildBreak::Mode::protect_core);
        check(w.alive(g.core()),"core exists");check(!g.core_lost(),"initial core safe");
        rejects([&]{g.add(0,0);});rejects([&]{g.retry_defense();});
        check(!g.placement({0,10,0},{0,-1,0})->valid(),"pedestal preview rejected");
        g.add(1,0);g.undo();check(g.blocks().empty(),"core does not consume blocks");
        settle(g);check(g.blocks().size()==20,"equal budget");
        g.fire(0,8,16);w.transform(g.core())->position.x=.8F;g.after_step(.01F);check(!g.core_lost(),"exact boundary safe");
        w.transform(g.core())->position.x=.801F;g.after_step(.01F);check(g.core_lost(),"boundary crossed");
        check(g.score(2)==0,"no score until aftermath");g.after_step(.36F);
        check(g.score(2)==1&&g.round_winner()==2,"attacker point");g.after_step(10);check(g.score(2)==1,"point awarded once");
        rejects([&]{g.fire(0,8,16);});g.retry_defense();check(g.score(2)==0&&g.blocks().size()==20&&!g.core_lost()&&g.shots()==0,"retry restores defense and score");
        g.start_attack();g.after_step(3.1F);
        for(int i=0;i<3;++i){g.fire(25,35,8);g.after_step(6.1F);}
        check(g.score(1)==1&&g.round_winner()==1,"surviving builder scores");
        g.swap_roles();check(g.score(1)==1&&g.blocks().empty()&&g.builder()==2,"swap retains prior point");
        settle(g);lose(w,g);check(g.score(1)==2,"same player can win twice");
        g.retry_defense();check(g.score(1)==1&&g.round()==1,"retry second round preserves first score");
        g.start_attack();w.transform(g.core())->position.y=.9F;g.after_step(3.1F);
        check(g.phase()==BuildBreak::Phase::build&&!g.core_lost()&&g.score(1)==1,"failed settle restores core without point");
        g.restart();check(g.score(1)==0&&g.score(2)==0&&g.round()==0&&g.blocks().empty(),"fresh match");
        settle(g);g.fire(0,8,16);w.transform(g.core())->position.z=std::numeric_limits<float>::quiet_NaN();g.after_step(.01F);check(g.core_lost(),"nonfinite core cannot win");
        World real;BuildBreak actual(real,BuildBreak::Mode::protect_core);PhysicsSystem physics;physics.enable_rest(true);
        actual.starter();actual.start_attack();
        for(int i=0;i<400&&actual.running();++i){physics.step(real,1.F/120);actual.after_step(1.F/120);}
        check(actual.phase()==BuildBreak::Phase::aim,"starter settles with real physics");
        for(int shot=0;shot<3&&actual.phase()==BuildBreak::Phase::aim;++shot){actual.fire(0,8,16);for(int i=0;i<800&&actual.running();++i){physics.step(real,1.F/120);actual.after_step(1.F/120);}}
        check(actual.phase()==BuildBreak::Phase::result,"real match resolves");check(actual.score(1)+actual.score(2)==1,"real match exactly one point");
        actual.retry_defense();actual.start_attack();
        for(int i=0;i<400&&actual.running();++i){physics.step(real,1.F/120);actual.after_step(1.F/120);}
        for(int shot=0;shot<3&&actual.phase()==BuildBreak::Phase::aim;++shot){actual.fire(25,35,22);for(int i=0;i<800&&actual.running();++i){physics.step(real,1.F/120);actual.after_step(1.F/120);}}
        check(actual.round_winner()==actual.builder(),"real missed shots preserve core");
        World classic_world;BuildBreak classic(classic_world);classic.starter();classic.start_attack();
        for(int i=0;i<400&&classic.running();++i){physics.step(classic_world,1.F/120);classic.after_step(1.F/120);}
        for(int shot=0;shot<3;++shot){classic.fire(0,8,16);for(int i=0;i<800&&classic.running();++i){physics.step(classic_world,1.F/120);classic.after_step(1.F/120);}}
        check(classic.phase()==BuildBreak::Phase::result&&classic.score(2)==classic.outside()&&classic.score(2)>0,"classic mode retains block scoring");
        std::cout<<"Protect the Core rules passed; real starter winner P"<<actual.round_winner()<<"\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
