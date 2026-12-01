#pragma once
#include "Gameplay/GameSession.h"
#include "Gameplay/OriginalMasks.h"
#include "UI/UiLayout.h"
#include <algorithm>
namespace Tomb {
inline float ClampShopOffset(float offset,float units,int cards=16){return std::max(std::min(0.0f,units-(cards*97+14.0f)),std::min(0.0f,offset));}
inline float VisibleShopOffset(const GameSession& game,float width,float height){
    const float units=width/UiScale(width,height);
    if(game.shopElasticOffset&&!game.shopFocusRequested)return game.shopOffset;
    if(game.shopTab==1)return ClampShopOffset(game.shopOffset,units,5);
    if(game.shopTab==2)return ClampShopOffset(game.shopOffset,units,13);
    const int selected=std::max(0,std::min(15,game.activeMask));
    return ClampShopOffset(game.shopFocusRequested?units*.5f-6-(OriginalMasks::Catalog[selected].shopIndex+.5f)*97:game.shopOffset,units);
}
inline UiRect ShopViewport(float width,float height){
    const float s=UiScale(width,height);return {0,height-162*s,width,height-36*s};
}
inline UiRect MaskButtonRect(int index,const GameSession& game,float width,float height){
    const float s=UiScale(width,height);const auto& mask=OriginalMasks::Catalog[index];
    const float x=(55+mask.shopIndex*97+VisibleShopOffset(game,width,height))*s;
    // Native card height=120, bottom pivot of the 23-unit button.
    const float bottom=height-42*s;return {x-42*s,bottom-23*s,x+42*s,bottom};
}
inline int HitShopMask(const GameSession& game,float x,float y,float width,float height){
    if(game.shopTab!=0)return -1;
    if(!ShopViewport(width,height).Contains(x,y))return -1;
    for(int i=0;i<16;++i)if(MaskButtonRect(i,game,width,height).Contains(x,y))return i;
    return -1;
}
inline UiRect PowerupButtonRect(int kind,const GameSession& game,float width,float height) {
    const float s=UiScale(width,height),x=(55+kind*97+VisibleShopOffset(game,width,height))*s;
    const float bottom=height-42*s;return {x-42*s,bottom-23*s,x+42*s,bottom};
}
inline int HitShopPowerup(const GameSession& game,float x,float y,float width,float height) {
    if(game.shopTab!=1||!ShopViewport(width,height).Contains(x,y))return -1;
    for(int kind=0;kind<=4;++kind)if(PowerupButtonRect(kind,game,width,height).Contains(x,y))return kind;
    return -1;
}
inline int HitShopProduct(const GameSession& game,float x,float y,float width,float height) {
    if(game.shopTab!=2||!ShopViewport(width,height).Contains(x,y))return -1;
    for(int index=0;index<13;++index)if(PowerupButtonRect(index,game,width,height).Contains(x,y))return index;
    return -1;
}
}
