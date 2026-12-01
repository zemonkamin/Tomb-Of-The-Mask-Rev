#include "Rendering/GameRenderer.h"
#include "Rendering/OriginalHud.h"
#include "Gameplay/OriginalMasks.h"
#include "Gameplay/OriginalPowerups.h"
#include "Gameplay/OriginalStore.h"
#include "Gameplay/OriginalRewardEffects.h"
#include "UI/ShopLayout.h"
#include "UI/Localization.h"
#include <algorithm>
#include <vector>

namespace Tomb {
void GameRenderer::MainShopScreen(const GameSession& game,float width,float height) {
    UiPanel(OriginalHud::MainShop,sizeof(OriginalHud::MainShop)/sizeof(*OriginalHud::MainShop),game,width,height,D2D1::ColorF(1,246.0f/255,0));
    EnergyPopup(game,width,height);
}
void GameRenderer::Shop(const GameSession& game,float width,float height) {
    const auto yellow=D2D1::ColorF(1,246.0f/255,0);
    if(game.coinsShopPopup) {
        UiPanel(OriginalHud::CoinsShop,sizeof(OriginalHud::CoinsShop)/sizeof(*OriginalHud::CoinsShop),game,width,height,yellow);
        if(!game.coinsShopUi.ContentVisible())return;
    } else if(!game.shopEmbedded)UiPanel(OriginalHud::Shop,sizeof(OriginalHud::Shop)/sizeof(*OriginalHud::Shop),game,width,height,yellow);
    const float scale=UiScale(width,height),units=width/scale,center=102-height/(2*scale);
    const auto viewport=ShopViewport(width,height);
    dc->PushAxisAlignedClip(D2D1::RectF(viewport.left,viewport.top,viewport.right,viewport.bottom),D2D1_ANTIALIAS_MODE_ALIASED);
    uiClip=viewport;uiClipActive=true;
    if(game.shopTab==2) {
        for(int index=0;index<13;++index) {
            const float left=6+97*index+VisibleShopOffset(game,width,height);
            if(left+97<0||left>units)continue;
            const bool chest=index==12,owned=game.ProductOwned(index);
            const bool enabled=game.CanClaimProduct(index);
            const auto& product=OriginalStore::Products[chest?8:index];
            std::vector<UiElement> items(OriginalHud::ResourceCard,OriginalHud::ResourceCard+sizeof(OriginalHud::ResourceCard)/sizeof(UiElement));
            std::vector<std::wstring> captions;captions.reserve(3);
            for(auto& item:items) {
                item.constants[0]+=left-units*.5f;item.constants[1]+=center;
                if(item.id==3589)item.action=enabled?5000+index:-1;
                if(item.id==4394)item.sprite=chest?L"Chests":product.icon;
                if(item.kind!=2)continue;
                std::wstring caption;
                if(item.id==4410)caption=Localized(chest?L"str.freeChests":product.header,game.language);
                else if(item.id==4427) {
                    if(chest)caption=LocalizedNumber(L"str.spins.youHave.2",game.language,game.freeSpins);
                    else if(index==8)caption=LocalizedNumber(L"str.iap.pack0.description",game.language,product.amount)+L"\n5 "+Localized(L"str.spins.2",game.language);
                    else caption=LocalizedNumber(product.description,game.language,product.amount);
                } else caption=Localized(!enabled?L"str.btn.upgrade.max":L"str.free",game.language);
                float font=item.font;const float limit=item.id==3901?76.0f:82.0f;
                const float raw=TextWidth(caption,font)+font*.2f;if(raw>limit)font*=limit/raw;
                const float height=TextHeight(caption,font,.64f),maxHeight=item.id==4410?23.0f:17.0f;
                if(height>maxHeight)font*=maxHeight/height;
                item.font=font;item.maxWidth=limit;captions.push_back(caption);item.text=captions.back().c_str();
            }
            UiPanel(items.data(),items.size(),game,width,height,yellow,index+200);
        }
        dc->PopAxisAlignedClip();uiClipActive=false;
        if(game.coinsShopPopup)UiPanel(OriginalHud::CoinsShopMask,sizeof(OriginalHud::CoinsShopMask)/sizeof(*OriginalHud::CoinsShopMask),game,width,height,yellow);
        return;
    }
    if(game.shopTab==1) {
        const UiElement* const cards[]={OriginalHud::PowerupCard0,OriginalHud::PowerupCard1,OriginalHud::PowerupCard2,OriginalHud::PowerupCard3,OriginalHud::PowerupCard4};
        const size_t counts[]={sizeof(OriginalHud::PowerupCard0)/sizeof(UiElement),sizeof(OriginalHud::PowerupCard1)/sizeof(UiElement),sizeof(OriginalHud::PowerupCard2)/sizeof(UiElement),sizeof(OriginalHud::PowerupCard3)/sizeof(UiElement),sizeof(OriginalHud::PowerupCard4)/sizeof(UiElement)};
        for(int kind=0;kind<=4;++kind) {
            const float left=6+97*kind+VisibleShopOffset(game,width,height);
            if(left+97<0||left>units)continue;
            std::vector<UiElement> items(cards[kind],cards[kind]+counts[kind]);
            std::vector<std::wstring> captions;captions.reserve(12);
            const int cost=kind==0?(game.shields<10?game.ShieldCost():-1):game.PowerupCost(kind);
            for(auto& item:items) {
                item.constants[0]+=left-units*.5f;item.constants[1]+=center;
                if(item.action==4000+kind)item.action=cost>=0&&game.coins>=cost?4000+kind:-1;
                if(item.kind!=2)continue;
                std::wstring caption;
                if(item.id==4280){caption=std::to_wstring(game.shields);item.maxWidth=16;}
                else if(item.id==3526){caption=L"+"+std::to_wstring(OriginalPowerups::ScoreAdd);item.maxWidth=26;}
                else if(item.buttonOwner) {
                    caption=cost<0?Localized(L"str.btn.upgrade.max",game.language):game.freePurchases?Localized(L"str.free",game.language):
                        LocalizedNumber(kind==0?L"str.btn.buy.money":L"str.btn.upgrade.coins",game.language,cost);
                    item.maxWidth=76;
                } else {
                    caption=LocalizedNumber(item.text,game.language,kind==0?30:game.PowerupEffect(kind));item.maxWidth=84;
                }
                float font=item.font;const float raw=TextWidth(caption,font)+font*.2f;
                if(raw>item.maxWidth)font*=item.maxWidth/raw;
                if(std::wstring(item.text).find(L".description")!=std::wstring::npos&&item.id!=4280) {
                    const float inkHeight=TextHeight(caption,font,.64f);
                    if(inkHeight>17)font*=17/inkHeight;
                }
                item.font=font;captions.push_back(caption);item.text=captions.back().c_str();
            }
            UiPanel(items.data(),items.size(),game,width,height,yellow,kind+100);
            if(kind>0) {
                const float cx=(left+49)*scale,cy=height-99*scale;
                const auto bounds=D2D1::RectF(cx-31.5f*scale,cy-6*scale,cx+31.5f*scale,cy+6*scale);
                dc->PushAxisAlignedClip(D2D1::RectF(bounds.left,bounds.top,bounds.left+63*scale*(game.PowerupLevel(kind)-1)/9,bounds.bottom),D2D1_ANTIALIAS_MODE_ALIASED);
                auto full=Bitmap(L"Powerup_upgrade_bar_full",yellow);
                if(full)dc->DrawBitmap(full.Get(),bounds,1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
                dc->PopAxisAlignedClip();
            }
        }
        dc->PopAxisAlignedClip();uiClipActive=false;return;
    }
    for(int index=0;index<16;++index) {
        const auto& mask=OriginalMasks::Catalog[index];
        const float left=6+97*mask.shopIndex+VisibleShopOffset(game,width,height);
        if(left+97<0||left>units)continue;
        std::vector<UiElement> items(OriginalHud::MaskCard,OriginalHud::MaskCard+sizeof(OriginalHud::MaskCard)/sizeof(*OriginalHud::MaskCard));
        std::vector<std::wstring> text;text.reserve(10);
        const bool purchased=game.MaskPurchased(index),available=game.MaskUnlocked(index);
        const bool canSelect=purchased&&index!=game.activeMask;
        const bool canBuy=!purchased&&game.CanSelectMask(index);
        for(auto& item:items) {
            item.constants[0]+=left-units*.5f;item.constants[1]+=center;
            if(item.id==3602){text.push_back(Localized(mask.name,game.language));item.text=text.back().c_str();item.maxWidth=84;}
            if(item.id==3415){text.push_back(game.MaskButtonText(index));item.text=text.back().c_str();item.maxWidth=76;}
            if(item.id==4442)item.action=canSelect||canBuy?3000+index:-1;
            item.buttonOwner=item.buttonOwner?4442:0;
            if(item.id==4195){item.sprite=mask.idle[game.ShopMaskFrame(index)];item.color[0]=purchased||available?1.0f:0.0f;item.color[1]=purchased||available?246.0f/255:0.0f;item.color[2]=0;}
        }
        const size_t firstDescription=items.size();
        const float descriptionTop=center+9;
        float cursor=descriptionTop;
        auto append=[&](const UiElement& source,const std::wstring& caption,int id,float y) {
            auto item=source;item.id=id;item.action=0;item.buttonOwner=0;
            item.coefficients[0]=item.coefficients[1]=0;
            item.constants[0]=left+49-units*.5f;
            item.maxWidth=84;text.push_back(caption);item.text=text.back().c_str();
            float font=item.font;const float raw=TextWidth(caption,font)+font*.2f;
            if(raw>84)font*=84/raw;
            const auto ink=TextBounds(caption,0,0,font,.64f);
            item.font=font;
            item.constants[1]=y-item.constants[3]*.5f+ink.top;
            items.push_back(item);
            return std::max(TextHeight(caption,font,.64f),ink.bottom-ink.top);
        };
        for(unsigned feature=0;feature<mask.featureCount;++feature) {
            const auto value=mask.features[feature];
            const auto caption=LocalizedNumber((L"str.char.description."+std::to_wstring(value.type)).c_str(),game.language,value.value);
            cursor-=append(OriginalHud::MaskDescription[0],caption,3877+int(feature)*10000,cursor)+1;
            if(value.type) {
                const auto caption=Localized(value.type<2?L"str.availableEveryWhere":L"str.arcadeModeOnly",game.language);
                cursor-=append(OriginalHud::MaskSubDescription[0],caption,3417+int(feature)*10000,cursor)+3.5f;
            }
        }
        const float span=descriptionTop-cursor;
        if(span>44)for(size_t i=firstDescription;i<items.size();++i) {
            auto& label=items[i];const std::wstring caption=label.text;
            const auto before=TextBounds(caption,0,0,label.font,.64f);
            const float oldTop=label.constants[1]+label.constants[3]*.5f-before.top;
            const float top=descriptionTop-(descriptionTop-oldTop)*44/span;
            label.font*=44/span;const auto after=TextBounds(caption,0,0,label.font,.64f);
            label.constants[1]=top-label.constants[3]*.5f+after.top;
        }
        UiPanel(items.data(),items.size(),game,width,height,yellow,index+1);
        if(game.maskUnlockAge[index]>=0)for(const auto& icon:items)if(icon.id==4195) {
            const auto& effect=OriginalRewardEffects::Clips[3];const unsigned frame=unsigned((game.maskUnlockAge[index]+.000001f)*effect.rate);
            if(frame>=effect.count)break;
            const auto rect=ElementRect(icon,width,height);const float x=(rect.left+rect.right)*.5f,y=(rect.top+rect.bottom)*.5f;
            auto bitmap=Bitmap(effect.frames[frame],yellow);
            if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-effect.width*.5f*scale,y-effect.height*.5f*scale,x+effect.width*.5f*scale,y+effect.height*.5f*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
            break;
        }
    }
    dc->PopAxisAlignedClip();uiClipActive=false;
}
}
