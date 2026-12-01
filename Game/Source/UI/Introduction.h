#pragma once
#include "UI/ShopLayout.h"
#include "UI/MissionLayout.h"
namespace Tomb {
template<size_t N> inline bool IntroductionButton(const UiElement (&items)[N],int action,float w,float h,UiRect& rect) {
    for(const auto& e:items)if(e.action==action&&e.id==e.buttonOwner&&e.constants[2]>0&&e.constants[3]>0&&e.coefficients[2]==0&&e.coefficients[3]==0){rect=ElementRect(e,w,h);return true;}
    return false;
}
inline bool IntroductionTarget(const GameSession& game,float w,float h,UiRect& rect) {
    if(game.missionsPopup&&!game.missionUi.Ready())return false;
    if(game.stageInfoPopup&&!game.stageInfoUi.Ready())return false;
    if(game.ResultScreenVisible()&&!game.ResultInputReady())return false;
    const int action=game.IntroductionAction();if(action<=0)return false;
    if(action==4000){rect=PowerupButtonRect(0,game,w,h);return true;}
    if(action==6000)for(const auto& e:OriginalHud::MissionNode)if(e.id==3995){rect=ElementRect(MissionElement(e,game,0),w,h);return true;}
    if(action==1002){rect=StageButtonRect(2,game,w,h);return true;}
    if(action==int(UiAction::OpenRewardChest))for(const auto& e:OriginalHud::Results)if(e.id==4676){rect=ElementRect(e,w,h);return true;}
    if(action==int(UiAction::Exit))return IntroductionButton(OriginalHud::Results,action,w,h,rect);
    if(action==int(UiAction::ClaimChestReward))return IntroductionButton(OriginalHud::Roulette,action,w,h,rect);
    if(action==int(UiAction::CloseMissions))return IntroductionButton(OriginalHud::Missions,action,w,h,rect);
    if(action==int(UiAction::PlaySelected))return game.progress.PrizeClaimed(game.selectedStage)?
        IntroductionButton(OriginalHud::StageInfoClaimed,action,w,h,rect):IntroductionButton(OriginalHud::StageInfo,action,w,h,rect);
    if(action==int(UiAction::Shield))return IntroductionButton(OriginalHud::Hud,action,w,h,rect);
    return IntroductionButton(OriginalHud::StageMap,action,w,h,rect);
}
}
