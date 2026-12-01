#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalPowerups.h"
#include "Gameplay/OriginalShield.h"
#include <algorithm>
#include <cmath>

namespace Tomb {
int GameSession::PowerupLevel(int kind) const {
    return kind>=1&&kind<=4?std::max(1,std::min(10,powerupLevels[kind-1])):1;
}
int GameSession::PowerupEffect(int kind) const {
    return kind>=1&&kind<=4?OriginalPowerups::Effects[kind-1][PowerupLevel(kind)-1]:0;
}
int GameSession::PowerupCost(int kind) const {
    return kind>=1&&kind<=4&&PowerupLevel(kind)<10?(freePurchases?0:OriginalPowerups::Costs[kind-1][PowerupLevel(kind)-1]):-1;
}
bool GameSession::UpgradePowerup(int kind) {
    const int cost=PowerupCost(kind);
    if(!shopPopup||cost<0||coins<cost)return false;
    coins-=cost;powerupLevels[kind-1]=PowerupLevel(kind)+1;sounds.push_back(L"uiUpgrade");return true;
}
bool GameSession::PowerupActive(int kind) const {
    return kind==0?shieldRemaining>0:kind>=2&&kind<=4&&powerupTime[kind]>0;
}
float GameSession::PowerupFraction(int kind) const {
    if(!PowerupActive(kind))return 0;
    return std::max(0.0f,std::min(1.0f,kind==0?shieldRemaining/OriginalShield::Duration:
        powerupTime[kind]/std::max(.000001f,powerupDuration[kind])));
}
int GameSession::PowerupBar(int slot) const {
    const int kind=slot==0?powerupSlot0:powerupSlot1;
    // Directly loaded shield fixtures and old research callers predate slot state.
    if(slot==0&&kind<0&&powerupSlot1!=0&&shieldRemaining>0)return 0;
    return PowerupActive(kind)?kind:-1;
}
void GameSession::AddPowerupBar(int kind) {
    if(powerupSlot0==kind||powerupSlot1==kind)return;
    if(!PowerupActive(powerupSlot0))powerupSlot0=kind;
    else if(!PowerupActive(powerupSlot1))powerupSlot1=kind;
    // Native HUD has exactly two slots. A third effect still runs without a bar.
}
bool GameSession::ActivatePowerup(int kind,float pickupRow) {
    if(state!=State::Playing||energyPopup||settingsPopup||languagesPopup||shopPopup||kind<1||kind>4)return false;
    if(kind==1) {
        dotsToCoinsCount=PowerupEffect(kind);
        // AddDots scans bottom-up. World Y > pickupY - half a tile corresponds
        // to top-down rows < pickupRow + .5. Coins and total-point count survive.
        for(int row=height-1;row>=0&&dotsToCoinsCount>0;--row)if(row<pickupRow+.5f)
            for(int col=0;col<width&&dotsToCoinsCount>0;++col) {
                const int at=row*width+col;
                auto& tile=CellRotor(at)>=0?rotorBackground[at]:cells[at];
                if(tile==31){tile=19;--dotsToCoinsCount;}
            }
    } else {
        powerupDuration[kind]=float(PowerupEffect(kind));powerupTime[kind]=powerupDuration[kind];
        AddPowerupBar(kind);
        if(kind==2) {
            worldColors.SetFrozen(true,true);
            if(arcadeMode){arcadeSchedule.snakeGenerating=false;arcadeSnakesRemaining=0;}
            // RemoveMonkeys calls CancelAttack: visible monkeys retreat; those
            // still waiting outside the screen are returned to the pool.
            for(auto& monkey:monkeys)if(monkey.phase!=0){monkey.phase=2;}else monkey.alive=false;
            for(auto& rock:rocks)rock.alive=false;
            for(auto& actor:actors) {
                if(actor.alive&&actor.kind==ActorKind::Bullet){AddPlayerEffect(PlayerEffectKind::IceDestroy,actor.x,actor.y);actor.alive=false;}
                if(actor.kind==ActorKind::Fish){actor.attacking=false;actor.delay=0;actor.frame=0;}
            }
        }
        if(kind==4)scoreMultiplier=PlayerLevel()+OriginalPowerups::ScoreAdd;
    }
    const auto clip=L"powerup"+std::to_wstring(kind);sounds.push_back(SoundCue(clip.c_str()));return true;
}
void GameSession::TickPowerups() {
    TickShield();
    if(arcadeMode&&arcadeZoneChanging)return;
    for(int kind=2;kind<=4;++kind)if(powerupTime[kind]>0) {
        powerupTime[kind]=std::max(0.0f,powerupTime[kind]-FixedStep());
        if(powerupTime[kind]<=.000001f) {
            powerupTime[kind]=0;
            if(kind==2)worldColors.SetFrozen(false);
            if(kind==4)scoreMultiplier=PlayerLevel();
            sounds.push_back(L"shieldOff");
        }
    }
}
void GameSession::CollectPoint(unsigned char tile) {
    score+=scoreMultiplier;++dotsCollected;
    if(tile==19&&!tutorialMode)coins+=coinMultiplier;
    sounds.push_back(SoundCue(tile==19?L"coinAudio":L"dotAudio",1,gameplayAudio.Next(tile==19?0:1)));
}
void GameSession::TickWorldColors(float dt) {
    worldColors.SetFrozen(PowerupActive(2));
    worldColors.Tick(dt);
    if(worldPaletteDelay>0) {
        worldPaletteDelay-=dt;
        if(worldPaletteDelay<=0)worldColors.SelectNext(1+Random(7));
    }
}
void GameSession::RemovePowerupGlow(float px,float py) {
    powerupGlows.erase(std::remove_if(powerupGlows.begin(),powerupGlows.end(),[&](const PowerupGlow& glow){return glow.x==px&&glow.y==py;}),powerupGlows.end());
    playerEffects.erase(std::remove_if(playerEffects.begin(),playerEffects.end(),[&](const PlayerEffect& effect){
        return effect.kind==PlayerEffectKind::PowerupGlow&&effect.x==px&&effect.y==py;
    }),playerEffects.end());
}
void GameSession::TickPowerupGlows(float dt) {
    auto pickup=[&](int col,int row)->unsigned char {
        if(col<0||row<0||col>=width||row>=height)return 0;
        const int at=row*width+col;
        return CellRotor(at)>=0?rotorBackground[at]:cells[at];
    };
    auto present=[&](float px,float py,unsigned char tile){return pickup(int(px),int(py))==tile;};
    powerupGlows.erase(std::remove_if(powerupGlows.begin(),powerupGlows.end(),[&](const PowerupGlow& glow){return !present(glow.x,glow.y,glow.tile);}),powerupGlows.end());
    playerEffects.erase(std::remove_if(playerEffects.begin(),playerEffects.end(),[&](const PlayerEffect& effect){
        return effect.kind==PlayerEffectKind::PowerupGlow&&!present(effect.x,effect.y,effect.sourceTile);
    }),playerEffects.end());
    for(int row=0;row<height;++row)for(int col=0;col<width;++col) {
        const auto tile=pickup(col,row);if(tile<145||tile>148)continue;
        auto existing=std::find_if(powerupGlows.begin(),powerupGlows.end(),[&](const PowerupGlow& glow){return glow.x==col&&glow.y==row;});
        if(existing==powerupGlows.end()){PowerupGlow glow;glow.x=float(col);glow.y=float(row);glow.tile=tile;powerupGlows.push_back(glow);}
    }
    for(auto& glow:powerupGlows) {
        glow.remaining-=dt;
        if(glow.remaining<=0) {
            glow.remaining+=.85f;AddPlayerEffect(PlayerEffectKind::PowerupGlow,glow.x,glow.y);
            playerEffects.back().sourceTile=glow.tile;
        }
    }
}
void GameSession::TickMagnet() {
    // StarController and PowerupController override OnFixedUpdate with an empty
    // body. Only DotController / CoinController inherit the attraction behavior.
    if(PowerupActive(3))for(int row=height-1;row>=0;--row)for(int col=0;col<width;++col) {
        const int at=row*width+col;
        auto& tile=CellRotor(at)>=0?rotorBackground[at]:cells[at];if(tile!=19&&tile!=31)continue;
        const float dx=col-x,dy=row-y;
        if(dx*dx+dy*dy<=6.25f) {
            MagnetPickup point={float(col),float(row),tile};magnetPickups.push_back(point);tile=0;
        }
    }
    for(auto& point:magnetPickups) {
        point.x+=(x-point.x)*.3f;point.y+=(y-point.y)*.3f;
        const float dx=point.x-x,dy=point.y-y;
        if(dx*dx+dy*dy<.25f){AddPlayerEffect(point.tile==19?PlayerEffectKind::CoinPick:PlayerEffectKind::DotPick,point.x,point.y);CollectPoint(point.tile);point.tile=0;}
    }
    magnetPickups.erase(std::remove_if(magnetPickups.begin(),magnetPickups.end(),[](const MagnetPickup& p){return p.tile==0;}),magnetPickups.end());
}
}
