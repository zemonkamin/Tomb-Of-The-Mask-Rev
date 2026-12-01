#include "Rendering/GameRenderer.h"
#include "Rendering/OriginalHud.h"
#include "UI/StageMap.h"
#include <vector>
namespace Tomb {
void GameRenderer::StageMap(const GameSession& game,float width,float height) {
    const auto yellow=D2D1::ColorF(1,246.0f/255,0),purple=D2D1::ColorF(214.0f/255,0,1);
    const float scale=UiScale(width,height),offset=VisibleMapOffset(game,width,height);
    if(game.shopPopup&&game.shopEmbedded) {
        MainShopScreen(game,width,height);return;
    }
    UiPanel(OriginalHud::StageMap,sizeof(OriginalHud::StageMap)/sizeof(*OriginalHud::StageMap),game,width,height,yellow);
    uiClip=StageViewport(width,height);uiClipActive=true;
    dc->PushAxisAlignedClip(D2D1::RectF(uiClip.left,uiClip.top,uiClip.right,uiClip.bottom),D2D1_ANTIALIAS_MODE_ALIASED);
    auto positioned=[&](const UiElement* source,size_t count,float x,float y,D2D1_COLOR_F tint,int stage) {
        std::vector<UiElement> items(source,source+count);
        for(auto& item:items) {
            item.constants[0]+=offset+x-width/(2*scale);item.constants[1]+=y;
            if(source!=OriginalHud::ComingSoon) {
                item.color[0]=tint.r;item.color[1]=tint.g;item.color[2]=tint.b;
            }
            if(stage>0) {
                const bool locked=stage>game.progress.LastUnlocked();
                if(item.id==4401&&!locked)item.kind=-1;
                if(item.id==4277&&locked)item.kind=-1;
                if(item.id==4002&&(locked||game.progress.PrizeClaimed(stage)))item.kind=-1;
                if(item.id==3608)item.kind=-1;
                const int star=item.id==4492?0:item.id==4079?1:item.id==4001?2:-1;
                if(star>=0&&(locked||game.progress.Stars(stage)<=star))item.kind=-1;
                if(item.id==3626)item.action=locked?-1:1000+stage;
                // Number/lock icons are black; button/earned stars follow the route colour.
                if(item.id==4277||item.id==4401||item.id==4002)item.color[0]=item.color[1]=item.color[2]=0;
            }
        }
        UiPanel(items.data(),items.size(),game,width,height,tint,stage>0?stage:0);
    };
    for(int stage=2;stage<=200;++stage) {
        const auto point=StagePosition(stage);if((point.x+offset)*scale<-80*scale||(point.x+offset)*scale>width+80*scale)continue;
        const int index=stage-1;const UiElement* line=nullptr;size_t count=0;
        if(index%2==0){line=OriginalHud::LineLeft;count=sizeof(OriginalHud::LineLeft)/sizeof(*line);}
        else if(index%4==1){line=OriginalHud::LineUp;count=sizeof(OriginalHud::LineUp)/sizeof(*line);}
        else {line=OriginalHud::LineDown;count=sizeof(OriginalHud::LineDown)/sizeof(*line);}
        positioned(line,count,point.x,point.y,stage<=game.progress.LastUnlocked()?yellow:purple,0);
    }
    for(int stage=1;stage<=200;++stage) {
        const auto point=StagePosition(stage);if((point.x+offset)*scale<-40*scale||(point.x+offset)*scale>width+40*scale)continue;
        if(stage==game.selectedStage) {
            auto selected=OriginalHud::StageButton[0];selected.sprite=OriginalHud::StageBackgrounds[0];
            selected.constants[2]=34;selected.constants[3]=28;selected.action=0;selected.buttonOwner=0;
            for(auto& border:selected.border)border=0;
            positioned(&selected,1,point.x,point.y,D2D1::ColorF(0,1,210.0f/255),0);
        }
        positioned(OriginalHud::StageButton,sizeof(OriginalHud::StageButton)/sizeof(*OriginalHud::StageButton),
            point.x,point.y,stage<=game.progress.LastUnlocked()?yellow:purple,stage);
    }
    const float coming=99*54.0f+21+61;
    if((coming+offset)*scale<width+100*scale)
        positioned(OriginalHud::ComingSoon,sizeof(OriginalHud::ComingSoon)/sizeof(*OriginalHud::ComingSoon),coming,-35,purple,0);
    dc->PopAxisAlignedClip();uiClipActive=false;
    if(game.stageInfoPopup) {
        if(game.progress.PrizeClaimed(game.selectedStage))
            UiPanel(OriginalHud::StageInfoClaimed,sizeof(OriginalHud::StageInfoClaimed)/sizeof(*OriginalHud::StageInfoClaimed),game,width,height,yellow);
        else UiPanel(OriginalHud::StageInfo,sizeof(OriginalHud::StageInfo)/sizeof(*OriginalHud::StageInfo),game,width,height,yellow);
    }
    EnergyPopup(game,width,height);
}
}
