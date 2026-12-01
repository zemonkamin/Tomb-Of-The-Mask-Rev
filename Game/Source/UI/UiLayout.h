#pragma once
#include "Core/OriginalCamera.h"
#include <cstddef>
namespace Tomb {
enum class UiAction { Block=-1, None=0, Pause=1, Resume=2, Exit=3, Music=4, Sound=5,
                      NextStage=6, Replay=7, CloseEnergy=8, RefillEnergy=9,
                      OpenEnergy=10,CloseStageInfo=11,PlaySelected=12,BuyShield=13,Shield=14,
                      OpenSettings=15,CloseSettings=16,OpenLanguages=17,CloseLanguages=18,ApplyLanguage=19,
                      OpenShop=20,CloseShop=21,ShopMasks=22,ShopPowerups=23,
                      OpenMap=24,OpenArcade=25,Tutorial=26,RemoveAds=27,RestorePurchases=28,Terms=29,
                      PlayArcade=30,HighScores=31,
                      CoinPurchases=32,Revive=33,DeclineRevive=34,OpenMissions=35,CloseMissions=36,OpenRewardChest=37,ClaimChestReward=38,DoubleChestReward=39,
                      CloseLevelNotice=40,ConfirmExit=41,CancelExit=42,ShopCoins=43,ShareScore=44,StageBase=1000,LanguageBase=2000,MaskBase=3000,PowerupBase=4000 };
struct UiElement {
    int id,kind,action,condition;
    const wchar_t* sprite;
    const wchar_t* text;
    float coefficients[4],constants[4],color[4],background[4],border[4],pivot[2],font,maxWidth;
    int buttonOwner;
};
struct UiRect {
    float left,top,right,bottom;
    bool Contains(float x,float y) const {return x>=left&&x<=right&&y>=top&&y<=bottom;}
};
struct UiPlacement { int panel,id,kind,owner;UiRect rect;float font; };
inline float UiScale(float width,float height) {
    return height/(OriginalOrthographicSize(width,height)*200);
}
inline UiRect ElementRect(const UiElement& item,float width,float height) {
    const float scale=UiScale(width,height),w=width/scale,h=height/scale;
    const float x=(w*.5f+item.coefficients[0]*w+item.constants[0])*scale;
    const float y=(h*.5f-item.coefficients[1]*h-item.constants[1])*scale;
    const float rw=(item.coefficients[2]*w+item.constants[2])*scale;
    const float rh=(item.coefficients[3]*h+item.constants[3])*scale;
    return {x-rw*.5f,y-rh*.5f,x+rw*.5f,y+rh*.5f};
}
inline bool ElementVisible(const UiElement& item,bool musicMuted,bool soundMuted) {
    switch(item.condition) {
    case 1:return !musicMuted;case 2:return musicMuted;
    case 3:return !soundMuted;case 4:return soundMuted;default:return true;
    }
}
template<size_t N> UiAction HitUi(const UiElement (&items)[N],float x,float y,float w,float h) {
    for(size_t i=N;i>0;--i)if(items[i-1].action&&ElementRect(items[i-1],w,h).Contains(x,y))
        return static_cast<UiAction>(items[i-1].action);
    return UiAction::None;
}
}
