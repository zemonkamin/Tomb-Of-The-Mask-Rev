#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalMasks.h"
#include <sstream>
#include <algorithm>
namespace Tomb {
bool GameSession::LevelNoticeUnlocksMask() const {
    for(const auto& mask:OriginalMasks::Catalog)if(mask.unlockLevel==levelNoticeValue)return true;
    return false;
}
bool GameSession::OpenLevelNotice() {
    if(levelNoticeActive||IntroductionActive()||rouletteMode||shopPopup||missionsPopup||settingsPopup||languagesPopup||energyPopup||stageInfoPopup||
        (state!=State::StageMap&&state!=State::ArcadeMenu)||acknowledgedLevel>=PlayerLevel())return false;
    levelNoticeValue=acknowledgedLevel+1;levelNoticeActive=true;levelNoticeClosing=false;levelNoticeTime=0;
    levelNoticeStars.Reset();sounds.push_back(L"newLevel");return true;
}
bool GameSession::CloseLevelNotice() {
    if(!LevelNoticeReady())return false;
    acknowledgedLevel=std::max(acknowledgedLevel,levelNoticeValue);
    levelNoticeClosing=true;levelNoticeTime=0;sounds.push_back(L"uiButton");return true;
}
void GameSession::TickLevelNotice(float dt) {
    if(!levelNoticeActive)return;
    const float previous=levelNoticeTime;levelNoticeTime+=dt;
    if(!levelNoticeClosing&&previous<.8f&&levelNoticeTime>=.8f){levelNoticeStars.StartLevel(unsigned(levelNoticeValue));sounds.push_back(L"uiPopup");}
    if(levelNoticeStars.active)levelNoticeStars.Tick(dt);
    if(levelNoticeClosing&&levelNoticeTime+.000001f>=.3f){levelNoticeActive=false;levelNoticeClosing=false;levelNoticeStars.Reset();}
}
std::wstring GameSession::SerializeLevelNotices() const {
    return L"1 "+std::to_wstring(acknowledgedLevel)+L" "+std::to_wstring(levelNoticeActive&&!levelNoticeClosing?levelNoticeValue:0);
}
bool GameSession::RestoreLevelNotices(const std::wstring& value) {
    std::wistringstream in(value);int version=0,ack=0,pending=0;
    if(!(in>>version>>ack>>pending)||version!=1||ack<1||ack>20||ack>PlayerLevel()||pending<0||pending>PlayerLevel()||(pending&&pending!=ack+1))return false;
    in>>std::ws;if(!in.eof())return false;
    acknowledgedLevel=ack;levelNoticeValue=pending;levelNoticeActive=false;levelNoticeClosing=false;levelNoticeStars.Reset();return true;
}
}
