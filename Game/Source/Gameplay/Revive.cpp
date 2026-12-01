#include "Gameplay/GameSession.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
bool GameSession::CanRevive() const {
    return reviveEnabled&&state==State::Dead&&checkpoint.valid&&RevivesLeft()>0&&!reviving;
}
bool GameSession::AwaitingRevive() const {return CanRevive()&&!reviveOffered;}
void GameSession::CaptureCheckpoint() {
    checkpoint.x=x;checkpoint.y=y;checkpoint.rotation=playerAnimation.rotation;checkpoint.scaleX=playerAnimation.scaleX;
    checkpoint.platform=attachedPlatform;checkpoint.rotor=attachedRotor;checkpoint.timer=supportTimerCell;checkpoint.valid=true;
}
void GameSession::DeclineRevive() {
    revivePopup=false;reviveOffered=true;screenElapsed=0;resultUi.Settle();
}
bool GameSession::Revive() {
    if(!revivePopup||!CanRevive()||coins<ReviveCost())return false;
    coins-=ReviveCost();++revivesUsed;revivePopup=false;reviving=true;reviveOffered=true;reviveRevealTime=-1;
    x=targetX=checkpoint.x;y=targetY=checkpoint.y;
    attachedPlatform=checkpoint.platform;attachedRotor=checkpoint.rotor;supportTimerCell=checkpoint.timer;
    moving=false;directionX=directionY=queuedX=queuedY=0;swipeTimeout=skipMovementTime=accumulator=0;enteredCell=-1;
    playerAnimation.rotation=checkpoint.rotation;playerAnimation.scaleX=checkpoint.scaleX;
    playerAnimation.Change(bonusKind==1?PlayerPose::Run:PlayerPose::Idle);playerAnimation.Reveal();playerAnimation.visible=false;
    playerEffects.clear();playerTrails.clear();worldParticles.Reset();
    for(auto& actor:actors)if((actor.x-x)*(actor.x-x)+(actor.y-y)*(actor.y-y)<4&&
        (actor.kind==ActorKind::Bat||actor.kind==ActorKind::Bullet))actor.alive=false;
    for(auto& ball:lightBalls)if((ball.x-x)*(ball.x-x)+(ball.y-y)*(ball.y-y)<4) {
        ball.x=ball.initialX;ball.y=ball.initialY;ball.speed=0;ball.cooldown=.3f;ball.checkpoint=0;
    }
    monkeys.clear();rocks.clear();for(auto& snake:snakes)snake.alive=false;
    if(arcadeMode){arcadeSchedule.ResetSnakeTimer();arcadeSnakesRemaining=0;}
    lavaActive=false;lavaInverted=false;
    if(!arcadeMode)attemptReserved=true;
    else arcadeResultSaved=false;
    return true;
}
void GameSession::TickRevive(float dt) {
    if(reviving) {
        TickPlayerEffects(dt);
        if(reviveRevealTime<0) {
            const float target=y+10.5f;
            lavaY=std::min(target,lavaY+3.0f/.12f*dt);
            if(lavaY<target-.000001f)return;
            AddPlayerEffect(PlayerEffectKind::Save,x,y);reviveRevealTime=.2f;sounds.push_back(L"reviveAudio");
        } else {
            reviveRevealTime-=dt;
            if(reviveRevealTime<=.000001f) {
                reviving=false;state=State::Playing;screenElapsed=0;presentedState=state;
                playerAnimation.visible=true;gameplayActive=true;reviveOffered=false;
                if(bonusKind==1)bonusRunSpeed=2;
                if(supportTimerCell>=0&&supportTimerCell<int(timerWalls.size()))timerWalls[supportTimerCell]=2;
            }
        }
        return;
    }
    if(state!=State::Dead)return;
    if(AwaitingRevive()&&screenElapsed>=2) {revivePopup=true;reviveOffered=true;reviveRemaining=5;}
    else if(revivePopup) {
        reviveRemaining=std::max(0.0f,reviveRemaining-dt);
        if(reviveRemaining<=0)DeclineRevive();
    }
}
}
