#include "Gameplay/GameSession.h"
namespace Tomb {
void GameSession::OpenEnergy(){if(energyPopup)return;energyPopup=true;energyStoreOverlay=false;energyUi.Open();energyRefillAge=-1;}
void GameSession::CloseEnergy(){if(energyPopup&&!energyStoreOverlay&&energyUi.Ready())energyUi.Close();}
bool GameSession::RefillEnergy() {
    if(!energyPopup||energyStoreOverlay||!energyUi.Ready()||energy.count>=energy.maximum)return false;
    if(coins<energy.refillCost){OpenStore();energyStoreOverlay=true;return false;}
    if(!energy.Refill(coins))return false;
    energyRefillAge=0;sounds.push_back(L"uiBuy");return true;
}
void GameSession::CloseStageInfo(){if(stageInfoPopup&&stageInfoUi.Ready()){stageInfoPlay=false;stageInfoUi.Close();}}
void GameSession::PlaySelectedStage(const std::wstring& root) {
    if(!stageInfoPopup||!stageInfoUi.Ready())return;
    stageInfoPlay=true;stageInfoRoot=root;stageInfoIndex=selectedStage;stageInfoUi.Close();
}
void GameSession::TickMapPopup(float dt) {
    const bool energyWindow=energyPopup;
    auto& ui=energyWindow?energyUi:stageInfoUi;
    const float before=ui.time;ui.Tick(dt);
    if(energyWindow&&energyRefillAge>=0){energyRefillAge+=dt;if(energyRefillAge+.000001f>=11.0f/30)energyRefillAge=-1;}
    if(!ui.closing&&before<.3f&&ui.time>=.3f)sounds.push_back(L"uiPopup");
    if(ui.closing&&before<.1f&&ui.time>=.1f)sounds.push_back(SoundCue(L"uiPopup",1,1.4f));
    if(!energyWindow&&ui.closing&&before<.32f&&ui.time>=.32f)++effectResetGeneration;
    if(!ui.Closed())return;
    if(energyWindow){energyPopup=false;energyRefillAge=-1;++effectResetGeneration;return;}
    stageInfoPopup=false;
    if(stageInfoPlay){const auto root=stageInfoRoot;const int index=stageInfoIndex;stageInfoRoot.clear();stageInfoPlay=false;StartStage(root,index);}
}
}
