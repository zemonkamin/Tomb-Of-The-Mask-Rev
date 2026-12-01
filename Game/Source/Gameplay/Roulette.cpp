#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalRoulette.h"
#include "Gameplay/OriginalMasks.h"
#include "UI/RouletteMotion.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace Tomb {
bool GameSession::OpenRewardChest() {
    if(rouletteMode)return false;
    const bool result=state==State::Complete&&!shopPopup;
    const bool introduction=introductionStage==1&&result;
    if(result?!CanOpenResultChest():(!freePurchases||freeSpins<1))return false;
    rouletteOrigin=shopPopup?1:state==State::StageMap?2:0;
    rouletteOriginStage=std::max(1,std::min(200,stage));rouletteOriginTab=shopTab;
    rouletteDoubled=false;roulettePrizeElapsed=0;rewardEffects.Reset();rouletteUi.Open();
    if(result)resultChestOpened=true;else --freeSpins;
    if(introduction)introductionStage=2;
    missions.Increment(7,1);
    rouletteMode=1;rouletteRotation=0;rouletteSpeed=13;rouletteElapsed=rouletteAccumulator=rouletteArrow=0;rouletteArrowTag=false;
    const int roll=int(Random(100));
    // The native integers 3/7 select hold durations, not final sectors.
    const int chance=introduction?100:OriginalRoulette::WinChances[std::min(2,roulettePlays)];
    const int timing=roll<chance?(Random(2)?7:3):-1;
    rouletteDelay=timing>=0?1.48f+timing*.06f:1.48f+Random(1000000)*.00000048f;
    if(roulettePlays<std::numeric_limits<int>::max())++roulettePlays;
    rouletteHold=rouletteDelay;
    rouletteSector=RouletteMotion::Predict(rouletteHold);
    // Reserve the box outcome before animation, so resuming does not reroll it.
    // DataManager.maskLockedAny chooses among unpurchased gift masks only.
    unsigned masks[16],count=0;
    for(unsigned mask=0;mask<16;++mask)if(OriginalMasks::Catalog[mask].type==2&&!MaskPurchased(mask))masks[count++]=mask;
    const unsigned mask=count?masks[Random(count)]:0;
    const unsigned maskWeight=count?OriginalRoulette::BoxWeights[1]:0;
    const unsigned energyWeight=OriginalRoulette::BoxWeights[2],shieldWeight=OriginalRoulette::BoxWeights[3];
    const unsigned box=Random(maskWeight+energyWeight+shieldWeight+OriginalRoulette::BoxWeights[0]);
    if(box<maskWeight){rouletteRewardType=1;rouletteRewardValue=int(mask);}
    else if(box<maskWeight+energyWeight){rouletteRewardType=2;rouletteRewardValue=1;}
    else if(box<maskWeight+energyWeight+shieldWeight){rouletteRewardType=3;rouletteRewardValue=1;}
    else {rouletteRewardType=0;rouletteRewardValue=OriginalRoulette::CoinBase*(OriginalRoulette::BoxCoinRange[0]+int(Random(OriginalRoulette::BoxCoinRange[1]-OriginalRoulette::BoxCoinRange[0]+1)));}
    rouletteRewardApplied=false;return true;
}
void GameSession::ResolveChestReward() {
    if(rouletteRewardApplied)return;
    auto add=[](int a,int b){return int(std::min<std::int64_t>(std::numeric_limits<int>::max(),std::max(0,a)+std::int64_t(b)));};
    if(rouletteRewardType==0)coins=add(coins,rouletteRewardValue);
    else if(rouletteRewardType==1){purchasedMasks|=1U<<rouletteRewardValue;activeMask=rouletteRewardValue;}
    else if(rouletteRewardType==2)energy.SetCount(add(energy.count,rouletteRewardValue));
    else if(rouletteRewardType==3)shields=add(shields,rouletteRewardValue);
    rouletteRewardApplied=true;
}
bool GameSession::ClaimChestReward() {
    if(!RouletteInputReady())return false;
    ResolveChestReward();rouletteUi.Close();
    sounds.push_back(L"uiBuy");return true;
}
bool GameSession::CanDoubleChestReward() const {
    return freePurchases&&!IntroductionActive()&&RouletteInputReady()&&!rouletteDoubled&&rouletteRewardType!=1&&rouletteRewardValue>0;
}
bool GameSession::DoubleChestReward() {
    if(!CanDoubleChestReward())return false;
    // DoublePrize credits one additional base prize, never the displayed total.
    const int amount=rouletteRewardValue;
    auto add=[](int a,int b){return int(std::min<std::int64_t>(std::numeric_limits<int>::max(),std::max(0,a)+std::int64_t(b)));};
    if(rouletteRewardType==0)coins=add(coins,amount);
    else if(rouletteRewardType==2)energy.SetCount(add(energy.count,amount));
    else if(rouletteRewardType==3)shields=add(shields,amount);
    rouletteRewardValue=add(amount,amount);rouletteDoubled=true;
    sounds.push_back(L"uiBuy");return true;
}
void GameSession::TickRoulette(float dt) {
    if(rouletteMode==2){
        rouletteUi.Tick(dt);
        rouletteArrow=std::max(0.0f,rouletteArrow-600*dt);
        if(rouletteUi.phase==RoulettePresentation::Winning&&rouletteUi.time+.000001f>=1.2f) {
            rouletteUi.time=std::max(0.0f,rouletteUi.time-1.2f);rouletteUi.phase=RoulettePresentation::Prize;
            roulettePrizeElapsed=0;
            rewardEffects.Start(rouletteUi.boxed,0x9e3779b9U^unsigned(roulettePlays),.45f);sounds.push_back(L"uiPopup");
        }
        if(rouletteUi.phase==RoulettePresentation::Closing&&rouletteUi.time+.000001f>=.3f) {
            rouletteMode=0;rewardEffects.Reset();rouletteUi.Reset();
            if(introductionStage==2)introductionStage=3;
            return;
        }
        if(rouletteUi.ContentVisible())roulettePrizeElapsed=std::fmod(roulettePrizeElapsed+dt,600.0f);
        if(rewardEffects.Tick(dt))sounds.push_back(L"rewardUnlock");
        return;
    }
    if(rouletteMode!=1)return;
    rouletteAccumulator+=dt;
    while(rouletteAccumulator+.0000001f>=FixedStep()&&rouletteMode==1) {
        rouletteAccumulator=std::max(0.0f,rouletteAccumulator-FixedStep());rouletteElapsed+=FixedStep();
        rouletteUi.Tick(FixedStep());
        if(rouletteUi.phase==RoulettePresentation::Opening) {
            if(rouletteUi.time+.000001f<.47f)continue;
            rouletteUi.Spin();sounds.push_back(L"rouletteStart");
        }
        bool pip=false;
        const bool stopped=RouletteMotion::Step(FixedStep(),rouletteRotation,rouletteSpeed,rouletteDelay,rouletteArrow,rouletteArrowTag,pip);
        if(pip)sounds.push_back(SoundCue(L"roulettePip",1,1+Random(1000000)*.00000004f));
        if(stopped) {
            rouletteSector=RouletteMotion::Sector(rouletteRotation);
            const int type=OriginalRoulette::Types[rouletteSector],value=OriginalRoulette::Values[rouletteSector];
            if(type!=1){rouletteRewardType=type;rouletteRewardValue=type==0?OriginalRoulette::CoinBase*value:value;}
            ResolveChestReward();rouletteMode=2;roulettePrizeElapsed=0;sounds.push_back(L"rouletteStop");sounds.push_back(L"resultWon");
            rouletteUi.Win(type==1,IntroductionActive());
        }
    }
}
}
