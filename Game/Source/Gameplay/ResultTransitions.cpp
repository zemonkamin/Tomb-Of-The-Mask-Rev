#include "Gameplay/GameSession.h"
namespace Tomb {
bool GameSession::ResultScreenVisible()const {
    return state==State::Complete||(state==State::Dead&&!reviving&&!revivePopup&&!AwaitingRevive());
}
LanguagePresentation GameSession::ResultPresentation()const {
    auto ui=resultUi;if(!ui.closing)ui.time=screenElapsed;return ui;
}
bool GameSession::ResultInputReady()const{return ResultScreenVisible()&&!resultUi.closing&&screenElapsed+.000001f>=.45f;}
void GameSession::RequestResultAction(int action,const std::wstring& root) {
    if(!ResultInputReady()||action<0||action>3)return;
    if(action==3&&!CanOpenResultChest())return;
    resultAction=action;resultRoot=root;resultIndex=stage;resultUi.Close();
}
void GameSession::TickResultClose(float dt) {
    const float before=resultUi.time;resultUi.Tick(dt);
    if(before<.1f&&resultUi.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
    if(before<.32f&&resultUi.time>=.32f)++effectResetGeneration;
    if(!resultUi.Closed())return;
    const int action=resultAction,index=resultIndex;const auto root=resultRoot;
    resultUi.Settle();resultRoot.clear();
    if(action==3){OpenRewardChest();return;}
    if(action==1){ExitStageResults();return;}
    if(action==2){if(IntroductionActive())ResumeIntroduction(root);else if(arcadeMode)StartArcade(root);else StartStage(root,index);return;}
    if(index>=200)OpenStageMap();else StartStage(root,index+1);
}
}
