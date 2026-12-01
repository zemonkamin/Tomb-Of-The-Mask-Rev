#pragma once
#include "UI/UiLayout.h"
#include "Gameplay/GameSession.h"
#include "UI/Localization.h"
#include <algorithm>
namespace Tomb {
inline float EnergyElementLeft(int id,const GameSession& game) {
    auto field=[&](const std::wstring& text,float font){return MeasureUiText(text,game.language,font)+font*.2f;};
    const float count=field(std::to_wstring(game.energy.count),10);
    const float minute=field(std::to_wstring(game.energy.Remaining()/60),5);
    const float minUnit=field(Localized(L"str.minutes",game.language),3.75f);
    const float second=field(std::to_wstring(game.energy.Remaining()%60),5);
    const float secUnit=field(Localized(L"str.seconds",game.language),3.75f);
    const float row=minute+minUnit+second+secUnit-2;
    const float details=game.energy.count>=game.energy.maximum?field(Localized(L"str.btn.upgrade.max",game.language),5):
        std::max(row,field(Localized(L"str.nextIn",game.language),3.75f));
    const float origin=-(11+count+details+20)*.5f,clock=origin+11+count;
    switch(id) {
    case 3454:return origin;case 3651:return origin+11;
    case 3818:case 4021:case 4094:return clock;
    case 3431:return clock+minute-1;
    case 4282:return clock+minute-1+minUnit;
    case 4102:return clock+minute-1+minUnit+second-1;
    case 4066:return clock+details;
    default:return 0;
    }
}
struct StagePoint {float x,y;};
inline StagePoint StagePosition(int stage) {
    const int index=std::max(0,std::min(199,stage-1));
    int row=index%2;if(index%4>1)row=1-row;
    return {21.0f+54*(index/2),30.0f-52*row};
}
inline float StageContentWidth(float viewportWidth) {return 99*54.0f+21+61+viewportWidth*.5f;}
inline float ClampMapOffset(float offset,float viewportWidth) {
    return std::max(viewportWidth-StageContentWidth(viewportWidth),std::min(0.0f,offset));
}
inline float VisibleMapOffset(const GameSession& game,float width,float height) {
    const float units=width/UiScale(width,height);
    if(game.mapElasticOffset&&!game.mapFocusRequested)return game.mapOffset;
    return ClampMapOffset(game.mapFocusRequested?units*.5f-StagePosition(game.selectedStage).x:game.mapOffset,units);
}
inline UiRect StageViewport(float width,float height) {
    const float half=65*UiScale(width,height);return {0,height*.5f-half,width,height*.5f+half};
}
inline UiRect StageButtonRect(int stage,const GameSession& game,float width,float height) {
    const auto point=StagePosition(stage);const float scale=UiScale(width,height);
    const float x=(point.x+VisibleMapOffset(game,width,height))*scale,y=height*.5f-point.y*scale;
    return {x-16*scale,y-13*scale,x+16*scale,y+13*scale};
}
inline int HitStageMap(const GameSession& game,float x,float y,float width,float height) {
    if(!StageViewport(width,height).Contains(x,y))return 0;
    for(int stage=1;stage<=game.progress.LastUnlocked();++stage)
        if(StageButtonRect(stage,game,width,height).Contains(x,y))return stage;
    return 0;
}
}
