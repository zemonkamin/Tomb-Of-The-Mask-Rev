#pragma once
#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalMissions.h"
#include "Rendering/OriginalHud.h"
#include "UI/Localization.h"
#include "UI/OriginalMissionBlink.h"
namespace Tomb {
inline UiElement MissionElement(const UiElement& original,const GameSession& game,int slot,bool previous=false) {
    auto e=original;const auto info=game.DisplayMission(slot,previous);
    if(!game.missionUi.PanelVisible()){e.kind=-1;e.action=0;return e;}
    e.constants[0]+=game.missionUi.NodeX(slot,previous);
    e.constants[1]+=34-44*slot;
    if(e.id==3437){e.sprite=OriginalMissions::Icons[info.type];e.color[0]=e.color[1]=e.color[2]=0;}
    if(e.action==6000)e.action=info.Ready()?6000+slot:int(UiAction::Block);
    if(previous||!game.missionUi.Ready())e.action=0;
    if(e.id==3995&&!info.Ready()){e.color[0]=e.color[1]=.55f;e.color[2]=0;}
    if(info.Ready()&&(e.id==3995||e.id==4415))OriginalMissionBlink::Color(game.missionUi.time,e.color);
    if(e.id==4415) {
        const float fraction=info.subtype==2?(info.Ready()?1.0f:0.0f):std::min(1.0f,float(info.current)/info.target);
        const float old=e.constants[2];e.constants[2]*=fraction;e.constants[0]+=(e.constants[2]-old)*.5f;
    }
    return e;
}
inline std::wstring MissionDescription(const MissionInfo& info,const std::wstring& language) {
    std::wstring key=L"str.mission.description."+std::to_wstring(info.type);
    if(info.type==1||info.type==7) {
        int form=info.target==1?1:info.target==2?2:3;
        // The third entry is populated only in locales with extra plural forms.
        const auto third=key+L".3";const auto extra=Localized(third.c_str(),language);
        if(extra==third||extra.empty()) {
            if(info.target%100>=11&&info.target%100<=19)form=1;
            else form=info.target%10>=2&&info.target%10<=4?2:1;
            if(info.target<=2)form=info.target;
        }
        key+=L"."+std::to_wstring(form);
    }
    return LocalizedNumber(key.c_str(),language,info.target);
}
inline UiAction HitMissions(const GameSession& game,float x,float y,float width,float height) {
    for(int slot=2;slot>=0;--slot)for(size_t i=sizeof(OriginalHud::MissionNode)/sizeof(UiElement);i>0;--i) {
        const auto e=MissionElement(OriginalHud::MissionNode[i-1],game,slot);
        if(e.action&&ElementRect(e,width,height).Contains(x,y))return static_cast<UiAction>(e.action);
    }
    return HitUi(OriginalHud::Missions,x,y,width,height);
}
}
