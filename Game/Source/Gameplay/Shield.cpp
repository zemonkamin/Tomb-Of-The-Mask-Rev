#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalShield.h"
#include "Gameplay/OriginalPowerups.h"
#include "Rendering/OriginalVisuals.h"
#include <algorithm>
#include <cmath>

namespace Tomb {
bool GameSession::ActivateShield() {
    if(introductionStage==8&&tutorialTime<.6f)return false;
    if(state!=State::Playing||energyPopup||settingsPopup||languagesPopup||shopPopup||missionsPopup||shieldRemaining>0)return false;
    if(shields<1||shieldCooldown>0) {
        if(shieldCooldown<=0)shieldCooldown=OriginalShield::Cooldown;
        const auto color=PowerupActive(2)?WorldColor(OriginalWorldColors::Freeze):worldColors.Active();
        playerAnimation.Blink(color[0],color[1],color[2]);
        return false;
    }
    --shields;shieldRemaining=OriginalShield::Duration;shieldAge=0;
    if(introductionStage==8){introductionStage=9;tutorialPart=0;tutorialTime=0;tutorialMode=false;}
    AddPowerupBar(0);
    sounds.push_back(L"shieldOn");return true;
}
void GameSession::TapGameplay() {
    if(state!=State::Playing||energyPopup)return;
    // GameController..ctor: double-tap timeout 0.19s; ProcessDblTap uses
    // the same activation path as the HUD shield button.
    if(doubleTapRemaining>0){doubleTapRemaining=0;ActivateShield();}
    else doubleTapRemaining=.19f;
}
void GameSession::EndShield() {
    shieldRemaining=0;shieldCooldown=OriginalShield::Cooldown;sounds.push_back(L"shieldOff");
}
bool GameSession::ConsumeShield() {
    if(state!=State::Playing||shieldRemaining<=0)return false;
    EndShield();return true;
}
void GameSession::TickShield() {
    doubleTapRemaining=std::max(0.0f,doubleTapRemaining-FixedStep());
    shieldCooldown=std::max(0.0f,shieldCooldown-FixedStep());
    if(shieldRemaining>0) {
        shieldAge+=FixedStep();
        if(arcadeMode&&arcadeZoneChanging)return;
        shieldRemaining-=FixedStep();
        if(shieldRemaining<=.000001f)EndShield();
    }
}
void GameSession::Die() {
    if(state!=State::Playing)return;
    AddPlayerEffect(PlayerEffectKind::Death,x,y);playerAnimation.visible=false;
    lavaActive=false;reviveOffered=false;
    shieldRemaining=0;powerupTime.assign(5,0);powerupSlot0=powerupSlot1=-1;
    ChangeScreen(State::Dead);Stop();sounds.push_back(L"deathAudio");
}
void GameSession::DamageByObstacle(float hx,float hy,bool lava) {
    if(!ConsumeShield()){Die();return;}
    lavaInverted=true;
    if(!moving)return;
    DetachPlayerTrail();
    // DamageByObject leaves a stationary player still. A moving player reverses
    // and is placed one tile away from the obstacle along the new direction.
    directionX=-directionX;directionY=-directionY;
    playerAnimation.Launch(directionX,directionY);
    if(lava)y=hy-.5f;
    else if(directionX)x=hx+directionX;else y=hy+directionY;
    targetX=directionX>0?std::ceil(x):directionX<0?std::floor(x):x;
    targetY=directionY>0?std::ceil(y):directionY<0?std::floor(y):y;
    enteredCell=-1;attachedPlatform=attachedRotor=-1;
    StartPlayerTrail();
    movementInterrupted=true;skipMovementTime=FixedStep();
}
void GameSession::HitActor(Actor& actor) {
    if(actor.playerContact)return;
    actor.playerContact=true;
    if(PowerupActive(2)) {
        if(actor.kind==ActorKind::Bat||actor.kind==ActorKind::Bullet){AddPlayerEffect(PlayerEffectKind::IceDestroy,actor.x,actor.y);actor.alive=false;}
        return;
    }
    if(actor.kind==ActorKind::Bullet) {
        if(ConsumeShield()){AddPlayerEffect(PlayerEffectKind::IceDestroy,actor.x,actor.y);actor.alive=false;}else Die();
    } else DamageByObstacle(actor.x,actor.y);
}
void GameSession::HitLightBall(LightBall& ball) {
    if(ball.playerContact)return;
    ball.playerContact=true;
    if(!ConsumeShield()){Die();return;}
    // ResetPosition does not clear the recorded checkpoint route or the active
    // flag. It returns to the initial position and waits 0.3s before pursuit.
    if(ball.active){ball.x=ball.initialX;ball.y=ball.initialY;ball.speed=0;ball.cooldown=.3f;ball.checkpoint=0;}
}
}
