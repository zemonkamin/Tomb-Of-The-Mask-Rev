#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalActors.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
namespace {
float Distance2(float ax,float ay,float bx,float by,float px,float py) {
    const float dx=bx-ax,dy=by-ay,length=dx*dx+dy*dy;
    const float t=length>0?std::max(0.0f,std::min(1.0f,((px-ax)*dx+(py-ay)*dy)/length)):0;
    const float x=ax+dx*t-px,y=ay+dy*t-py;
    return x*x+y*y;
}
}
unsigned GameSession::Random(unsigned limit) {
    // Original ranges/patterns are recovered; its Unity RNG state is unavailable.
    randomState^=randomState<<13;randomState^=randomState>>17;randomState^=randomState<<5;
    return limit?randomState%limit:0;
}
void GameSession::InitializeMonkeys() {
    monkeys.clear();rocks.clear();monkeyTriggers.assign(cells.size(),0);
    // ProcessMonkeysAndSnakes replaces these markers with ordinary coins.
    for(size_t i=0;i<cells.size();++i)if(cells[i]>=13&&cells[i]<=15) {
        monkeyTriggers[i]=cells[i]-12;cells[i]=19;
    }
}
void GameSession::ActivateMonkeyTrigger(int index) {
    if(index<0||index>=int(monkeyTriggers.size()))return;
    const unsigned count=monkeyTriggers[index];
    if(!count)return;
    monkeyTriggers[index]=0;
    if(PowerupActive(2))return;
    AddMonkeys(count,float(index%width));
}
void GameSession::AddMonkeys(unsigned count,float centerX) {
    const unsigned spacing=Random(count==2?6:2)+3;
    int column=int(Random(count==1?9:9-spacing*(count-1)))-4;
    const unsigned pattern=count==1?0:Random(count==2?3:5);
    for(unsigned i=0;i<count;++i) {
        Monkey monkey;monkey.x=centerX+column;
        monkey.delay=OriginalActors::MonkeyDelays[pattern][i];
        monkey.offset=OriginalActors::MonkeyInitialOffset;
        monkey.y=cameraY-monkey.offset/.12f;
        monkeys.push_back(monkey);column+=spacing;
    }
}
void GameSession::CheckMonkeyContact(float ax,float ay,float bx,float by) {
    if(state!=State::Playing)return;
    const float radius=(OriginalActors::PlayerRadius+OriginalActors::RockRadius)/.12f;
    for(auto& rock:rocks)if(rock.alive&&rock.collidable&&Distance2(ax,ay,bx,by,rock.x,rock.y)<radius*radius) {
        if(ConsumeShield()){rock.collidable=false;lavaInverted=true;}else Die();return;
    }
}
void GameSession::TickMonkeys() {
    using namespace OriginalActors;
    for(auto& monkey:monkeys) {
        if(!monkey.alive)continue;
        if(monkey.phase==0) {
            monkey.delay-=FixedStep();
            if(monkey.delay<=0){monkey.phase=1;sounds.push_back(L"monkeyInAudio");}
            else continue;
        } else if(monkey.phase==3) {
            monkey.wait-=FixedStep();
            if(monkey.wait<=0) {
                monkey.phase=4;monkey.animation=0;
                Rock rock;rock.x=monkey.x;rock.y=monkey.y+.05f/.12f;rock.speed=RockSpeed;
                rocks.push_back(rock);sounds.push_back(L"monkeyAttackAudio");
            }
        } else if(monkey.phase==4) {
            monkey.attack-=FixedStep();
            if(monkey.attack<=0){monkey.phase=2;sounds.push_back(L"monkeyOutAudio");}
        }
        monkey.animation+=FixedStep();
        if(monkey.phase==1) {
            monkey.offset=std::max(MonkeyAttackOffset,monkey.offset-FixedStep());
            if(monkey.offset<=MonkeyAttackOffset){monkey.phase=3;monkey.bobDirection=-1;}
        } else if(monkey.phase==2) {
            monkey.offset+=FixedStep();
            if(monkey.offset>=MonkeyInitialOffset)monkey.alive=false;
        } else if(monkey.phase==3||monkey.phase==4) {
            monkey.bob+=FixedStep()*monkey.bobDirection;
            if(std::abs(monkey.bob)>.15f){monkey.bobDirection=-monkey.bobDirection;monkey.bob=monkey.bobDirection*.1f;}
            monkey.offset=MonkeyAttackOffset+monkey.bob*.2f;
        }
        monkey.y=cameraY-monkey.offset/.12f;
    }
    for(auto& rock:rocks)if(rock.alive) {
        if(PowerupActive(2)){rock.alive=false;continue;}
        const float oldY=rock.y;
        rock.speed+=FixedStep()*3;
        rock.y+=FixedStep()*rock.speed/.12f;
        // RockController has no wall raycast; lifetime is relative to the camera.
        if(rock.y>cameraY+1.6f/.12f)rock.alive=false;
        const float radius=(PlayerRadius+RockRadius)/.12f;
        if(rock.alive&&rock.collidable&&state==State::Playing&&Distance2(rock.x,oldY,rock.x,rock.y,x,y)<radius*radius) {
            if(ConsumeShield()){rock.collidable=false;lavaInverted=true;}else Die();
        }
    }
    monkeys.erase(std::remove_if(monkeys.begin(),monkeys.end(),[](const Monkey& m){return !m.alive;}),monkeys.end());
    rocks.erase(std::remove_if(rocks.begin(),rocks.end(),[](const Rock& r){return !r.alive;}),rocks.end());
    CheckMonkeyContact(x,y,x,y);
}
}
