#include "Rendering/GameRenderer.h"
#include "Rendering/OriginalHud.h"
#include "UI/Localization.h"
#include "UI/GameUi.h"
#include "Rendering/OriginalTutorial.h"
#include "UI/Introduction.h"
#include "Gameplay/OriginalMasks.h"
#include "Gameplay/OriginalRoulette.h"
#include "Gameplay/OriginalRewardEffects.h"
#include "Rendering/OriginalLevelPopup.h"
#include "UI/OriginalMissionBlink.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
void GameRenderer::RecordUi(UiPlacement item) {
    if(uiClipActive) {
        item.rect.left=std::max(item.rect.left,uiClip.left);item.rect.top=std::max(item.rect.top,uiClip.top);
        item.rect.right=std::min(item.rect.right,uiClip.right);item.rect.bottom=std::min(item.rect.bottom,uiClip.bottom);
        if(item.rect.left>=item.rect.right||item.rect.top>=item.rect.bottom)return;
    }
    uiPlacements.push_back(item);
}
void GameRenderer::UiPanel(const UiElement* items,size_t count,const GameSession& game,
                           float width,float height,D2D1_COLOR_F activeColor,int stageNumber) {
    const float scale=UiScale(width,height);
    const auto replayText=Localized(L"str.replay",game.language);
    float replaySize=7.5f*scale;
    const float rawReplay=TextWidth(replayText,replaySize)+replaySize*.2f;
    if(rawReplay>62*scale)replaySize*=62*scale/rawReplay;
    const float replayWidth=TextWidth(replayText,replaySize)+replaySize*.2f;
    const float replayGroup=18*scale+replayWidth;
    for(size_t i=0;i<count;++i) {
        const auto item=PresentedElement(items[i],game,width,height);
        if(item.kind<0)continue;
        if(item.id==4232)RewardStars(game,width,height);
        auto rect=ElementRect(item,width,height);
        const int panel=(count?items[0].id:0)+stageNumber*10000;
        if(item.buttonOwner==item.id&&item.action!=0)
            RecordUi({panel,item.id,1,item.buttonOwner,rect,0});
        if(item.id==3617){const float shift=game.ResultScreenVisible()?game.ResultPresentation().GroupX(DefeatAnimationGroup(item.id))*scale:0;rect.left=width*.5f-replayGroup*.5f+shift;rect.right=rect.left+14*scale;}
        D2D1_COLOR_F color=D2D1::ColorF(item.color[0],item.color[1],item.color[2],item.color[3]);
        const int star=item.id==4462?0:item.id==3428?1:item.id==4303?2:-1;
        if(star>=0&&star>=game.stars)color=activeColor;
        if(item.kind==2) {
            std::wstring text;
            switch(item.id) {
            case 3509:text=std::to_wstring(game.levelNoticeValue);break;
            case 3899:text=LocalizedNumber(item.text,game.language,game.levelNoticeValue);break;
            case 3604:text=std::to_wstring(game.PlayerLevel());break;
            case 3870:text=LocalizedNumber(L"str.scoreX",game.language,game.PlayerLevel());break;
            case 4163:text=LocalizedNumber(L"str.maxLvl",game.language,20);break;
            case 4304:text=Localized(L"str.free",game.language)+L" X2";break;
            case 3867:text=L"+"+std::to_wstring(game.rouletteRewardValue);break;
            case 3792:
                if(game.rouletteRewardType==1)text=Localized(OriginalMasks::Catalog[game.rouletteRewardValue].name,game.language);
                else if(game.rouletteRewardType==0)text=LocalizedNumber(L"str.spins.coins",game.language,game.rouletteRewardValue);
                else text=LocalizedCount(game.rouletteRewardType==3?L"str.spins.shields":L"str.spins.energy",game.language,game.rouletteRewardValue);
                break;
            case 4448:text=MissionDescription(game.DisplayMission(stageNumber%100,stageNumber>=200),game.language);break;
            case 3473: {
                const auto info=game.DisplayMission(stageNumber%100,stageNumber>=200);
                text=info.subtype==2?(info.Ready()?L"1/1":L"0/1"):
                    std::to_wstring(std::min(info.current,info.target))+L"/"+std::to_wstring(info.target);break;
            }
            case 4052:text=Localized(game.DisplayMission(stageNumber%100,stageNumber>=200).Ready()?L"str.mission.claim":L"str.mission.reward",game.language);break;
            case 4050:text=std::to_wstring(game.DisplayMission(stageNumber%100,stageNumber>=200).reward)+L" $";break;
            case 3970:text=std::to_wstring(game.missions.ReadyCount());break;
            case 4344:case 4150:case 4100:case 4239:text=std::to_wstring(game.coins);break;
            case 3572:text=game.arcadeMode?Localized(L"str.pause",game.language):LocalizedNumber(L"str.stageValue",game.language,game.stage);break;
            case 3654:case 4228:text=LocalizedNumber(L"str.stageValue",game.language,game.stage);break;
            case 3965:text=L"+"+std::to_wstring(game.allDotsReward);break;
            case 4048:text=L"+1";break;
            case 3780:text=LocalizedNumber(L"str.stageValue",game.language,game.selectedStage);break;
            case 4140:text=Localized(game.selectedStage%3==0?L"str.bonusDescription.2":L"str.bonusDescription.1",game.language);break;
            case 3685:case 4426:text=std::to_wstring(game.shields);break;
            case 3716:text=std::to_wstring(game.lastArcadeScore);break;
            case 3914:text=std::to_wstring(game.bestArcadeScore);break;
            case 4182:text=std::to_wstring(game.score);break;
            case 4336:text=L"x"+std::to_wstring(game.scoreMultiplier);break;
            case 3837:text=Localized(LanguageNameKey(LanguageIndex(game.language)),game.language);break;
            case 3989:text=LocalizedNumber(item.text,game.language,30);break;
            case 4482:text=game.shields>=10?Localized(L"str.btn.upgrade.max",game.language):game.freePurchases?Localized(L"str.free",game.language):LocalizedNumber(item.text,game.language,game.ShieldCost());break;
            case 3698:
                text=(game.purchaseEntitlements&1)?Localized(L"str.iap.noAds.purchased",game.language):
                    game.freePurchases?Localized(L"str.iap.noAds.buy",game.language)+L"\n"+Localized(L"str.free",game.language):Localized(L"str.iap.noAds.header",game.language);
                break;
            case 4277:text=std::to_wstring(stageNumber);break;
            case 3651:text=std::to_wstring(game.energy.count);break;
            case 4094:text=std::to_wstring(game.energy.Remaining()/60);break;
            case 4282:text=std::to_wstring(game.energy.Remaining()%60);break;
            case 4113:case 4313:text=std::to_wstring(game.energy.count);break;
            case 3789:text=LocalizedNumber(item.text,game.language,game.energy.maximum);break;
            case 4807:text=game.energy.count<game.energy.maximum&&game.freePurchases?Localized(L"str.free",game.language):LocalizedNumber(game.energy.count<game.energy.maximum?item.text:L"str.btn.upgrade.max",game.language,game.energy.refillCost);break;
            case 3725: {
                const int seconds=game.energy.Remaining();
                text=std::to_wstring(seconds/60)+L":"+(seconds%60<10?L"0":L"")+std::to_wstring(seconds%60);break;
            }
            default:text=Localized(item.text,game.language);break;
            }
            float size=item.font*scale;
            const float rawWidth=TextWidth(text,size)+size*.2f;
            float maxWidth=item.maxWidth;
            // Leave the close button's 20-unit hit area clear, including accented capitals.
            if(item.id==3654||item.id==4228||item.id==4390||item.id==3660)maxWidth=70;
            if(item.id==4344)maxWidth=std::max(1.0f,width/(2*scale)-36);
            if(maxWidth>0&&rawWidth>maxWidth*scale)size*=maxWidth*scale/rawWidth;
            const float textWidth=TextWidth(text,size),fieldWidth=textWidth+size*.2f;
            const float fieldHeight=TextHeight(text,size,.64f);
            // TextFieldNew.UpdateSize resizes its own RectTransform around the original pivot.
            const float px=rect.left+(rect.right-rect.left)*item.pivot[0];
            const float py=rect.top+(rect.bottom-rect.top)*(1-item.pivot[1]);
            float textX=px-fieldWidth*item.pivot[0]+size*.1f;
            if(item.id==4670||item.id==4738||item.id==3858)textX=px-fieldWidth*.5f+size*.1f;
            if(item.id==4675)textX=width*.5f+replayGroup*.5f-fieldWidth+size*.1f+(game.ResultScreenVisible()?game.ResultPresentation().GroupX(DefeatAnimationGroup(item.id))*scale:0);
            float textY=py-fieldHeight*(1-item.pivot[1]);
            if(item.id==3913) {
                // Accented titles can extend above their serialized text field.
                // Keep the introductory line one UI unit above the actual ink.
                const auto header=TextBounds(text,textX,textY,size,.64f);
                for(size_t n=0;n<count;++n)if(items[n].id==3738) {
                    const auto title=PresentedElement(items[n],game);const auto box=ElementRect(title,width,height);
                    const auto caption=Localized(title.text,game.language);float titleSize=title.font*scale;
                    const float raw=TextWidth(caption,titleSize)+titleSize*.2f;
                    if(title.maxWidth>0&&raw>title.maxWidth*scale)titleSize*=title.maxWidth*scale/raw;
                    const float x=(box.left+box.right)*.5f-TextWidth(caption,titleSize)*.5f;
                    const auto ink=TextBounds(caption,x,box.bottom-TextHeight(caption,titleSize,.64f),titleSize,.64f);
                    textY-=std::max(0.0f,header.bottom+scale-ink.top);break;
                }
            }
            if(item.id==3631) {
                // Descenders in Spanish/Portuguese/Italian exceed the native
                // text rectangle; position measured ink below the play button.
                const auto ink=TextBounds(text,textX,textY,size,.64f);
                for(size_t owner=0;owner<count;++owner)if(items[owner].id==4387) {
                    const auto button=ElementRect(items[owner],width,height);
                    textY+=std::max(0.0f,button.bottom+3*scale-ink.top);break;
                }
            }
            if(item.id==4426) {
                // CJK digits extend below the Latin cap-height box. Keep the
                // inventory caption within its actual parent hit rectangle.
                const auto bounds=TextBounds(text,textX,textY,size,.64f);
                for(size_t owner=0;owner<count;++owner)if(items[owner].id==item.buttonOwner) {
                    const auto button=ElementRect(items[owner],width,height);
                    textY-=std::max(0.0f,bounds.bottom-button.bottom);break;
                }
            }
            if(text.find(L"{")!=std::wstring::npos||text.compare(0,4,L"str.")==0)
                RecordUi({panel,item.id,4,item.buttonOwner,TextBounds(text,textX,textY,size,.64f),size});
            RecordUi({panel,item.id,2,item.buttonOwner,TextBounds(text,textX,textY,size,.64f),size});
            if(item.background[3]>0) {
                brush->SetColor(D2D1::ColorF(item.background[0],item.background[1],item.background[2],item.background[3]));
                dc->FillRectangle(D2D1::RectF(textX-size*.1f,textY,textX+fieldWidth-size*.1f,textY+fieldHeight),brush.Get());
            }
            Label(text,textX,textY,size,color,.64f);
            continue;
        }
        if(item.kind!=1||color.a<=0)continue;
        if(game.revivePopup&&item.id==4331) {
            // Original radial Image mask: fill origin Top, clockwise. Growing
            // black coverage removes the yellow timeout border behind the popup.
            const float fraction=std::max(0.0f,std::min(1.0f,1-game.reviveRemaining/5));
            if(fraction<=0)continue;
            Microsoft::WRL::ComPtr<ID2D1Factory> factory;dc->GetFactory(&factory);
            Microsoft::WRL::ComPtr<ID2D1PathGeometry> path;
            Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
            if(SUCCEEDED(factory->CreatePathGeometry(&path))&&SUCCEEDED(path->Open(&sink))) {
                const float cx=(rect.left+rect.right)*.5f,cy=(rect.top+rect.bottom)*.5f;
                const float rw=rect.right-rect.left,rh=rect.bottom-rect.top,radius=std::sqrt(rw*rw+rh*rh);
                sink->BeginFigure(D2D1::Point2F(cx,cy),D2D1_FIGURE_BEGIN_FILLED);
                const int steps=std::max(1,int(std::ceil(fraction*64)));
                for(int n=0;n<=steps;++n) {
                    const float angle=-1.5707963268f+6.2831853072f*fraction*n/steps;
                    sink->AddLine(D2D1::Point2F(cx+std::cos(angle)*radius,cy+std::sin(angle)*radius));
                }
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);sink->Close();
                dc->PushAxisAlignedClip(D2D1::RectF(rect.left,rect.top,rect.right,rect.bottom),D2D1_ANTIALIAS_MODE_ALIASED);
                brush->SetColor(D2D1::ColorF(0,0,0));dc->FillGeometry(path.Get(),brush.Get());dc->PopAxisAlignedClip();
            }
            continue;
        }
        if(item.id==4462||item.id==3428||item.id==4303||item.id==3757||item.id==4327||item.id==3649)
            RecordUi({panel,item.id,3,0,rect,0});
        const auto dest=D2D1::RectF(rect.left,rect.top,rect.right,rect.bottom);
        if(!*item.sprite) {brush->SetColor(color);dc->FillRectangle(dest,brush.Get());continue;}
        auto bitmap=Bitmap(item.sprite,color);if(!bitmap)continue;
        const float l=item.border[0],b=item.border[1],r=item.border[2],t=item.border[3];
        if(l+r+b+t==0) {
            dc->DrawBitmap(bitmap.Get(),dest,color.a,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
            continue;
        }
        const auto pixels=bitmap->GetPixelSize();
        const float sx[4]={0,l,float(pixels.width)-r,float(pixels.width)};
        const float sy[4]={0,t,float(pixels.height)-b,float(pixels.height)};
        const float xs=std::min(scale,(rect.right-rect.left)/std::max(1.0f,l+r));
        const float ys=std::min(scale,(rect.bottom-rect.top)/std::max(1.0f,t+b));
        const float dx[4]={rect.left,rect.left+l*xs,rect.right-r*xs,rect.right};
        const float dy[4]={rect.top,rect.top+t*ys,rect.bottom-b*ys,rect.bottom};
        for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col) {
            if(dx[col+1]<=dx[col]||dy[row+1]<=dy[row])continue;
            // Unity permits zero-width UV strips (Pop_up is 4x4, border=2).
            // Direct2D rejects an empty source rectangle: sample that same UV with a tiny extent.
            const float sw=std::max(.001f,sx[col+1]-sx[col]);
            const float sh=std::max(.001f,sy[row+1]-sy[row]);
            dc->DrawBitmap(bitmap.Get(),D2D1::RectF(dx[col],dy[row],dx[col+1],dy[row+1]),color.a,
                D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR,D2D1::RectF(sx[col],sy[row],sx[col]+sw,sy[row]+sh));
        }
    }
}
void GameRenderer::Hud(const GameSession& game,float width,float height,D2D1_COLOR_F activeColor) {
    if(game.arcadeMode)UiPanel(OriginalHud::HudArcade,sizeof(OriginalHud::HudArcade)/sizeof(UiElement),game,width,height,activeColor);
    else UiPanel(OriginalHud::Hud,sizeof(OriginalHud::Hud)/sizeof(*OriginalHud::Hud),game,width,height,activeColor);
    TutorialOverlay(game,width,height);
    if(game.state==State::Paused) {
        if(game.confirmExitPopup)UiPanel(OriginalHud::ConfirmExit,sizeof(OriginalHud::ConfirmExit)/sizeof(UiElement),game,width,height,activeColor);
        else if(game.arcadeMode)UiPanel(OriginalHud::PauseArcade,sizeof(OriginalHud::PauseArcade)/sizeof(UiElement),game,width,height,activeColor);
        else UiPanel(OriginalHud::Pause,sizeof(OriginalHud::Pause)/sizeof(UiElement),game,width,height,activeColor);
    }
    if(game.state==State::Dead) {
        if(game.revivePopup)UiPanel(OriginalHud::Revive,sizeof(OriginalHud::Revive)/sizeof(*OriginalHud::Revive),game,width,height,activeColor);
        else if(!game.reviving&&!game.AwaitingRevive())UiPanel(OriginalHud::Defeat,sizeof(OriginalHud::Defeat)/sizeof(*OriginalHud::Defeat),game,width,height,activeColor);
    }
    if(game.state==State::Complete) {
        const auto items=game.resultShowDots?OriginalHud::Results:OriginalHud::ResultsReplay;
        const auto count=game.resultShowDots?sizeof(OriginalHud::Results)/sizeof(*items):sizeof(OriginalHud::ResultsReplay)/sizeof(*items);
        UiPanel(items,count,game,width,height,activeColor);
        const float scale=UiScale(width,height);
        for(int star=0;star<std::min(3,game.stars);++star) {
            if(!game.ResultPresentation().PanelVisible())continue;
            const float time=game.screenElapsed-.55f-.3f*star;if(time<0)continue;
            const auto frame=std::min(size_t(time*OriginalHud::ResultStarRate),sizeof(OriginalHud::ResultStarFrames)/sizeof(*OriginalHud::ResultStarFrames)-1);
            auto bitmap=Bitmap(OriginalHud::ResultStarFrames[frame],D2D1::ColorF(1,246.0f/255,0));
            const float x=width*.5f+((star-1)*22+game.ResultPresentation().GroupX(ResultsAnimationGroup(4170)))*scale,y=height*.5f-48*scale;
            if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-26*scale,y-26*scale,x+26*scale,y+26*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        }
    }
    EnergyPopup(game,width,height);
}
void GameRenderer::TutorialOverlay(const GameSession& game,float width,float height) {
    if(!game.tutorialMode||game.state!=State::Playing||(game.tutorialPart==0&&game.tutorialTime>=.3f))return;
    D2D1::Matrix3x2F previous;dc->GetTransform(&previous);
    const auto yellow=D2D1::ColorF(1,246.0f/255,0);
    const float fade=game.tutorialPart>0?std::min(1.0f,game.tutorialTime/.3f):std::max(0.0f,1-game.tutorialTime/.3f);
    for(const auto& original:OriginalHud::TutorialMask) {
        auto e=original;
        const float sx=e.constants[2]<0?-1.0f:1.0f,sy=e.constants[3]<0?-1.0f:1.0f;
        e.constants[2]=std::abs(e.constants[2]);e.constants[3]=std::abs(e.constants[3]);e.color[3]=.5f*fade;
        const auto rect=ElementRect(e,width,height);
        dc->SetTransform(D2D1::Matrix3x2F::Scale(sx,sy,D2D1::Point2F((rect.left+rect.right)*.5f,(rect.top+rect.bottom)*.5f))*previous);
        UiPanel(&e,1,game,width,height,yellow);dc->SetTransform(previous);
    }
    if(game.tutorialPart<=0||game.tutorialTime<.6f)return;
    if(game.introductionStage==8) {
        for(int which=0;which<2;++which) {
            const auto* elements=which?OriginalHud::TutorialShield:OriginalHud::TutorialDoubleTap;
            const float duration=which?OriginalTutorial::PointerDuration:OriginalTutorial::DoubleTapDuration;
            const float time=std::fmod(game.tutorialTime-.6f,duration);
            const auto* frames=which?OriginalTutorial::Pointer:OriginalTutorial::DoubleTap;
            const size_t count=which?sizeof(OriginalTutorial::Pointer)/sizeof(*frames):sizeof(OriginalTutorial::DoubleTap)/sizeof(*frames);
            UiElement copy[2]={elements[0],elements[1]};
            for(size_t n=0;n<count;++n)if(frames[n].time<=time)copy[0].sprite=frames[n].sprite;
            copy[1].maxWidth=which?100:140;
            UiPanel(copy,2,game,width,height,yellow);
        }
        return;
    }
    const int hand=4-game.tutorialPart;
    const UiElement* hands[]={OriginalHud::TutorialHand0,OriginalHud::TutorialHand1,OriginalHud::TutorialHand2,OriginalHud::TutorialHand3};
    auto e=*hands[hand];const auto& clip=OriginalTutorial::Clips[hand<2?0:1];
    const float time=std::fmod(game.tutorialTime-.6f,clip.duration);int sprite=0;float opacity=1;
    for(unsigned i=0;i<clip.count;++i)if(clip.keys[i].time<=time) {
        if(clip.keys[i].channel==0)opacity=clip.keys[i].value;
        else sprite=int(clip.keys[i].value);
    }
    e.sprite=clip.sprites[std::max(0,std::min(10,sprite))];e.color[3]=opacity;
    const auto rect=ElementRect(e,width,height);
    if(hand%2)dc->SetTransform(D2D1::Matrix3x2F::Rotation(-90,D2D1::Point2F((rect.left+rect.right)*.5f,(rect.top+rect.bottom)*.5f))*previous);
    UiPanel(&e,1,game,width,height,yellow);dc->SetTransform(previous);
}
void GameRenderer::EnergyPopup(const GameSession& game,float width,float height) {
    if(game.shopPopup&&!game.energyStoreOverlay)Shop(game,width,height);
    if(game.settingsPopup)UiPanel(OriginalHud::Settings,sizeof(OriginalHud::Settings)/sizeof(*OriginalHud::Settings),game,width,height,D2D1::ColorF(1,246.0f/255,0));
    if(game.languagesPopup)UiPanel(OriginalHud::Languages,sizeof(OriginalHud::Languages)/sizeof(*OriginalHud::Languages),game,width,height,D2D1::ColorF(1,246.0f/255,0));
    if(game.energyPopup) {
        const auto yellow=D2D1::ColorF(1,246.0f/255,0);const float scale=UiScale(width,height);
        UiPanel(OriginalHud::Energy,sizeof(OriginalHud::Energy)/sizeof(*OriginalHud::Energy),game,width,height,yellow);
        if(game.energyRefillAge>=0) {
            const auto& effect=OriginalRewardEffects::Clips[3];const unsigned frame=unsigned((game.energyRefillAge+.000001f)*effect.rate);
            if(frame<effect.count) {
                auto bitmap=Bitmap(effect.frames[frame],yellow);const float x=width*.5f,y=height*.5f-45*scale;
                if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-effect.width*.5f*scale,y-effect.height*.5f*scale,x+effect.width*.5f*scale,y+effect.height*.5f*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
            }
        }
    }
    if(game.shopPopup&&game.energyStoreOverlay)Shop(game,width,height);
    if(game.missionsPopup) {
        const auto yellow=D2D1::ColorF(1,246.0f/255,0);
        UiPanel(OriginalHud::Missions,sizeof(OriginalHud::Missions)/sizeof(UiElement),game,width,height,yellow);
        for(int slot=0;slot<3;++slot) {
            std::vector<UiElement> elements;for(const auto& e:OriginalHud::MissionNode)elements.push_back(MissionElement(e,game,slot));
            UiPanel(elements.data(),elements.size(),game,width,height,yellow,100+slot);
            if(game.missionUi.changingSlot==slot&&game.missionUi.changeTime<.2f) {
                elements.clear();for(const auto& e:OriginalHud::MissionNode)elements.push_back(MissionElement(e,game,slot,true));
                UiPanel(elements.data(),elements.size(),game,width,height,yellow,200+slot);
            }
        }
    }
    if(game.rouletteMode)Roulette(game,width,height);
    IntroductionOverlay(game,width,height);
    if(game.levelNoticeActive)LevelNotice(game,width,height);
}
void GameRenderer::LevelNotice(const GameSession& game,float width,float height) {
    const auto yellow=D2D1::ColorF(1,246.0f/255,0);const float scale=UiScale(width,height);
    // NewLevel's ScreenMask precedes the stars; the panel covers their middle.
    UiPanel(OriginalHud::NewLevel,2,game,width,height,yellow);
    for(auto it=game.levelNoticeStars.stars.rbegin();it!=game.levelNoticeStars.stars.rend();++it) {
        const auto& clip=OriginalRewardEffects::Clips[it->kind];
        const unsigned frame=std::min(clip.count-1,unsigned((it->age+.000001f)*clip.rate));
        auto bitmap=Bitmap(clip.frames[frame],yellow);
        const float x=width*.5f+it->x*scale,y=height*.5f-it->y*scale;
        if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-clip.width*.5f*scale,y-clip.height*.5f*scale,x+clip.width*.5f*scale,y+clip.height*.5f*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
    UiPanel(OriginalHud::NewLevel+2,sizeof(OriginalHud::NewLevel)/sizeof(UiElement)-2,game,width,height,yellow);
    if(!game.levelNoticeClosing&&game.levelNoticeTime<.7f) {
        int frame=0;float opacity=1;
        for(const auto& key:OriginalLevelPopup::EagleKeys)if(key.time<=game.levelNoticeTime){if(key.channel==0)opacity=key.value;else frame=int(key.value);}
        auto bitmap=Bitmap(OriginalLevelPopup::EagleFrames[std::max(0,std::min(13,frame))],yellow);
        const float x=width*.5f,y=height*.5f;
        if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-80*scale,y-80*scale,x+80*scale,y+80*scale),opacity,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
}
void GameRenderer::IntroductionOverlay(const GameSession& game,float width,float height) {
    if(!game.IntroductionActive()||game.introductionStage==8||game.state==State::Playing||game.state==State::Paused||game.state==State::Dead)return;
    UiRect rect;if(!IntroductionTarget(game,width,height,rect))return;
    const float scale=UiScale(width,height);
    // Reproduce the native tutorial mask's clear button area. All input still
    // passes through the same action restriction, including keyboard input.
    brush->SetColor(D2D1::ColorF(0,0,0,.6f));
    dc->FillRectangle(D2D1::RectF(0,0,width,std::max(0.0f,rect.top)),brush.Get());
    dc->FillRectangle(D2D1::RectF(0,std::min(height,rect.bottom),width,height),brush.Get());
    dc->FillRectangle(D2D1::RectF(0,rect.top,std::max(0.0f,rect.left),rect.bottom),brush.Get());
    dc->FillRectangle(D2D1::RectF(std::min(width,rect.right),rect.top,width,rect.bottom),brush.Get());
    auto hand=OriginalHud::TutorialShield[0];hand.id=9000;hand.buttonOwner=hand.action=0;
    const float cx=(rect.left+rect.right)*.5f;
    const bool below=rect.bottom+37*scale<height;
    const float cy=below?rect.bottom+20*scale:rect.top-20*scale;
    hand.coefficients[0]=hand.coefficients[1]=0;hand.constants[0]=(cx-width*.5f)/scale;hand.constants[1]=(height*.5f-cy)/scale;
    const float time=std::fmod(game.screenElapsed,OriginalTutorial::PointerDuration);
    for(const auto& frame:OriginalTutorial::Pointer)if(frame.time<=time)hand.sprite=frame.sprite;
    D2D1_MATRIX_3X2_F previous;dc->GetTransform(&previous);
    if(!below)dc->SetTransform(D2D1::Matrix3x2F::Scale(1,-1,D2D1::Point2F(cx,cy))*previous);
    UiPanel(&hand,1,game,width,height,D2D1::ColorF(1,246.0f/255,0));dc->SetTransform(previous);
}
void GameRenderer::Roulette(const GameSession& game,float width,float height) {
    const auto yellow=D2D1::ColorF(1,246.0f/255,0);
    UiPanel(OriginalHud::Roulette,sizeof(OriginalHud::Roulette)/sizeof(UiElement),game,width,height,yellow);
    RewardUnlock(game,width,height);
    if(!game.rouletteUi.WheelVisible()&&game.rouletteMode!=1)return;
    const float scale=UiScale(width,height),cx=width*.5f,cy=height*.5f-game.rouletteUi.WheelY()*scale;
    const auto center=D2D1::Point2F(cx,cy);D2D1_MATRIX_3X2_F previous;dc->GetTransform(&previous);
    const auto* types=OriginalRoulette::Types;const auto* values=OriginalRoulette::Values;
    for(int sector=0;sector<8;++sector) {
        // Preserve each serialized quaternion and horizontal scale. Unity's
        // counterclockwise Z becomes a negative angle in screen coordinates.
        auto color=yellow;
        if(game.rouletteUi.phase==RoulettePresentation::Winning&&sector==game.rouletteSector) {
            float rgba[4];OriginalMissionBlink::Color(game.rouletteUi.time,rgba);
            color=D2D1::ColorF(rgba[0],rgba[1],rgba[2],rgba[3]);
        }
        auto bitmap=Bitmap(L"Fortune_piece",color);
        const float angle=-OriginalRoulette::SectorAngles[sector]+game.rouletteRotation;
        dc->SetTransform(D2D1::Matrix3x2F::Scale(OriginalRoulette::SectorFlip[sector],1,center)*D2D1::Matrix3x2F::Rotation(angle,center)*previous);
        if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(cx,cy-68*scale,cx+48*scale,cy),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        dc->SetTransform(D2D1::Matrix3x2F::Rotation(-OriginalRoulette::ContentAngles[sector]+game.rouletteRotation,center)*previous);
        if(types[sector]==0) {
            const auto text=std::to_wstring(25*values[sector]);const float size=7.5f*scale;
            Label(text,cx-TextWidth(text,size)*.5f,cy-60*scale,size,D2D1::ColorF(0,0,0));
        } else {
            auto icon=Bitmap(types[sector]==1?L"Wheel_prize":L"1_shield",D2D1::ColorF(0,0,0));
            const float side=types[sector]==1?18.0f:12.0f;
            if(icon)dc->DrawBitmap(icon.Get(),D2D1::RectF(cx-side*.5f*scale,cy-60*scale,cx+side*.5f*scale,cy+(side-60)*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
        }
    }
    dc->SetTransform(previous);
    auto hub=Bitmap(L"Middle",yellow);
    if(hub)dc->DrawBitmap(hub.Get(),D2D1::RectF(cx-29*scale,cy-29*scale,cx+29*scale,cy+29*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    auto arrow=Bitmap(L"Arrow",yellow);
    dc->SetTransform(D2D1::Matrix3x2F::Rotation(game.RouletteArrowAngle(),D2D1::Point2F(cx,cy-78*scale))*previous);
    if(arrow)dc->DrawBitmap(arrow.Get(),D2D1::RectF(cx-3.35f*scale,cy-80*scale,cx+3.65f*scale,cy-64*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    dc->SetTransform(previous);
}
void GameRenderer::RewardStars(const GameSession& game,float width,float height) {
    if(game.rouletteMode!=2||!game.rewardEffects.active)return;
    const float scale=UiScale(width,height);
    // AddStarOnPosition uses SetAsFirstSibling: newer stars sit behind older ones.
    for(auto it=game.rewardEffects.stars.rbegin();it!=game.rewardEffects.stars.rend();++it) {
        const auto& star=*it;
        const auto& clip=OriginalRewardEffects::Clips[star.kind];
        const unsigned frame=std::min(clip.count-1,unsigned((star.age+.000001f)*clip.rate));
        auto bitmap=Bitmap(clip.frames[frame],D2D1::ColorF(1,246.0f/255,0));
        const float x=width*.5f+star.x*scale,y=height*.5f-(OriginalRewardEffects::OriginY+star.y)*scale;
        if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-clip.width*.5f*scale,y-clip.height*.5f*scale,x+clip.width*.5f*scale,y+clip.height*.5f*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
    }
}
void GameRenderer::RewardUnlock(const GameSession& game,float width,float height) {
    if(game.rouletteMode!=2)return;
    const int frame=game.rewardEffects.UnlockFrame();if(frame<0)return;
    const auto& clip=OriginalRewardEffects::Clips[3];
    const float scale=UiScale(width,height),x=width*.5f,y=height*.5f-OriginalRewardEffects::UnlockY*scale;
    auto bitmap=Bitmap(clip.frames[frame],D2D1::ColorF(1,246.0f/255,0));
    if(bitmap)dc->DrawBitmap(bitmap.Get(),D2D1::RectF(x-clip.width*.5f*scale,y-clip.height*.5f*scale,x+clip.width*.5f*scale,y+clip.height*.5f*scale),1,D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
}
}
