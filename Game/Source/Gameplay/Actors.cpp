#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalActors.h"
#include "Core/Collision.h"
#include <algorithm>
#include <cmath>

namespace Tomb {
namespace {
// Minimum separation over a swept segment prevents fast player/projectile tunnelling.
float SegmentDistance2(float ax,float ay,float bx,float by,float cx,float cy) {
    const float dx=bx-ax,dy=by-ay;
    const float length=dx*dx+dy*dy;
    const float t=length>0?std::max(0.0f,std::min(1.0f,((cx-ax)*dx+(cy-ay)*dy)/length)):0;
    const float x=ax+dx*t-cx,y=ay+dy*t-cy;
    return x*x+y*y;
}
float SegmentBoxDistance2(float ax,float ay,float bx,float by,float cx,float cy,float half) {
    return Collision::SegmentBoxDistance2(ax,ay,bx,by,cx,cy,half);
}
bool ActorTouches(const Actor& actor,float ax,float ay,float bx,float by) {
    using namespace OriginalActors;
    if(!actor.alive||actor.kind==ActorKind::Cannon)return false;
    if(actor.kind==ActorKind::Fish)return actor.attacking&&actor.delay>0&&actor.frame>=2&&
        SegmentBoxDistance2(ax,ay,bx,by,actor.x,actor.y,FishAttackHalf/.12f)<(PlayerRadius/.12f)*(PlayerRadius/.12f);
    const bool bullet=actor.kind==ActorKind::Bullet;
    const float radius=(PlayerRadius+(bullet?BulletRadius:BatRadius))/.12f;
    const float offset=bullet?BulletOffset/.12f:0;
    return SegmentDistance2(ax,ay,bx,by,actor.x+actor.dx*offset,actor.y+actor.dy*offset)<radius*radius;
}
}
void GameSession::InitializeActors() {
    actors.clear();
    cannonTimer=1.0f;
    fishTimer=2.0f;
    fishRetractTimer=fishShotVolume=0;
    gameplayActive=false;
    for(int row=height-1;row>=0;--row)for(int column=0;column<width;++column) {
        Actor actor;
        if(ActorDirection(Tile(column,row),actor.kind,actor.dx,actor.dy)) {
            actor.x=float(column);actor.y=float(row);actors.push_back(actor);
        }
    }
}
bool GameSession::ActorWall(int tx,int ty) const {
    // Cannons are tagged "wall" in the original prefab, even though their map GIDs
    // do not participate in the decorative wall-neighbour calculation.
    const auto t=Tile(tx,ty);
    return IsSolid(tx,ty)||t==7;
}
void GameSession::CheckActorContact(float ax,float ay,float bx,float by) {
    if(state!=State::Playing)return;
    for(auto& actor:actors)if(!actor.playerContact&&ActorTouches(actor,ax,ay,bx,by)) {
        HitActor(actor);if(state!=State::Playing||movementInterrupted)return;
    }
}
void GameSession::TickActors() {
    using namespace OriginalActors;
    // GameController schedules one PlayShotFishesOut 0.7 seconds after the
    // shared shot event, using its saved maximum volume (not the later distance).
    if(fishRetractTimer>0) {
        fishRetractTimer-=FixedStep();
        if(fishRetractTimer<=0&&fishShotVolume>0)sounds.push_back(SoundCue(L"fishRetractAudio",fishShotVolume));
    }
    // Non-dot hazards use OnTriggerEnter2D. Keep one hit per continuous overlap,
    // including stationary players after the shield has absorbed a bat/fish.
    for(auto& actor:actors)if(!ActorTouches(actor,x,y,x,y))actor.playerContact=false;
    fishTimer-=FixedStep();
    if(fishTimer<=0) {
        do {fishTimer+=2.0f;}while(fishTimer<=0);
        if(gameplayActive&&!PowerupActive(2)) {
            float volume=0;
            for(auto& actor:actors)if(actor.kind==ActorKind::Fish) {
                actor.attacking=true;actor.delay=FishHold;actor.frame=0;
                actor.spriteTimer=1.0f/FishAnimationRate;volume=std::max(volume,GameplayAudio::Volume(x-actor.x,y-actor.y));
            }
            fishShotVolume=volume;fishRetractTimer=.7f;
            if(volume>0)sounds.push_back(SoundCue(L"fishShotAudio",volume));
        }
    }
    cannonTimer-=FixedStep();
    if(cannonTimer<=0) {
        do {cannonTimer+=1.0f;}while(cannonTimer<=0);
        if(gameplayActive&&!PowerupActive(2)) {
            const size_t count=actors.size();
            float volume=0;
            for(size_t i=0;i<count;++i)if(actors[i].kind==ActorKind::Cannon&&actors[i].alive) {
                actors[i].delay=CannonShotTime;
                Actor bullet;bullet.kind=ActorKind::Bullet;
                bullet.dx=actors[i].dx;bullet.dy=actors[i].dy;
                bullet.x=actors[i].x+bullet.dx;bullet.y=actors[i].y+bullet.dy;
                AddPlayerEffect(PlayerEffectKind::CannonShot,bullet.x,bullet.y);
                auto& effect=playerEffects.back();
                effect.rotation=(actors[i].dy?90.0f:0)-actors[i].rotation;
                effect.scaleX=float(actors[i].dy?-actors[i].dy:actors[i].dx);
                effect.rotor=actors[i].rotor;
                volume=std::max(volume,GameplayAudio::Volume(x-actors[i].x,y-actors[i].y));
                actors.push_back(bullet);
            }
            if(volume>0)sounds.push_back(SoundCue(L"cannonShotAudio",volume));
        }
    }
    for(auto& actor:actors) {
        if(!actor.alive)continue;
        if(PowerupActive(2)) {
            if(actor.kind==ActorKind::Bullet){AddPlayerEffect(PlayerEffectKind::IceDestroy,actor.x,actor.y);actor.alive=false;continue;}
            if(actor.kind==ActorKind::Bat)continue;
            if(actor.kind==ActorKind::Fish){actor.attacking=false;actor.delay=0;actor.frame%=4;}
        }
        actor.animationTime+=FixedStep();
        if(actor.kind==ActorKind::Fish) {
            if(actor.delay>0) {
                actor.delay=std::max(0.0f,actor.delay-FixedStep());
                if(actor.delay==0)actor.frame=std::min(actor.frame,2);
            }
            actor.spriteTimer-=FixedStep();
            if(actor.spriteTimer<=.000001f) {
                actor.spriteTimer+=1.0f/FishAnimationRate;
                if(!actor.attacking)actor.frame=(actor.frame+1)%4;
                else if(actor.delay>0){if(++actor.frame>=5)actor.frame=3;}
                else if(--actor.frame<0){actor.frame=0;actor.attacking=false;}
            }
            continue;
        }
        if(actor.delay>0) {
            actor.delay=std::max(0.0f,actor.delay-FixedStep());
            continue;
        }
        if(actor.kind==ActorKind::Cannon)continue;
        const float oldX=actor.x,oldY=actor.y;
        float remaining=(actor.kind==ActorKind::Bat?BatSpeed:BulletSpeed)/.12f*FixedStep();
        for(int crossing=0;remaining>0&&crossing<16;++crossing) {
            // Ray starts half a tile forward. A solid cell stops the actor one
            // full tile before its centre, as StoppedByTransform specifies.
            const float along=actor.dx?actor.x:actor.y;
            const int sign=actor.dx?actor.dx:actor.dy;
            const int boundary=sign>0?int(std::floor(along+.00001f)):int(std::ceil(along-.00001f));
            const int next=boundary+sign;
            const int tx=actor.dx?next:int(std::round(actor.x));
            const int ty=actor.dy?next:int(std::round(actor.y));
            if(ActorWall(tx,ty)) {
                const float stop=float(next-sign);
                const float distance=std::max(0.0f,(stop-along)*sign);
                const float step=std::min(distance,remaining);
                actor.x+=actor.dx*step;actor.y+=actor.dy*step;remaining-=step;
                if(distance<=step+.00001f) {
                    if(actor.kind==ActorKind::Bullet){
                        AddPlayerEffect(PlayerEffectKind::BulletBang,actor.x,actor.y);
                        auto& effect=playerEffects.back();effect.rotation=actor.dy?(actor.dy>0?-90.0f:90.0f):0;effect.scaleX=actor.dx<0?-1.0f:1.0f;
                        actor.alive=false;
                    }
                    else {
                        actor.dx=-actor.dx;actor.dy=-actor.dy;
                        actor.delay=BatCooldown;
                        const float volume=GameplayAudio::Volume(x-actor.x,y-actor.y);
                        if(volume>0)sounds.push_back(SoundCue(L"batStopAudio",volume));
                    }
                    break;
                }
            } else {
                const float distance=(float(next)-along)*sign;
                const float step=std::min(distance,remaining);
                actor.x+=actor.dx*step;actor.y+=actor.dy*step;remaining-=step;
                if(step<=0)break;
            }
        }
        if(actor.alive) {
            const bool bullet=actor.kind==ActorKind::Bullet;
            const float radius=(PlayerRadius+(bullet?BulletRadius:BatRadius))/.12f;
            const float offset=bullet?BulletOffset/.12f:0;
            if(SegmentDistance2(oldX+actor.dx*offset,oldY+actor.dy*offset,
                actor.x+actor.dx*offset,actor.y+actor.dy*offset,x,y)<radius*radius&&state==State::Playing) {
                HitActor(actor);
            }
        }
    }
    actors.erase(std::remove_if(actors.begin(),actors.end(),[](const Actor& a){return !a.alive;}),actors.end());
    CheckActorContact(x,y,x,y);
}
}
