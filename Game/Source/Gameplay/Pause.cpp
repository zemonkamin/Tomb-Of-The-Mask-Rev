#include "Gameplay/GameSession.h"
namespace Tomb {
void GameSession::Pause() {
    if(state!=State::Playing||reviving||rouletteMode||settingsPopup||languagesPopup||shopPopup||missionsPopup||energyPopup||levelNoticeActive)return;
    ChangeScreen(State::Paused);pauseUi.Open();pauseAction=0;pauseRoot.clear();confirmExitPopup=false;
}
void GameSession::RequestPauseAction(int action,const std::wstring& root) {
    if(state!=State::Paused||confirmExitPopup||!pauseUi.Ready()||action<0||action>2)return;
    pauseAction=action;pauseRoot=root;pauseUi.Close();
}
void GameSession::ConfirmExit(bool leave) {
    if(!confirmExitPopup||!confirmExitUi.Ready())return;
    confirmExitAccepted=leave;confirmExitUi.Close();
}
void GameSession::TickPause(float dt) {
    auto& ui=confirmExitPopup?confirmExitUi:pauseUi;
    const float before=ui.time;ui.Tick(dt);
    if(!ui.closing&&before<.3f&&ui.time>=.3f)sounds.push_back(L"uiPopup");
    if(ui.closing&&before<.1f&&ui.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
    if(confirmExitPopup&&ui.closing&&before<.32f&&ui.time>=.32f)++effectResetGeneration;
    if(!ui.Closed())return;
    if(confirmExitPopup) {
        confirmExitPopup=false;
        if(!confirmExitAccepted){ChangeScreen(State::Playing);return;}
        // ConfirmExitController branches on DataManager._energyUsed (0x7c).
        // Leaving a started story attempt shows its defeat/energy-loss screen.
        if(gameplayActive&&!energy.unlimited) {
            state=State::Dead;revivePopup=false;reviveOffered=true;reviving=false;
            screenElapsed=0;presentedState=state;FinishAttempt();
        } else OpenStageMap();
        return;
    }
    const auto root=pauseRoot;pauseRoot.clear();
    if(pauseAction==0)ChangeScreen(State::Playing);
    else if(pauseAction==2){if(arcadeMode)StartArcade(root);else StartStage(root,stage);}
    else if(arcadeMode)OpenArcade();
    else {confirmExitPopup=true;confirmExitAccepted=false;confirmExitUi.Open();}
}
}
