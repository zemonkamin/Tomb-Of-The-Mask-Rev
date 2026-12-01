#pragma once
#include "Gameplay/GameSession.h"
#include "Rendering/OriginalHud.h"
#include "UI/StageMap.h"
#include "Gameplay/OriginalShield.h"
#include "Gameplay/OriginalPowerups.h"
#include "Gameplay/OriginalRoulette.h"
#include "Rendering/OriginalReviveUI.h"
#include "UI/ShopLayout.h"
#include "UI/MissionLayout.h"
#include "UI/OriginalSettingsGroups.h"
#include "UI/OriginalLanguageGroups.h"
#include "UI/OriginalPauseGroups.h"
#include "UI/OriginalConfirmExitGroups.h"
#include "UI/OriginalEnergyGroups.h"
#include "UI/OriginalStageInfoGroups.h"
#include "UI/OriginalResultsGroups.h"
#include "UI/OriginalDefeatGroups.h"
#include "UI/OriginalShopTabs.h"
#include "UI/OriginalMainShop.h"
#include "UI/OriginalCoinsShop.h"
#include <algorithm>
#include <cmath>
namespace Tomb {
inline float ResultDotsStart(const GameSession& game) {return game.stars>0?.55f+.3f*std::min(3,game.stars):.45f;}
inline bool ResultPrizeVisible(const GameSession& game) {
    return game.resultPrizeEarned&&game.screenElapsed>=ResultDotsStart(game)+1.8f;
}
inline UiElement PresentedElement(const UiElement& source,const GameSession& game,float viewportWidth=0,float viewportHeight=0) {
    auto e=source;bool visible=ElementVisible(e,game.musicMuted,game.soundMuted);
    if(!game.tutorialsEnabled&&e.action==int(UiAction::Tutorial)){e.action=int(UiAction::Block);e.color[3]*=.35f;}
    if(e.condition==5)visible=ResultPrizeVisible(game)&&game.stage%3!=0;
    if(e.condition==6)visible=ResultPrizeVisible(game)&&game.stage%3==0;
    if(e.condition==7)visible=!ResultPrizeVisible(game);
    if(e.condition==8)visible=game.energy.count<game.energy.maximum;
    if(e.condition==9)visible=game.energy.count>=game.energy.maximum;
    if(e.condition==10)visible=game.PowerupBar(0)>=0;
    if(e.condition==11)visible=game.PowerupBar(1)>=0;
    if(e.condition==12)visible=game.missions.ReadyCount()>0;
    if(!visible){e.kind=-1;e.action=0;return e;}
    if(game.shopPopup) {
        if(game.coinsShopPopup) {
            const auto& popup=game.coinsShopUi;
            if(viewportHeight>0&&viewportWidth/UiScale(viewportWidth,viewportHeight)>230&&(e.id==4363||e.id==3823)){e.coefficients[0]=0;e.constants[0]+=115;}
            if(popup.PanelVisible()&&popup.CoinsY()<7&&OriginalCoinsShop::BehindCounter(e.id)){e.kind=-1;e.action=0;return e;}
            if(e.id==4297){e.color[3]=popup.MaskOpacity();if(!popup.Ready())e.action=int(UiAction::Block);}
            if(e.id==3527){e.constants[2]=popup.Width(e.constants[2]);e.constants[3]=popup.Height(e.constants[3]);}
            if(OriginalCoinsShop::Header(e.id))e.constants[0]+=popup.HeaderX();
            if(OriginalCoinsShop::Coins(e.id))e.constants[1]+=popup.CoinsY()+12;
            if(e.id==4487)e.color[3]=popup.ContentMaskOpacity();
            if(e.id==4389&&!popup.ContentVisible()){e.kind=-1;e.action=0;return e;}
            if((e.id==3527||OriginalCoinsShop::Header(e.id)||OriginalCoinsShop::Coins(e.id))&&!popup.PanelVisible()) {e.kind=-1;e.action=0;return e;}
            if(e.id==4487&&!popup.ContentMaskVisible()){e.kind=-1;e.action=0;return e;}
            if(e.action&&!popup.Ready())e.action=int(UiAction::Block);
        }
        if(e.id==3771)e.color[3]=.6f*std::min(1.0f,game.shopMaskTime/.3f);
        const int embeddedTab=game.shopEmbedded?OriginalMainShop::TabsIndex(e.id):-1;
        const int tab=embeddedTab>=0?embeddedTab:OriginalShopTabs::Index(e.id);
        if(tab>=0) {
            const bool selected=game.shopTab==tab;
            if(tab==2&&e.action==int(UiAction::CoinPurchases))e.action=int(UiAction::ShopCoins);
            if(e.id==(embeddedTab>=0?OriginalMainShop::TabsLines[tab]:OriginalShopTabs::Lines[tab])&&selected){e.kind=-1;e.action=0;return e;}
            if(e.id==(embeddedTab>=0?OriginalMainShop::TabsButtons[tab]:OriginalShopTabs::Buttons[tab])) {
                e.sprite=selected?OriginalShopTabs::Selected:OriginalShopTabs::Normal;
                const auto border=selected?OriginalShopTabs::SelectedBorder:OriginalShopTabs::NormalBorder;
                for(int i=0;i<4;++i)e.border[i]=border[i];
            }
            if(selected&&(embeddedTab>=0?OriginalMainShop::TabsContent(e.id):OriginalShopTabs::Content(e.id)))e.constants[1]+=OriginalShopTabs::SelectedContentY;
            if(selected&&e.action)e.action=int(UiAction::Block);
        }
        if(game.shopEmbedded&&OriginalMainShop::Offer(e.id)&&!game.CanClaimProduct(8)){e.kind=-1;e.action=0;return e;}
        if(game.shopEmbedded&&game.freePurchases) {
            if(e.id==3977||e.id==3700||e.id==4244||e.id==3633){e.kind=-1;e.action=0;return e;}
            if(e.id==4393){e.text=L"str.free";e.constants[0]+=28;e.constants[2]=60;e.maxWidth=60;}
            if(e.id==4510)e.maxWidth=48;
        }
    }
    const int footer=(game.state==State::StageMap||game.state==State::ArcadeMenu)?OriginalMainShop::FooterIndex(e.id):-1;
    if(footer>=0) {
        const int selected=game.shopPopup&&game.shopEmbedded?0:game.state==State::StageMap?1:2;
        if(e.id==OriginalMainShop::FooterButtons[footer]) {
            e.sprite=footer==selected?OriginalShopTabs::Selected:OriginalShopTabs::Normal;
            const auto border=footer==selected?OriginalShopTabs::SelectedBorder:OriginalShopTabs::NormalBorder;
            for(int i=0;i<4;++i)e.border[i]=border[i];
        }
        if(footer==selected) {
            if(OriginalMainShop::FooterContent(e.id))e.constants[1]+=OriginalShopTabs::SelectedContentY;
            if(e.action)e.action=int(UiAction::Block);
        }
    }
    if(game.ResultScreenVisible()) {
        const bool complete=game.state==State::Complete;
        const auto ui=game.ResultPresentation();
        const int group=complete?ResultsAnimationGroup(e.id):DefeatAnimationGroup(e.id);
        if(e.id==(complete?4279:4407)){e.color[3]=ui.MaskOpacity();if(!game.ResultInputReady())e.action=int(UiAction::Block);}
        if(e.id==(complete?3952:3817)){e.constants[2]=ui.Width(e.constants[2]);e.constants[3]=ui.Height(e.constants[3]);}
        if(group>=0)e.constants[0]+=ui.GroupX(group);
        if((group>=0||e.id==(complete?3952:3817))&&!ui.PanelVisible()){e.kind=-1;e.action=0;return e;}
        if(group>=0&&e.action&&!game.ResultInputReady())e.action=int(UiAction::Block);
    }
    if(game.energyPopup||game.stageInfoPopup) {
        const bool energy=game.energyPopup&&EnergyAnimationGroup(e.id)>=0;
        const int group=energy?EnergyAnimationGroup(e.id):game.stageInfoPopup?StageInfoAnimationGroup(e.id):-1;
        const auto& ui=energy?game.energyUi:game.stageInfoUi;
        if(e.id==3640){e.color[3]=game.energyUi.MaskOpacity();if(!game.energyUi.Ready())e.action=int(UiAction::Block);}
        if(e.id==3475){e.color[3]=game.stageInfoUi.MaskOpacity();if(!game.stageInfoUi.Ready())e.action=int(UiAction::Block);}
        if(e.id==3487){e.constants[2]=game.energyUi.Width(e.constants[2]);e.constants[3]=game.energyUi.Height(e.constants[3]);}
        if(e.id==4301){e.constants[2]=game.stageInfoUi.Width(e.constants[2]);e.constants[3]=game.stageInfoUi.Height(e.constants[3]);}
        if(group>=0)e.constants[0]+=ui.GroupX(group);
        if((group>=0&&!ui.PanelVisible())||(e.id==3487&&!game.energyUi.PanelVisible())||(e.id==4301&&!game.stageInfoUi.PanelVisible())){e.kind=-1;e.action=0;return e;}
        if(group>=0&&e.action&&!ui.Ready())e.action=int(UiAction::Block);
    }
    if(game.state==State::Paused) {
        const bool confirm=game.confirmExitPopup;
        const auto& ui=confirm?game.confirmExitUi:game.pauseUi;
        const int group=confirm?ConfirmExitAnimationGroup(e.id):PauseAnimationGroup(e.id);
        if(e.id==(confirm?4252:3958)){e.color[3]=ui.MaskOpacity();if(!ui.Ready())e.action=int(UiAction::Block);}
        if(e.id==(confirm?4441:4263)){e.constants[2]=ui.Width(e.constants[2]);e.constants[3]=ui.Height(e.constants[3]);}
        if(group>=0)e.constants[0]+=ui.GroupX(group);
        if((group>=0||e.id==(confirm?4441:4263))&&!ui.PanelVisible()){e.kind=-1;e.action=0;return e;}
        if(group>=0&&e.action&&!ui.Ready())e.action=int(UiAction::Block);
    }
    if(game.languagesPopup) {
        const int group=LanguageAnimationGroup(e.id==3709?OriginalHud::LanguageButtonIds[game.selectedLanguage<10?game.selectedLanguage:0]:e.id);
        if(e.id==3445){e.color[3]=game.languageUi.MaskOpacity();if(!game.languageUi.Ready())e.action=int(UiAction::Block);}
        if(e.id==3674){e.constants[2]=game.languageUi.Width(e.constants[2]);e.constants[3]=game.languageUi.Height(e.constants[3]);}
        if(group>=0)e.constants[0]+=game.languageUi.GroupX(group);
        if((group>=0||e.id==3674)&&!game.languageUi.PanelVisible()){e.kind=-1;e.action=0;return e;}
        if(group>=0&&e.action&&!game.languageUi.Ready())e.action=int(UiAction::Block);
    }
    if(game.settingsPopup) {
        const int group=SettingsAnimationGroup(e.id);
        if(e.id==4145){e.color[3]=game.settingsUi.MaskOpacity();if(!game.settingsUi.Ready())e.action=int(UiAction::Block);}
        if(e.id==3828){e.constants[2]=game.settingsUi.Width(e.constants[2]);e.constants[3]=game.settingsUi.Height(e.constants[3]);}
        if(group>=0)e.constants[0]+=game.settingsUi.GroupX(group);
        if((group>=0||e.id==3828)&&!game.settingsUi.PanelVisible()){e.kind=-1;e.action=0;return e;}
        if(group>=0&&e.action&&!game.settingsUi.Ready())e.action=int(UiAction::Block);
    }
    if(game.missionsPopup) {
        if(e.id==4043){e.color[3]=game.missionUi.MaskOpacity();if(!game.missionUi.Ready())e.action=int(UiAction::Block);}
        if(e.id==3516){e.constants[2]=game.missionUi.Width();e.constants[3]=game.missionUi.Height();}
        const bool right=e.id==3983||e.id==4727||e.id==4542||e.id==4792||e.id==3480;
        const bool left=e.id==3875||e.id==3836;
        if(right||left)e.constants[0]+=game.missionUi.GroupX(right);
        if((right||left||e.id==3516)&&!game.missionUi.PanelVisible()){e.kind=-1;e.action=0;return e;}
        if((right||left)&&e.action&&!game.missionUi.Ready())e.action=int(UiAction::Block);
    }
    if(game.levelNoticeActive) {
        const float time=game.levelNoticeTime;const bool closing=game.levelNoticeClosing;
        if(e.id==3739){e.color[3]=.6f*(closing?1-RoulettePresentation::Unit(time/.3f):RoulettePresentation::Unit(time/.3f));e.action=game.LevelNoticeReady()?int(UiAction::CloseLevelNotice):int(UiAction::Block);}
        const bool panel=e.id==3627||e.id==4162||e.id==3738||e.id==3938||e.id==3625||e.id==4322||e.id==4016||e.id==3913||e.id==3864||e.id==3509||e.id==3899;
        if(panel&&!closing&&time<.8f){e.kind=-1;e.action=0;return e;}
        if(e.id==3627) {
            const float t=time-.9f;
            e.constants[2]=closing?(time<.1f?RoulettePresentation::Linear(114,108,time/.1f):RoulettePresentation::Linear(108,300,(time-.1f)/.16f)):
                t<0?300:t<.06f?RoulettePresentation::Linear(300,108,t/.06f):RoulettePresentation::Linear(108,114,(t-.06f)/.03f);
            e.constants[3]=closing?(time<.1f?RoulettePresentation::Linear(160,168,time/.1f):RoulettePresentation::Linear(168,2,(time-.1f)/.16f)):
                t<0?2:t<.06f?RoulettePresentation::Linear(2,168,t/.06f):RoulettePresentation::Linear(168,160,(t-.06f)/.03f);
        } else if(panel) {
            const bool left=e.id==4162||e.id==3738||e.id==3938||e.id==3625||e.id==4322||e.id==4016;
            const float move=closing?200*RoulettePresentation::Unit(time/.2f):
                time<.96f?200:time<1.02f?RoulettePresentation::Linear(200,-6,(time-.96f)/.06f):RoulettePresentation::In(-6,0,(time-1.02f)/.03f);
            e.constants[0]+=(left?-1:1)*move;
            if(e.id==3899){e.text=game.LevelNoticeUnlocksMask()?L"str.scoreMultXMask":L"str.scoreMultX";e.maxWidth=104;}
            if(e.action&&!game.LevelNoticeReady())e.action=int(UiAction::Block);
        }
    }
    if(game.rouletteMode) {
        const bool prize=game.rouletteMode==2&&game.rouletteUi.PrizeVisible();
        if(e.id==3508)e.color[3]=game.rouletteUi.MaskOpacity();
        if(e.id==4092||e.buttonOwner==4092) {
            if(!game.CanDoubleChestReward()||e.id==4403){e.kind=-1;e.action=0;return e;}
            if(e.id==4304){e.text=L"str.free";e.constants[0]=0;e.constants[2]=84;e.maxWidth=84;e.pivot[0]=.5f;}
        }
        if((e.id==4232||e.id==3466||e.id==3742||e.id==3867||e.id==4122||e.id==3489||e.id==4618||e.id==4132||e.id==3792||e.id==4133||e.id==4581)&&!prize){e.kind=-1;e.action=0;return e;}
        if(e.id==4618||(e.id==3489&&!game.rouletteUi.BoxVisible())){e.kind=-1;e.action=0;return e;}
        if((e.id==3867||e.id==4122||e.id==3792)&&!game.rouletteUi.ContentVisible()){e.kind=-1;e.action=0;return e;}
        if(e.id==3867&&game.rouletteRewardType!=0){e.kind=-1;return e;}
        if(e.id==4232){
            e.constants[1]=35;e.constants[2]=game.rouletteUi.BackgroundWidth();e.constants[3]=game.rouletteUi.BackgroundHeight();e.sprite=L"Pop_up_new_level";
            // Sprite 429 replaces Pop_up at runtime and supplies different slicing.
            e.border[0]=e.border[2]=0;e.border[1]=30;e.border[3]=2;
        }
        if(e.id==3792){e.constants[1]=4;e.maxWidth=100;}
        if(e.id==4122) {
            if(game.rouletteRewardType==0){e.kind=-1;return e;}
            // UIMaskController.set_maskIndex starts at the last idle sprite;
            // Update increments to sprite zero on the first 0.1s timeout.
            const int frame=(int((game.roulettePrizeElapsed+.000001f)*10)+5)%6;
            e.sprite=game.rouletteRewardType==3?(game.rouletteRewardValue>=3?L"3_shields":game.rouletteRewardValue==2?L"2_shields":L"1_shield"):
                game.rouletteRewardType==2?L"Energy":OriginalMasks::Catalog[std::max(0,std::min(15,game.rouletteRewardValue))].idle[frame];
            // Image.SetNativeSize under the original 2x ImagePrize parent.
            if(game.rouletteRewardType==3) {
                const auto* size=OriginalRoulette::ShieldSizes[std::max(0,std::min(2,game.rouletteRewardValue-1))];
                e.constants[2]=size[0];e.constants[3]=size[1];
            } else if(game.rouletteRewardType==2) {
                e.constants[2]=OriginalRoulette::EnergySize[0];e.constants[3]=OriginalRoulette::EnergySize[1];
            } else e.constants[2]=e.constants[3]=OriginalRoulette::MaskSize;
        }
        if(e.id==3867||e.id==4122) {
            const float scale=game.rouletteUi.ContentScale();e.constants[2]*=scale;e.constants[3]*=scale;e.font*=scale;
        }
        if(e.id==3489){e.constants[2]*=game.rouletteUi.BoxScale();e.constants[3]*=game.rouletteUi.BoxScale();}
        if(e.id==3466||e.id==3742||e.id==4132||e.id==3792||e.id==4092||e.buttonOwner==4092)
            e.constants[0]+=game.rouletteUi.RowX(e.id!=4092&&e.buttonOwner!=4092);
        if(e.id==3867||e.id==4122||e.id==3489||e.id==4133||e.buttonOwner==4133)e.constants[0]+=game.rouletteUi.RowX(false);
        if(e.action&& !game.RouletteInputReady())e.action=int(UiAction::Block);
    }
    if(game.IntroductionActive()) {
        if(e.id==4015||e.buttonOwner==4015){e.kind=-1;e.action=0;return e;}
    }
    if(e.id==4676)e.action=game.CanOpenResultChest()?int(UiAction::OpenRewardChest):int(UiAction::Block);
    if(e.id==4670&&(game.freePurchases||game.IntroductionActive()))e.text=game.resultChestOpened?L"str.btn.opened":L"str.free";
    if(e.id==3983)e.maxWidth=90;
    if(e.id==3463) {
        const float old=e.constants[2];e.constants[2]*=game.PlayerLevelProgress();e.constants[0]+=(e.constants[2]-old)*.5f;
    }
    if(e.id==3870)e.maxWidth=24;
    if(e.id==3988){e.font*=.5f;e.maxWidth*=.5f;}
    if(game.revivePopup) {
        if(e.id==4439) {
            const float time=std::fmod(std::max(0.0f,5-game.reviveRemaining),OriginalReviveUI::Duration);
            for(const auto& frame:OriginalReviveUI::Idle)if(frame.time<=time)e.sprite=frame.sprite;
        }
        if(e.id==3645)e.text=L"str.revive";
        if(e.id==4790) {
            e.text=game.freePurchases?L"str.free":L"200";
            e.coefficients[0]=0;e.constants[0]=0;e.constants[2]=80;e.pivot[0]=.5f;e.maxWidth=80;
        }
        if(e.id==4642)e.text=game.RevivesLeft()==3?L"3":game.RevivesLeft()==2?L"2":L"1";
        if(e.action==int(UiAction::Revive)&&(!game.CanRevive()||game.coins<game.ReviveCost()))e.action=int(UiAction::Block);
    }
    if(e.id==4364) {
        const float time=std::max(0.0f,std::min(1.0f,game.screenElapsed-ResultDotsStart(game)));
        const float collected=game.dotsTotal>0?float(game.dotsCollected)/game.dotsTotal:1;
        const float width=e.constants[2];e.constants[2]*=1-collected*time;
        e.constants[0]+=(width-e.constants[2])*.5f;
    }
    if(e.id==3996)e.sprite=OriginalHud::PrizeSprites[game.stage%3==0?2:1];
    if(e.action==int(UiAction::RefillEnergy)&&game.energy.count>=game.energy.maximum)
        e.action=int(UiAction::Block);
    if(e.action==int(UiAction::BuyShield)&&(game.shields>=10||game.coins<game.ShieldCost()))e.action=int(UiAction::Block);
    if(e.action==int(UiAction::Shield)&&(game.shieldRemaining>0||game.shieldCooldown>0))e.action=int(UiAction::Block);
    if(e.id==3708||e.id==4293){e.color[0]=e.color[1]=e.color[2]=0;e.color[3]=1;}
    if(e.id==3560||e.id==3554){e.kind=-1;e.action=0;}
    if(e.id==4327||e.id==3649) {
        const int kind=game.PowerupBar(e.id==4327?0:1);
        if(kind>=0)e.sprite=OriginalPowerups::Icons[kind];
    }
    if(e.id==4156||e.id==4032) {
        const float fraction=game.PowerupFraction(game.PowerupBar(e.id==4156?0:1));
        // Left-anchored filled Image: preserve the left edge as width changes.
        for(int i=0;i<2;++i) {
            float* values=i==0?e.coefficients:e.constants;
            const float old=values[2];values[2]*=fraction;values[0]+=(values[2]-old)*.5f;
        }
    }
    const int stageStar=e.id==3895?0:e.id==3713?1:e.id==3866?2:-1;
    if(stageStar>=0)e.sprite=OriginalHud::StageStars[game.progress.Stars(game.selectedStage)>stageStar?1:0];
    if(game.state==State::StageMap&&(e.id==3454||e.id==3651||e.id==3818||e.id==4021||e.id==4094||
       e.id==3431||e.id==4282||e.id==4102||e.id==4066))
        e.constants[0]=EnergyElementLeft(e.id,game)+(.5f-e.pivot[0])*e.constants[2];
    if(e.id==3709) {
        e.action=0;e.buttonOwner=0;
        const UiElement* original=nullptr;const UiElement* selected=nullptr;
        for(const auto& option:OriginalHud::Languages){
            if(option.id==3741)original=&option;
            if(option.id==OriginalHud::LanguageButtonIds[game.selectedLanguage<10?game.selectedLanguage:0])selected=&option;
        }
        if(original&&selected)for(int i=0;i<2;++i){
            e.constants[i]+=selected->constants[i]-original->constants[i];
            e.coefficients[i]+=selected->coefficients[i]-original->coefficients[i];
        }
    }
    return e;
}
template<size_t N> UiAction HitGameUi(const UiElement (&items)[N],const GameSession& game,float x,float y,float w,float h,UiAction fallback=UiAction::Block) {
    for(size_t i=N;i>0;--i) {
        const auto item=PresentedElement(items[i-1],game,w,h);
        if(item.action&&ElementRect(item,w,h).Contains(x,y))return static_cast<UiAction>(item.action);
    }
    return fallback;
}
inline UiAction RawGameUiAction(const GameSession& game,float x,float y,float width,float height) {
    if(width<=0||height<=0)return UiAction::None;
    if(game.levelNoticeActive)return game.LevelNoticeReady()?HitGameUi(OriginalHud::NewLevel,game,x,y,width,height):UiAction::Block;
    if(game.rouletteMode==1)return UiAction::Block;
    if(game.rouletteMode==2)return game.RouletteInputReady()?HitGameUi(OriginalHud::Roulette,game,x,y,width,height):UiAction::Block;
    if(game.reviving||game.AwaitingRevive())return UiAction::Block;
    if(game.revivePopup)return HitGameUi(OriginalHud::Revive,game,x,y,width,height);
    if(game.missionsPopup)return game.missionUi.Ready()?HitMissions(game,x,y,width,height):UiAction::Block;
    if(game.energyPopup&&!game.energyStoreOverlay)return game.energyUi.Ready()?HitGameUi(OriginalHud::Energy,game,x,y,width,height):UiAction::Block;
    if(game.languagesPopup)return game.languageUi.Ready()?HitGameUi(OriginalHud::Languages,game,x,y,width,height):UiAction::Block;
    if(game.settingsPopup)return game.settingsUi.Ready()?HitGameUi(OriginalHud::Settings,game,x,y,width,height):UiAction::Block;
    if(game.shopPopup){
        if(game.coinsShopPopup&&!game.coinsShopUi.Ready())return UiAction::Block;
        const auto navigation=game.shopEmbedded?HitGameUi(OriginalHud::MainShop,game,x,y,width,height):UiAction::Block;
        if(navigation==UiAction::OpenMap||navigation==UiAction::OpenArcade)return navigation;
        const int product=HitShopProduct(game,x,y,width,height);
        if(product>=0)return game.CanClaimProduct(product)?static_cast<UiAction>(5000+product):UiAction::Block;
        const int powerup=HitShopPowerup(game,x,y,width,height);
        if(powerup>=0) {
            const int cost=powerup==0?(game.shields<10?game.ShieldCost():-1):game.PowerupCost(powerup);
            return cost>=0&&game.coins>=cost?static_cast<UiAction>(4000+powerup):UiAction::Block;
        }
        const int mask=HitShopMask(game,x,y,width,height);
        if(mask>=0){
            const bool enabled=game.CanSelectMask(mask);
            return enabled?static_cast<UiAction>(3000+mask):UiAction::Block;
        }
        return game.coinsShopPopup?HitGameUi(OriginalHud::CoinsShop,game,x,y,width,height):game.shopEmbedded?HitGameUi(OriginalHud::MainShop,game,x,y,width,height):HitGameUi(OriginalHud::Shop,game,x,y,width,height);
    }
    if(game.stageInfoPopup) {
        if(!game.stageInfoUi.Ready())return UiAction::Block;
        if(game.progress.PrizeClaimed(game.selectedStage))return HitGameUi(OriginalHud::StageInfoClaimed,game,x,y,width,height);
        return HitGameUi(OriginalHud::StageInfo,game,x,y,width,height);
    }
    if(game.state==State::StageMap) {
        const int stage=HitStageMap(game,x,y,width,height);
        if(stage)return static_cast<UiAction>(1000+stage);
        return HitGameUi(OriginalHud::StageMap,game,x,y,width,height);
    }
    if(game.state==State::ArcadeMenu)return HitGameUi(OriginalHud::ArcadeMenu,game,x,y,width,height);
    if(game.state==State::Complete) {
        if(!game.ResultInputReady())return UiAction::Block;
        if(!game.resultShowDots)return HitGameUi(OriginalHud::ResultsReplay,game,x,y,width,height);
        return HitGameUi(OriginalHud::Results,game,x,y,width,height);
    }
    if(game.state==State::Dead) {
        if(!game.ResultInputReady())return UiAction::Block;
        return HitGameUi(OriginalHud::Defeat,game,x,y,width,height);
    }
    if(game.state==State::Paused) {
        if(game.confirmExitPopup)return game.confirmExitUi.Ready()?HitGameUi(OriginalHud::ConfirmExit,game,x,y,width,height):UiAction::Block;
        if(!game.pauseUi.Ready())return UiAction::Block;
        return game.arcadeMode?HitGameUi(OriginalHud::PauseArcade,game,x,y,width,height):HitGameUi(OriginalHud::Pause,game,x,y,width,height);
    }
    if(game.state==State::Playing) {
        if(game.arcadeMode)return HitGameUi(OriginalHud::HudArcade,game,x,y,width,height,UiAction::None);
        return HitGameUi(OriginalHud::Hud,game,x,y,width,height,UiAction::None);
    }
    return UiAction::None;
}
inline UiAction GameUiAction(const GameSession& game,float x,float y,float width,float height) {
    const auto action=RawGameUiAction(game,x,y,width,height);
    return game.IntroductionAllows(int(action))?action:UiAction::Block;
}
}
