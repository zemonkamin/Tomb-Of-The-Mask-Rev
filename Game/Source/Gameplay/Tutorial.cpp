#include "Gameplay/GameSession.h"
#include <cmath>
#include <sstream>
#include <limits>
#include "UI/UiLayout.h"
#include "UI/RouletteMotion.h"
#include <cstring>
namespace Tomb {
bool GameSession::StartIntroduction(const std::wstring& root) {
    if(!tutorialsEnabled)return false;
    if(!StartStage(root,1))return false;
    introductionStage=0;tutorialMode=true;tutorialPart=4;tutorialTime=0;tutorialSwipes=0;return true;
}
int GameSession::IntroductionAction() const {
    if(!IntroductionActive())return 0;
    if(state==State::Dead)return int(UiAction::Replay);
    if(state==State::Paused)return int(UiAction::Resume);
    switch(introductionStage) {
    case 1:return state==State::Complete?int(UiAction::OpenRewardChest):0;
    case 2:return RouletteInputReady()?int(UiAction::ClaimChestReward):int(UiAction::Block);
    case 3:case 9:return state==State::Complete?int(UiAction::Exit):0;
    case 4:return int(UiAction::OpenShop);
    case 5:return 4000;
    case 6:return int(UiAction::OpenMap);
    case 7:return stageInfoPopup?int(UiAction::PlaySelected):1002;
    case 8:return tutorialTime>=.6f?int(UiAction::Shield):int(UiAction::Block);
    case 10:return int(UiAction::OpenMissions);
    case 11:return 6000;
    case 12:return int(UiAction::CloseMissions);
    default:return 0;
    }
}
bool GameSession::IntroductionAllows(int action) const {
    if(!IntroductionActive())return true;
    if(introductionStage==8&&action==0)return true;
    const int expected=IntroductionAction();
    if(expected==0)return action==int(UiAction::Pause)||action==int(UiAction::Resume)||action==0;
    return expected>0&&action==expected;
}
void GameSession::ExitStageResults() {
    if(introductionStage==3){introductionStage=4;OpenStageMap();}
    else if(introductionStage==9&&state==State::Complete){introductionStage=10;OpenStageMap();}
    else if(arcadeMode)OpenArcade();else OpenStageMap();
}
void GameSession::CloseShop(){
    if(coinsShopPopup){if(coinsShopUi.Ready())coinsShopUi.Close();return;}
    ++shopPresentationGeneration;shopElasticOffset=false;
    shopEmbedded=false;
    shopPopup=false;energyStoreOverlay=false;if(introductionStage==6){introductionStage=7;selectedStage=2;mapFocusRequested=true;}
}
void GameSession::CloseMissions(){if(missionsPopup&&missionUi.Ready())missionUi.Close();}
std::wstring GameSession::SerializeIntroduction() const {
    std::uint32_t holdBits=0;std::memcpy(&holdBits,&rouletteHold,sizeof(holdBits));
    return L"3 "+std::to_wstring(introductionStage)+L" "+std::to_wstring(rouletteMode)+L" "+
        std::to_wstring(rouletteRewardType)+L" "+std::to_wstring(rouletteRewardValue)+L" "+
        std::to_wstring(rouletteRewardApplied?1:0)+L" "+std::to_wstring(rouletteSector)+L" "+std::to_wstring(holdBits)+L" "+std::to_wstring(roulettePlays)+L" "+
        std::to_wstring(rouletteDoubled?1:0)+L" "+std::to_wstring(rouletteOrigin)+L" "+std::to_wstring(rouletteOriginStage)+L" "+std::to_wstring(rouletteOriginTab);
}
bool GameSession::RestoreIntroduction(const std::wstring& value) {
    std::wistringstream in(value);int version=0,step=0,mode=0,type=0,amount=0,applied=0,sector=0,hold=0,plays=0;
    if(!(in>>version>>step>>mode>>type>>amount>>applied>>sector>>hold>>plays)||(version<1||version>3)||plays<0||step<0||step>13||mode<0||mode>2||type<0||type>3||
        amount<0||applied<0||applied>1||sector< -1||sector>7||(mode==2&&sector<0))return false;
    if((mode==2&&!applied)||(mode==1&&applied)||(step==2&&mode==0))return false;
    if(type==1&&amount>=16)return false;
    float restoredHold=0;
    if(version==3){const std::uint32_t bits=std::uint32_t(hold);std::memcpy(&restoredHold,&bits,sizeof(bits));if(!std::isfinite(restoredHold)||restoredHold<1.48f||restoredHold>1.96f)return false;}
    else {if(hold<1480000||hold>1960000)return false;restoredHold=hold*.000001f;if(mode==1&&sector>=0)restoredHold=RouletteMotion::MigrateHold(sector,restoredHold);}
    int doubled=0,origin=0,originStage=1,originTab=0;
    if(version>=2&&(!(in>>doubled>>origin>>originStage>>originTab)||doubled<0||doubled>1||origin<0||origin>2||originStage<1||originStage>200||originTab<0||originTab>2))return false;
    if(doubled&&(step<13||mode==1||!applied||type==1||amount<2))return false;
    in>>std::ws;if(!in.eof())return false;
    introductionStage=step;rouletteMode=mode;rouletteRewardType=type;rouletteRewardValue=amount;
    rouletteRewardApplied=applied!=0;rouletteSector=sector;rouletteHold=restoredHold;roulettePlays=plays;
    rouletteDoubled=doubled!=0;rouletteOrigin=origin;rouletteOriginStage=originStage;rouletteOriginTab=originTab;roulettePrizeElapsed=0;rewardEffects.Reset();rouletteUi.Reset();return true;
}
bool GameSession::ResumeIntroduction(const std::wstring& root) {
    if(!tutorialsEnabled){introductionStage=13;tutorialMode=false;tutorialPart=0;tutorialTime=0;}
    const int step=introductionStage,mode=rouletteMode,type=rouletteRewardType,value=rouletteRewardValue,sector=rouletteSector;
    const bool applied=rouletteRewardApplied;
    if(step==13&&mode==0)return true;
    if(step==0)return StartIntroduction(root);
    // Steps 1 and 9 also cover the playable remainder of their stage. A death
    // or restart must not manufacture a results screen before that stage was
    // actually completed, otherwise the next tutorial stage can remain locked.
    if(!mode&&((step==1&&progress.LastUnlocked()<2)||(step==9&&progress.LastUnlocked()<3))) {
        if(!StartStage(root,step==1?1:2))return false;
        introductionStage=step;tutorialMode=false;tutorialPart=0;tutorialTime=0;return true;
    }
    if(step==13&&mode&&rouletteOrigin) {
        OpenStageMap();
        if(rouletteOrigin==1){OpenShop();shopTab=rouletteOriginTab;shopFocusRequested=false;}
    } else if(step<=3||step==9||mode) {
        if(!Load(root,step==9?2:step==13?rouletteOriginStage:1,true))return false;
        state=presentedState=State::Complete;screenElapsed=5;resultShowDots=true;resultPrizeEarned=true;
        dotsCollected=dotsTotal;stars=progress.Stars(stage);playerAnimation.visible=false;
    } else if(step==8) {
        if(!StartStage(root,2))return false;
        tutorialMode=true;tutorialPart=1;tutorialTime=0;
    } else {OpenStageMap();if(step==5||step==6){OpenShop();shopTab=1;}}
    introductionStage=step;rouletteMode=mode;rouletteRewardType=type;rouletteRewardValue=value;rouletteSector=sector;rouletteRewardApplied=applied;
    if((mode&&rouletteOrigin==0)||step==3)resultChestOpened=true;
    if(mode==1){rouletteRotation=0;rouletteSpeed=13;rouletteDelay=rouletteHold;rouletteElapsed=rouletteAccumulator=rouletteArrow=0;rouletteArrowTag=false;rouletteUi.Spin();}
    if(mode==2)rewardEffects.Start(false,0x9e3779b9U^unsigned(roulettePlays));
    if(step==7){selectedStage=2;mapFocusRequested=true;}
    if(step==11||step==12)missionsPopup=true;
    return true;
}
int GameSession::TutorialDirection() const {
    if(!tutorialsEnabled)return 0;
    // Native ReadTouches uses 0x03010204 indexed by tutorPart-1.
    return tutorialMode&&tutorialPart>0&&tutorialPart<=4?(0x03010204U>>((tutorialPart-1)*8))&255:0;
}
bool GameSession::AcceptTutorialSwipe(int dx,int dy) {
    if(!tutorialsEnabled)return true;
    if(!tutorialMode||tutorialPart==0)return true;
    if(introductionStage==8)return false;
    const int direction=dx>0?3:dx<0?2:dy<0?1:4;
    if(tutorialTime<.6f||direction!=TutorialDirection())return false;
    --tutorialPart;tutorialTime=0;
    if(tutorialPart==0&&introductionStage==0){introductionStage=1;tutorialMode=false;}
    return true;
}
void GameSession::TickTutorial(float dt) {
    if(!tutorialsEnabled)return;
    if((!tutorialMode&&!IntroductionActive())||state!=State::Playing)return;
    const float previous=tutorialTime;tutorialTime+=dt;
    if(tutorialPart>0&&introductionStage!=8&&tutorialTime>=.6f&&(previous<.6f||
       int((tutorialTime-.6f)/1.625f)>int((previous-.6f)/1.625f)))sounds.push_back(L"tutorialSwipe");
}
}
