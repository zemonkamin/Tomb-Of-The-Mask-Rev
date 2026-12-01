#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalMasks.h"
#include "Gameplay/OriginalPlayerEffects.h"
#include "Gameplay/OriginalWind.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
PlayerAnimation::PlayerAnimation() {
    color[0]=1;color[1]=246.0f/255;color[2]=0;
    for(int i=0;i<3;++i)blinkTarget[i]=blinkDelta[i]=0;
}
void PlayerAnimation::Reset() {
    *this=PlayerAnimation();pose=PlayerPose::Undefined;Change(PlayerPose::Arrive);
    opacity=0;fadeRemaining=2;
}
unsigned PlayerAnimation::FrameCount() const {
    switch(pose) {
    case PlayerPose::Arrive:return 8;case PlayerPose::Idle:return 6;
    case PlayerPose::Jump:return 3;case PlayerPose::LongJump:return 5;
    case PlayerPose::Run:return 10;default:return 6;
    }
}
const wchar_t* PlayerAnimation::Sprite(int index) const {
    const auto& mask=OriginalMasks::Catalog[std::max(0,std::min(15,index))];
    const wchar_t* const* frames=mask.idle;
    switch(pose) {
    case PlayerPose::Arrive:frames=mask.arrive;break;case PlayerPose::Jump:frames=mask.jump;break;
    case PlayerPose::LongJump:frames=mask.longJump;break;case PlayerPose::Run:frames=mask.run;break;
    default:break;
    }
    return frames[frame%FrameCount()];
}
void PlayerAnimation::Change(PlayerPose value) {
    // UpdatePlayerState does not restart an already active clip.
    if(pose==value)return;
    pose=value;frame=nextFrame=0;interval=timeout=1/rate;
}
void PlayerAnimation::Tick(float dt) {
    if(!visible||!std::isfinite(dt)||dt<=0)return;
    TickBlink(dt);
    if(fadeRemaining>0) {
        fadeRemaining=std::max(0.0f,fadeRemaining-dt);
        const float t=1-fadeRemaining/2;opacity=t*t;
    }
    timeout-=dt;
    if(timeout<=.000001f) {
        timeout+=interval;
        // UpdateFrames presents index 0 a second time on its first timeout.
        frame=nextFrame;nextFrame=(nextFrame+1)%FrameCount();
    }
}
void PlayerAnimation::Blink(float r,float g,float b) {
    const float base[3]={1,246.0f/255,0};const float target[3]={r,g,b};
    blinking=true;blinkPhase=0;blinkRemaining=OriginalWind::BlinkDurations[0];
    for(int i=0;i<3;++i){color[i]=base[i];blinkTarget[i]=target[i];blinkDelta[i]=target[i]-base[i];}
}
void PlayerAnimation::TickBlink(float dt) {
    if(!blinking)return;
    const float base[3]={1,246.0f/255,0};
    // Native UpdateBlinkColor switches phase on the following Update, and
    // restarts a new blink from mainColor even during an existing animation.
    if(blinkRemaining<=.000001f) {
        if(++blinkPhase>=2){blinking=false;for(int i=0;i<3;++i)color[i]=base[i];return;}
        blinkRemaining=OriginalWind::BlinkDurations[blinkPhase];
        for(int i=0;i<3;++i){blinkTarget[i]=base[i];blinkDelta[i]=base[i]-color[i];}
    }
    blinkRemaining=std::max(0.0f,blinkRemaining-dt);
    const float t=blinkRemaining/OriginalWind::BlinkDurations[blinkPhase];
    const float eased=t<.5f?2*t*t:1-2*(1-t)*(1-t);
    for(int i=0;i<3;++i)color[i]=blinkTarget[i]-blinkDelta[i]*eased;
}
void PlayerAnimation::Reveal(){fadeRemaining=0;opacity=1;}
void PlayerAnimation::SetRunning(bool value){running=value;rate=value?20.0f:10.0f;}
void PlayerAnimation::Launch(int dx,int dy) {
    // SetMoveDirection: keep the facing sign for vertical jumps.
    if(dx){scaleX=float(dx);rotation=-90.0f*dx;}
    else rotation=-90.0f-90.0f*dy;
    Reveal();Change(PlayerPose::Jump);
}
void PlayerAnimation::Land(){rotation+=180;Change(running?PlayerPose::Run:PlayerPose::Idle);}
void GameSession::AddPlayerEffect(PlayerEffectKind kind,float px,float py,bool attached) {
    const bool oriented=kind==PlayerEffectKind::Jump||kind==PlayerEffectKind::Landing;
    playerEffects.push_back(PlayerEffect(kind,px,py,oriented?playerAnimation.rotation:0,
        oriented?playerAnimation.scaleX:1,attached));
    playerEffects.back().frozen=PowerupActive(2);
    if(kind==PlayerEffectKind::Landing||kind==PlayerEffectKind::IceDestroy)
        worldParticles.Start(kind==PlayerEffectKind::IceDestroy?0:1,px,py,oriented?playerAnimation.rotation:0,oriented?playerAnimation.scaleX:1,PowerupActive(2));
}
void GameSession::TickPlayerEffects(float dt) {
    worldParticles.Tick(dt);
    for(auto& trail:playerTrails) {
        if(trail.attached) {
            trail.x=x;trail.y=y;trail.rotation=playerAnimation.rotation;trail.scaleX=playerAnimation.scaleX;
            if(moving)trail.length=std::min(trail.maximum,trail.length+speed*.12f*dt);
        } else trail.length-=5*dt;
    }
    playerTrails.erase(std::remove_if(playerTrails.begin(),playerTrails.end(),[](const PlayerTrail& trail) {
        return !trail.attached&&trail.length<=.000001f;
    }),playerTrails.end());
    for(auto& effect:playerEffects)effect.age+=dt;
    playerEffects.erase(std::remove_if(playerEffects.begin(),playerEffects.end(),[](const PlayerEffect& effect) {
        const auto& clip=OriginalPlayerEffects::Clips[int(effect.kind)];
        return effect.age+.000001f>=(clip.duration>0?clip.duration:clip.count/clip.rate);
    }),playerEffects.end());
    if(state==State::Playing&&!reviving)TickPowerupGlows(dt);
}
void GameSession::StartPlayerTrail() {
    DetachPlayerTrail();PlayerTrail trail;trail.x=x;trail.y=y;
    trail.rotation=playerAnimation.rotation;trail.scaleX=playerAnimation.scaleX;playerTrails.push_back(trail);
}
void GameSession::DetachPlayerTrail() {
    for(auto& trail:playerTrails)if(trail.attached) {
        trail.attached=false;trail.x=x;trail.y=y;trail.rotation=playerAnimation.rotation;trail.scaleX=playerAnimation.scaleX;
    }
}
void GameSession::CorrectPlayerTrail(float targetX,float targetY) {
    // StopByObjectTransform / StopByRotorBrick subtract the largest component
    // of the position correction, expressed in Unity world units.
    const float correction=std::max(std::abs(targetX-x),std::abs(targetY-y))*.12f;
    for(auto& trail:playerTrails)if(trail.attached)
        trail.length=std::max(0.0f,std::min(trail.maximum,trail.length-correction));
}
}
