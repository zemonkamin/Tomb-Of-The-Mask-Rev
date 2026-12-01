#include "Rendering/GameRenderer.h"
#include "Rendering/OriginalMenus.h"
#include "Rendering/OriginalMenuAnimations.h"
#include "UI/Localization.h"
#include "Core/OriginalCamera.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
namespace {
template<size_t N> float Sample(const OriginalMenuAnimations::Key (&keys)[N],float time,unsigned channel=0) {
    const OriginalMenuAnimations::Key* selected=nullptr;
    for(const auto& key:keys)if(key.channel==channel&&key.time<=time)selected=&key;
    if(!selected)return 0;
    const auto c=selected->coefficients;
    const float t=time-selected->time;
    return ((c[0]*t+c[1])*t+c[2])*t+c[3];
}
template<size_t N,size_t M> const wchar_t* Frame(const OriginalMenuAnimations::Key (&keys)[N],
    const wchar_t* const (&sprites)[M],float time) {
    const int index=std::max(0,std::min(int(M)-1,int(Sample(keys,time))));
    return sprites[index];
}
}
void GameRenderer::Menu(const GameSession& game,float width,float height) {
    using namespace OriginalMenuAnimations;
    const float scale=height/(OriginalOrthographicSize(width,height)*200),cx=width*.5f,cy=height*.5f;
    auto draw=[&](const OriginalMenus::Image& item,float x,float y) {
        const auto color=D2D1::ColorF(item.r,item.g,item.b,item.a);
        auto bitmap=Bitmap(item.name,color);
        if(!bitmap)return;
        const float halfWidth=item.width*scale*.5f,halfHeight=item.height*scale*.5f;
        const float px=cx+x*scale,py=cy-y*scale;
        const auto pixels=bitmap->GetPixelSize();
        const float left=item.border[0],bottom=item.border[1],right=item.border[2],top=item.border[3];
        if(left+right+top+bottom==0) {
            dc->DrawBitmap(bitmap.Get(),D2D1::RectF(px-halfWidth,py-halfHeight,px+halfWidth,py+halfHeight),
                item.a,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        } else {
            const float sx[4]={0,left,float(pixels.width)-right,float(pixels.width)};
            const float sy[4]={0,top,float(pixels.height)-bottom,float(pixels.height)};
            const float xscale=std::min(1.0f,item.width/std::max(1.0f,left+right));
            const float yscale=std::min(1.0f,item.height/std::max(1.0f,top+bottom));
            const float dx[4]={px-halfWidth,px-halfWidth+left*scale*xscale,px+halfWidth-right*scale*xscale,px+halfWidth};
            const float dy[4]={py-halfHeight,py-halfHeight+top*scale*yscale,py+halfHeight-bottom*scale*yscale,py+halfHeight};
            for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col) {
                if(dx[col+1]<=dx[col]||dy[row+1]<=dy[row])continue;
                const float sw=std::max(.001f,sx[col+1]-sx[col]);
                const float sh=std::max(.001f,sy[row+1]-sy[row]);
                dc->DrawBitmap(bitmap.Get(),D2D1::RectF(dx[col],dy[row],dx[col+1],dy[row+1]),item.a,
                    D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR,D2D1::RectF(sx[col],sy[row],sx[col]+sw,sy[row]+sh));
            }
        }
    };
    // Seven clouds, y=-60+i*15 in CloudsNode (anchored y=80), 8..12 UI units/s.
    // Positions/variants use a reproducible seed; the original Unity RNG seed is unknown.
    for(unsigned i=0;i<7;++i) {
        const float x=std::fmod(float((i*73)%330)+game.menuElapsed*(8+i%5),340.0f)-200;
        draw(OriginalMenus::Clouds[i%3],x,20+float(i)*15);
    }
    for(auto item:OriginalMenus::MainMenu) {
        if(std::wstring(item.name)==L"Logo_reveal_13")continue;
        if(std::wstring(item.name)==L"Tower_1")item.name=Frame(MainTowerKeys,MainTowerSprites,std::fmod(game.menuElapsed,MainTowerDuration));
        if(std::wstring(item.name)==L"Water_1")item.name=Frame(MainWaterKeys,MainWaterSprites,std::fmod(game.menuElapsed,MainWaterDuration));
        if(std::wstring(item.name)==L"Ship_1")item.name=Frame(MainBoatKeys,MainBoatSprites,std::fmod(game.menuElapsed,MainBoatDuration));
        draw(item,item.x,item.y);
    }
    if(game.menuElapsed<3.1f) {
        brush->SetColor(D2D1::ColorF(0,0,0,std::min(1.0f,3.1f-game.menuElapsed)));
        dc->FillRectangle(D2D1::RectF(0,0,width,height),brush.Get());
    }
    for(auto item:OriginalMenus::MainMenu)if(std::wstring(item.name)==L"Logo_reveal_13"&&game.menuElapsed>=.1f) {
        item.name=Frame(MainLogoKeys,MainLogoSprites,game.menuElapsed-.1f);
        draw(item,item.x,item.y);
    }
    if(game.menuElapsed<3.1f)return;
    const auto caption=Localized(L"str.tapToPlay",game.language);
    const float size=5*scale;
    const float time=game.menuElapsed-3.1f;
    auto color=D2D1::ColorF(.839215696f,0,1);
    if(time<TapToPlayAppearDuration)color.a=std::max(0.0f,std::min(1.0f,Sample(TapToPlayAppearKeys,time)));
    else {
        const float phase=std::fmod(time-TapToPlayAppearDuration,TapToPlayDuration);
        color=D2D1::ColorF(Sample(TapToPlayKeys,phase,0),Sample(TapToPlayKeys,phase,1),Sample(TapToPlayKeys,phase,2));
    }
    Label(caption,cx-TextWidth(caption,size)*.5f,cy+80*scale-size*.5f,size,
        color);
}
}
