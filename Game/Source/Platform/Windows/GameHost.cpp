#include "Platform/Windows/pch.h"
#include "Platform/Windows/GameHost.h"
#include "Platform/Windows/Common/DirectXHelper.h"
#include "UI/GameUi.h"
#include "UI/Localization.h"
#include "Core/PortOptions.h"
#include <fstream>
#include <cmath>
#include <algorithm>
#include <ctime>
using namespace TombOfTheMask;
using Microsoft::WRL::ComPtr;
GameHost::GameHost(const std::shared_ptr<DX::DeviceResources>& r):device(r) {
    session.tutorialsEnabled=Tomb::PortOptions::TutorialsEnabled;
    uiDispatcher=Windows::UI::Core::CoreWindow::GetForCurrentThread()->Dispatcher;
    session.EnableFreePurchases();
    device->RegisterDeviceNotify(this);
    content=std::wstring(Windows::ApplicationModel::Package::Current->InstalledLocation->Path->Data())+L"\\Content";
    auto settings=Windows::Storage::ApplicationData::Current->LocalSettings->Values;
    if(settings->HasKey(L"ProgressV1"))settings=safe_cast<Windows::Foundation::Collections::IPropertySet^>(settings->Lookup(L"ProgressV1"));
    if(settings->HasKey(L"Stage"))unlocked=std::max(1,std::min(200,(int)safe_cast<Platform::IBox<int>^>(settings->Lookup(L"Stage"))->Value));
    bool restoredStory=false;
    if(settings->HasKey(L"totm_kstst"))
        restoredStory=session.progress.Restore(safe_cast<Platform::String^>(settings->Lookup(L"totm_kstst"))->Data());
    if(!restoredStory)session.progress.ImportUnlocked(unlocked);
    unlocked=session.progress.LastUnlocked();
    if(settings->HasKey(L"Coins"))session.coins=safe_cast<Platform::IBox<int>^>(settings->Lookup(L"Coins"))->Value;
    if(settings->HasKey(L"Shields"))session.shields=safe_cast<Platform::IBox<int>^>(settings->Lookup(L"Shields"))->Value;
    if(settings->HasKey(L"BestArcadeScore"))session.bestArcadeScore=std::max(0,safe_cast<Platform::IBox<int>^>(settings->Lookup(L"BestArcadeScore"))->Value);
    if(settings->HasKey(L"MaxArcadeZone"))session.maxArcadeZone=std::max(1,safe_cast<Platform::IBox<int>^>(settings->Lookup(L"MaxArcadeZone"))->Value);
    if(settings->HasKey(L"PurchasedMasks"))session.purchasedMasks=(safe_cast<Platform::IBox<unsigned>^>(settings->Lookup(L"PurchasedMasks"))->Value&0xffffU)|1;
    if(settings->HasKey(L"ActiveMask"))session.activeMask=safe_cast<Platform::IBox<int>^>(settings->Lookup(L"ActiveMask"))->Value;
    if(!session.MaskPurchased(session.activeMask))session.activeMask=0;
    for(int kind=1;kind<=4;++kind) {
        const auto key=ref new Platform::String((L"PowerupLevel"+std::to_wstring(kind)).c_str());
        if(settings->HasKey(key))session.powerupLevels[kind-1]=std::max(1,std::min(10,safe_cast<Platform::IBox<int>^>(settings->Lookup(key))->Value));
    }
    if(settings->HasKey(L"AllScore"))session.allScore=std::max(0LL,safe_cast<Platform::IBox<long long>^>(settings->Lookup(L"AllScore"))->Value);
    if(settings->HasKey(L"LevelNoticesV1")) {
        if(!session.RestoreLevelNotices(safe_cast<Platform::String^>(settings->Lookup(L"LevelNoticesV1"))->Data()))session.acknowledgedLevel=session.PlayerLevel();
    } else session.acknowledgedLevel=session.PlayerLevel();
    if(settings->HasKey(L"Energy"))session.energy.count=std::max(0,safe_cast<Platform::IBox<int>^>(settings->Lookup(L"Energy"))->Value);
    if(settings->HasKey(L"EnergyTimestamp"))session.energy.timestamp=safe_cast<Platform::IBox<long long>^>(settings->Lookup(L"EnergyTimestamp"))->Value;
    session.energy.AdvanceTo(std::time(nullptr));
    if(settings->HasKey(L"LocalPurchasesV1"))session.RestorePurchases(safe_cast<Platform::String^>(settings->Lookup(L"LocalPurchasesV1"))->Data());
    if(settings->HasKey(L"LocalMissionsV1"))session.missions.Restore(safe_cast<Platform::String^>(settings->Lookup(L"LocalMissionsV1"))->Data());
    if(settings->HasKey(L"IntroductionV1")) {
        if(!session.RestoreIntroduction(safe_cast<Platform::String^>(settings->Lookup(L"IntroductionV1"))->Data()))session.introductionStage=13;
    } else firstIntroduction=session.tutorialsEnabled&&!settings->HasKey(L"Stage")&&!settings->HasKey(L"totm_kstst");
    session.ApplyDailyPremium(session.energy.now);
    if(!session.energy.unlimited&&settings->HasKey(L"EnergyRefundPending")&&safe_cast<Platform::IBox<bool>^>(settings->Lookup(L"EnergyRefundPending"))->Value)
        session.energy.SetCount(session.energy.count+1);
    if(settings->HasKey(L"MusicMuted"))session.musicMuted=safe_cast<Platform::IBox<bool>^>(settings->Lookup(L"MusicMuted"))->Value;
    if(settings->HasKey(L"SoundMuted"))session.soundMuted=safe_cast<Platform::IBox<bool>^>(settings->Lookup(L"SoundMuted"))->Value;
    savedMusic=session.musicMuted;savedSound=session.soundMuted;
    session.stage=unlocked;
    const auto languages=Windows::System::UserProfile::GlobalizationPreferences::Languages;
    if(languages->Size>0)session.language=languages->GetAt(0)->Data();
    if(settings->HasKey(L"Language")) {
        const std::wstring chosen=safe_cast<Platform::String^>(settings->Lookup(L"Language"))->Data();
        if(!chosen.empty()){session.language=Tomb::LanguageCode(Tomb::LanguageIndex(chosen));session.languageOverride=true;}
    }
    savedLanguage=session.languageOverride?session.language:L"";
    session.ResumeIntroduction(content);
    audio.reset(new Tomb::GameAudio());
    OnDeviceRestored();
}
GameHost::~GameHost(){StopRenderLoop();device->RegisterDeviceNotify(nullptr);}
void GameHost::ClosePlatformUi() {
    platformUiClosed=true;
    if(shareManager){shareManager->DataRequested-=shareToken;shareManager=nullptr;}
    scoreDialogOperation=nullptr;
}
void GameHost::OnDeviceLost(){renderer.Release();}
void GameHost::OnDeviceRestored() {
    renderer.Initialize(device->GetD2DDeviceContext(),device->GetDWriteFactory(),
                        device->GetWicImagingFactory(),content);
}
void GameHost::SaveProgress(){
    unlocked=session.progress.LastUnlocked();
    const auto story=session.progress.Serialize();
    const auto language=session.languageOverride?session.language:std::wstring();
    const auto purchases=session.SerializePurchases();
    const auto missions=session.missions.Serialize();
    const auto introduction=session.SerializeIntroduction();
    const auto levelNotices=session.SerializeLevelNotices();
    const bool refund=session.attemptReserved&&(!session.gameplayActive||session.state==Tomb::State::Complete);
    if(savedStage==unlocked&&savedCoins==session.coins&&savedShields==session.shields&&savedStory==story&&
       savedMusic==session.musicMuted&&savedSound==session.soundMuted&&savedEnergy==session.energy.count&&
       savedEnergyTimestamp==session.energy.timestamp&&savedEnergyRefund==refund&&savedLanguage==language&&
       savedPurchasedMasks==session.purchasedMasks&&savedMask==session.activeMask&&savedAllScore==session.allScore&&savedPowerupLevels==session.powerupLevels&&savedBestArcadeScore==session.bestArcadeScore&&savedPurchases==purchases&&savedMaxArcadeZone==session.maxArcadeZone&&savedMissions==missions&&savedIntroduction==introduction&&savedLevelNotices==levelNotices)return;
    // One composite write keeps the prize marker and awarded inventory in the same snapshot.
    auto snapshot=ref new Windows::Storage::ApplicationDataCompositeValue();
    snapshot->Insert(L"Stage",unlocked);snapshot->Insert(L"Coins",session.coins);
    snapshot->Insert(L"Shields",session.shields);snapshot->Insert(L"totm_kstst",ref new Platform::String(story.c_str()));
    snapshot->Insert(L"MusicMuted",session.musicMuted);snapshot->Insert(L"SoundMuted",session.soundMuted);
    snapshot->Insert(L"Energy",session.energy.count);snapshot->Insert(L"EnergyTimestamp",session.energy.timestamp);
    snapshot->Insert(L"EnergyRefundPending",refund);
    snapshot->Insert(L"Language",ref new Platform::String(language.c_str()));
    snapshot->Insert(L"PurchasedMasks",session.purchasedMasks);snapshot->Insert(L"ActiveMask",session.activeMask);
    snapshot->Insert(L"AllScore",session.allScore);
    snapshot->Insert(L"LevelNoticesV1",ref new Platform::String(levelNotices.c_str()));savedLevelNotices=levelNotices;
    snapshot->Insert(L"LocalPurchasesV1",ref new Platform::String(purchases.c_str()));savedPurchases=purchases;
    snapshot->Insert(L"LocalMissionsV1",ref new Platform::String(missions.c_str()));savedMissions=missions;
    snapshot->Insert(L"IntroductionV1",ref new Platform::String(firstIntroduction?L"1 0 0 0 0 0 0 1660000 0":introduction.c_str()));savedIntroduction=introduction;
    snapshot->Insert(L"BestArcadeScore",session.bestArcadeScore);savedBestArcadeScore=session.bestArcadeScore;
    snapshot->Insert(L"MaxArcadeZone",session.maxArcadeZone);savedMaxArcadeZone=session.maxArcadeZone;
    for(int kind=1;kind<=4;++kind)snapshot->Insert(ref new Platform::String((L"PowerupLevel"+std::to_wstring(kind)).c_str()),session.PowerupLevel(kind));
    Windows::Storage::ApplicationData::Current->LocalSettings->Values->Insert(L"ProgressV1",snapshot);
    savedStage=unlocked;savedCoins=session.coins;savedShields=session.shields;savedStory=story;
    savedMusic=session.musicMuted;savedSound=session.soundMuted;
    savedEnergy=session.energy.count;savedEnergyTimestamp=session.energy.timestamp;savedEnergyRefund=refund;
    savedLanguage=language;
    savedPurchasedMasks=session.purchasedMasks;savedMask=session.activeMask;savedAllScore=session.allScore;
    savedPowerupLevels=session.powerupLevels;
}
Tomb::UiAction GameHost::UiAt(float x,float y) const {
    const auto size=device->GetLogicalSize();
    return Tomb::GameUiAction(session,x,y,size.Width,size.Height);
}
void GameHost::ActivateUi(Tomb::UiAction action) {
    using Tomb::UiAction;
    if(session.levelNoticeActive&&action!=UiAction::CloseLevelNotice)return;
    if(!session.IntroductionAllows(int(action)))return;
    if(int(action)>1000&&int(action)<=1200) {
        session.SelectStage(int(action)-1000);
        SaveProgress();return;
    }
    if(int(action)>=2000&&int(action)<2010){session.ChooseLanguage(int(action)-2000);return;}
    if(int(action)>=3000&&int(action)<3016){session.BuyOrSelectMask(int(action)-3000);SaveProgress();return;}
    if(int(action)>=4000&&int(action)<=4004){if(int(action)==4000)session.BuyShield();else session.UpgradePowerup(int(action)-4000);SaveProgress();return;}
    if(int(action)>=5000&&int(action)<=5012){if(int(action)==5012)session.OpenRewardChest();else session.ClaimProduct(int(action)-5000);SaveProgress();return;}
    if(int(action)>=6000&&int(action)<6003){session.ClaimMission(int(action)-6000);SaveProgress();return;}
    switch(action) {
    case UiAction::Pause:session.Pause();break;
    case UiAction::Resume:session.RequestPauseAction(0);break;
    case UiAction::Exit:if(session.state==Tomb::State::Paused)session.RequestPauseAction(1);else session.RequestResultAction(1);break;
    case UiAction::ConfirmExit:session.ConfirmExit(true);break;
    case UiAction::CancelExit:session.ConfirmExit(false);break;
    case UiAction::Music:session.musicMuted=!session.musicMuted;break;
    case UiAction::Sound:session.soundMuted=!session.soundMuted;break;
    case UiAction::NextStage:session.RequestResultAction(0,content);break;
    case UiAction::Replay:if(session.state==Tomb::State::Paused)session.RequestPauseAction(2,content);else session.RequestResultAction(2,content);break;
    case UiAction::OpenRewardChest:session.RequestResultAction(3);break;
    case UiAction::ClaimChestReward:session.ClaimChestReward();break;
    case UiAction::DoubleChestReward:session.DoubleChestReward();break;
    case UiAction::Revive:session.Revive();break;
    case UiAction::DeclineRevive:session.DeclineRevive();break;
    case UiAction::OpenMissions:session.OpenMissions();break;
    case UiAction::CloseMissions:session.CloseMissions();break;
    case UiAction::CloseLevelNotice:session.CloseLevelNotice();break;
    case UiAction::CloseEnergy:session.CloseEnergy();break;
    case UiAction::RefillEnergy:session.RefillEnergy();break;
    case UiAction::OpenEnergy:session.OpenEnergy();break;
    case UiAction::CloseStageInfo:session.CloseStageInfo();break;
    case UiAction::PlaySelected:session.PlaySelectedStage(content);break;
    case UiAction::BuyShield:session.BuyShield();break;
    case UiAction::Shield:session.ActivateShield();break;
    case UiAction::OpenSettings:session.OpenSettings();break;
    case UiAction::CloseSettings:session.CloseSettings();break;
    case UiAction::OpenLanguages:session.OpenLanguages();break;
    case UiAction::CloseLanguages:session.CloseLanguages();break;
    case UiAction::ApplyLanguage:session.ApplyLanguage();break;
    case UiAction::OpenShop:session.OpenShop();break;
    case UiAction::CloseShop:session.CloseShop();break;
    case UiAction::ShopMasks:session.SelectShopTab(0);break;
    case UiAction::ShopPowerups:session.SelectShopTab(1);break;
    case UiAction::ShopCoins:session.SelectShopTab(2);break;
    case UiAction::CoinPurchases:session.OpenStore();break;
    case UiAction::RemoveAds:session.ClaimProduct(7);break;
    case UiAction::RestorePurchases:session.RestoreFreePurchases();break;
    case UiAction::OpenMap:session.OpenStageMap();break;
    case UiAction::OpenArcade:session.OpenArcade();break;
    case UiAction::PlayArcade:session.StartArcade(content);break;
    case UiAction::Tutorial:session.RequestTutorial(content);break;
    case UiAction::HighScores: {
        if(platformUiClosed)break;
        const auto caption=Tomb::Localized(L"str.best",session.language),value=std::to_wstring(std::max(0,session.bestArcadeScore));
        auto title=ref new Platform::String(caption.c_str());auto text=ref new Platform::String(value.c_str());
        std::weak_ptr<GameHost> weak=shared_from_this();
        uiDispatcher->RunAsync(Windows::UI::Core::CoreDispatcherPriority::Normal,ref new Windows::UI::Core::DispatchedHandler([weak,title,text](){
            const auto self=weak.lock();if(!self||self->platformUiClosed)return;
            if(!self->scoreDialogOperation||self->scoreDialogOperation->Status!=Windows::Foundation::AsyncStatus::Started) {
                auto dialog=ref new Windows::UI::Popups::MessageDialog(text,title);self->scoreDialogOperation=dialog->ShowAsync();
            }
        }));break;
    }
    case UiAction::ShareScore: {
        if(platformUiClosed)break;
        const auto value=Tomb::Localized(L"str.best",session.language)+L": "+std::to_wstring(std::max(0,session.bestArcadeScore));
        auto text=ref new Platform::String(value.c_str());
        std::weak_ptr<GameHost> weak=shared_from_this();
        uiDispatcher->RunAsync(Windows::UI::Core::CoreDispatcherPriority::Normal,ref new Windows::UI::Core::DispatchedHandler([weak,text](){
            using namespace Windows::ApplicationModel::DataTransfer;
            const auto self=weak.lock();if(!self||self->platformUiClosed)return;
            if(self->shareManager)self->shareManager->DataRequested-=self->shareToken;
            self->shareManager=DataTransferManager::GetForCurrentView();
            self->shareToken=self->shareManager->DataRequested+=ref new Windows::Foundation::TypedEventHandler<DataTransferManager^,DataRequestedEventArgs^>(
                [text](DataTransferManager^,DataRequestedEventArgs^ args){args->Request->Data->Properties->Title=L"Tomb of the Mask";args->Request->Data->SetText(text);});
            DataTransferManager::ShowShareUI();
        }));break;
    }
    case UiAction::Terms: {
        if(platformUiClosed)break;
        std::weak_ptr<GameHost> weak=shared_from_this();
        uiDispatcher->RunAsync(Windows::UI::Core::CoreDispatcherPriority::Normal,ref new Windows::UI::Core::DispatchedHandler([weak](){
            const auto self=weak.lock();if(!self||self->platformUiClosed)return;
            Windows::System::Launcher::LaunchUriAsync(ref new Windows::Foundation::Uri(L"https://www.playgendary.com/terms_and_policy"));
        }));break;
    }
    default:break;
    }
    SaveProgress();
}
void GameHost::StartTracking(float x,float y){
    Concurrency::critical_section::scoped_lock lock(mutex);down=true;swiped=false;
    startX=currentX=x;startY=currentY=y;downAction=UiAt(x,y);
    const auto size=device->GetLogicalSize();
    mapDragTracking=!session.levelNoticeActive&&!session.IntroductionActive()&&!session.rouletteMode&&session.state==Tomb::State::StageMap&&!session.energyPopup&&!session.stageInfoPopup&&!session.settingsPopup&&!session.languagesPopup&&!session.shopPopup&&!session.missionsPopup&&
        Tomb::StageViewport(size.Width,size.Height).Contains(x,y);
    mapDragStartOffset=Tomb::VisibleMapOffset(session,size.Width,size.Height);
    shopDragTracking=!session.levelNoticeActive&&!session.IntroductionActive()&&!session.rouletteMode&&session.shopPopup&&(!session.coinsShopPopup||session.coinsShopUi.Ready())&&!session.missionsPopup&&!session.settingsPopup&&!session.languagesPopup&&(!session.energyPopup||session.energyStoreOverlay)&&Tomb::ShopViewport(size.Width,size.Height).Contains(x,y);
    shopDragStartOffset=Tomb::VisibleShopOffset(session,size.Width,size.Height);
    const float units=size.Width/Tomb::UiScale(size.Width,size.Height);scrollViewport=units;
    if(mapDragTracking){session.mapFocusRequested=false;session.mapOffset=mapDragStartOffset;mapMotion.Begin(mapDragStartOffset,Tomb::ClampMapOffset(-100000,units),0,units);}
    if(shopDragTracking){session.shopFocusRequested=false;session.shopOffset=shopDragStartOffset;scrollShopTab=session.shopTab;shopMotion.Begin(shopDragStartOffset,Tomb::ClampShopOffset(-100000,units,session.shopTab==1?5:session.shopTab==2?13:16),0,units);}
    if(int(downAction)>0)session.sounds.push_back(L"uiButton");
}
void GameHost::TrackingUpdate(float x,float y){
    Concurrency::critical_section::scoped_lock lock(mutex);currentX=x;currentY=y;if(!down)return;
    const float dx=x-startX,dy=y-startY;
    if(shopDragTracking) {
        if(std::max(std::abs(dx),std::abs(dy))>8)swiped=true;
        if(swiped){const auto size=device->GetLogicalSize();const float s=Tomb::UiScale(size.Width,size.Height);
            session.shopFocusRequested=false;
            shopMotion.Drag(dx/s);session.shopOffset=shopMotion.Position();session.shopElasticOffset=true;}
        return;
    }
    if(mapDragTracking) {
        if(std::max(std::abs(dx),std::abs(dy))>8)swiped=true;
        if(swiped) {
            const auto size=device->GetLogicalSize();const float scale=Tomb::UiScale(size.Width,size.Height);
            session.mapFocusRequested=false;
            mapMotion.Drag(dx/scale);session.mapOffset=mapMotion.Position();session.mapElasticOffset=true;
        }
        return;
    }
    if(swiped||downAction!=Tomb::UiAction::None)return;
    if(std::max(std::abs(dx),std::abs(dy))>18){swiped=true;if(std::abs(dx)>std::abs(dy))session.Swipe(dx>0?1:-1,0);else session.Swipe(0,dy>0?1:-1);}
}
void GameHost::StopTracking(){
    Concurrency::critical_section::scoped_lock lock(mutex);if(!down)return;down=false;
    if(!swiped) {
        if(downAction!=Tomb::UiAction::None){if(downAction==UiAt(currentX,currentY))ActivateUi(downAction);}
        else Tap();
    }
    downAction=Tomb::UiAction::None;mapDragTracking=shopDragTracking=false;
    mapMotion.End();shopMotion.End();
}
void GameHost::UpdateScroll(float dt) {
    const auto size=device->GetLogicalSize();const float units=size.Width/Tomb::UiScale(size.Width,size.Height);
    const bool blocked=session.levelNoticeActive||session.IntroductionActive()||session.rouletteMode||(session.energyPopup&&!session.energyStoreOverlay)||session.stageInfoPopup||session.settingsPopup||session.languagesPopup||session.missionsPopup;
    const bool resized=std::abs(units-scrollViewport)>.01f;
    if(blocked||resized||session.state!=Tomb::State::StageMap||session.shopPopup||session.mapFocusRequested) {
        mapMotion.Cancel();mapDragTracking=false;session.mapElasticOffset=false;session.mapOffset=Tomb::ClampMapOffset(session.mapOffset,units);
    } else if(mapMotion.Active()) {
        mapMotion.Tick(dt);session.mapOffset=mapMotion.Position();session.mapElasticOffset=mapMotion.Active();
    }
    const bool shopChanged=observedShopPresentation!=session.shopPresentationGeneration;
    observedShopPresentation=session.shopPresentationGeneration;
    if(blocked||resized||shopChanged||!session.shopPopup||session.shopFocusRequested||session.shopTab!=scrollShopTab) {
        shopMotion.Cancel();shopDragTracking=false;session.shopElasticOffset=false;
        session.shopOffset=Tomb::ClampShopOffset(session.shopOffset,units,session.shopTab==1?5:session.shopTab==2?13:16);
    } else if(shopMotion.Active()) {
        shopMotion.Tick(dt);session.shopOffset=shopMotion.Position();session.shopElasticOffset=shopMotion.Active();
    }
}
void GameHost::Tap(){
    using Tomb::State;
    if(session.levelNoticeActive){ActivateUi(Tomb::UiAction::CloseLevelNotice);return;}
    if(session.introductionStage==8){session.TapGameplay();return;}
    if(session.rouletteMode){if(session.rouletteMode==2)ActivateUi(Tomb::UiAction::ClaimChestReward);return;}
    if(session.IntroductionActive()&&session.IntroductionAction()>0) {
        ActivateUi(static_cast<Tomb::UiAction>(session.IntroductionAction()));return;
    }
    if(session.missionsPopup){for(int i=0;i<3;++i)if(session.missions.Info(i).Ready()){session.ClaimMission(i);SaveProgress();return;}return;}
    if(session.energyPopup)return;
    if(session.languagesPopup){session.ApplyLanguage();SaveProgress();return;}
    if(session.settingsPopup)return;
    if(session.shopPopup)return;
    switch(session.state) {
    case State::Menu:if(firstIntroduction){firstIntroduction=false;session.StartIntroduction(content);}else session.OpenStageMap();break;
    case State::StageMap:
        if(session.stageInfoPopup)ActivateUi(Tomb::UiAction::PlaySelected);
        else session.SelectStage(session.selectedStage);
        break;
    case State::ArcadeMenu:session.StartArcade(content);break;
    case State::Dead:if(session.revivePopup)ActivateUi(Tomb::UiAction::Revive);else if(!session.reviving&&!session.AwaitingRevive()&&session.screenElapsed>=.45f)ActivateUi(Tomb::UiAction::Replay);break;
    case State::Complete:if(session.screenElapsed>=.45f)ActivateUi(Tomb::UiAction::NextStage);break;
    case State::Paused:if(session.confirmExitPopup)session.ConfirmExit(false);else session.RequestPauseAction(0);break;default:break;
    case State::Playing:session.TapGameplay();break;
    }
}
void GameHost::BackPressed(){Concurrency::critical_section::scoped_lock lock(mutex);session.Back();}
void GameHost::KeyPressed(int key){
    Concurrency::critical_section::scoped_lock lock(mutex);
    if(session.state==Tomb::State::StageMap&&!session.levelNoticeActive&&!session.IntroductionActive()&&!session.rouletteMode&&!session.stageInfoPopup&&!session.energyPopup&&!session.settingsPopup&&!session.languagesPopup&&!session.shopPopup&&!session.missionsPopup) {
        const int delta=key==37||key=='A'?-1:key==39||key=='D'?1:0;
        if(delta){session.selectedStage=std::max(1,std::min(session.progress.LastUnlocked(),session.selectedStage+delta));session.mapFocusRequested=true;}
    } else {
        if(key==37||key=='A')session.Swipe(-1,0);if(key==39||key=='D')session.Swipe(1,0);
        if(key==38||key=='W')session.Swipe(0,-1);if(key==40||key=='S')session.Swipe(0,1);
    }
    if(key==13||key==32)Tap();
}
void GameHost::StartRenderLoop() {
    Concurrency::critical_section::scoped_lock lock(mutex);
    if (worker && worker->Status == Windows::Foundation::AsyncStatus::Started) return;
    audio->Resume();
    timer.ResetElapsedTime();
    auto self = shared_from_this();
    worker = Windows::System::Threading::ThreadPool::RunAsync(
        ref new Windows::System::Threading::WorkItemHandler(
            [self](Windows::Foundation::IAsyncAction^ action) {
                while (action->Status == Windows::Foundation::AsyncStatus::Started) {
                    Concurrency::critical_section::scoped_lock lock(self->mutex);
                    if (action->Status != Windows::Foundation::AsyncStatus::Started) break;
                    self->timer.Tick([self]() {
                        self->session.energy.AdvanceTo(std::time(nullptr));
                        self->session.ApplyDailyPremium(self->session.energy.now);
                        self->session.Update(float(self->timer.GetElapsedSeconds()));
                        self->UpdateScroll(float(self->timer.GetElapsedSeconds()));
                        const auto state=self->session.state;
                        self->unlocked=self->session.progress.LastUnlocked();
                        self->SaveProgress();
                        self->audio->SetMuted(self->session.musicMuted,self->session.soundMuted);
                        const auto scene=state==Tomb::State::Menu?(self->session.menuElapsed>=2.1f?Tomb::MusicScene::Menu:Tomb::MusicScene::None):
                            state==Tomb::State::StageMap||state==Tomb::State::ArcadeMenu?Tomb::MusicScene::Map:
                            self->session.arcadeMode?Tomb::MusicScene::Arcade:Tomb::MusicScene::Story;
                        self->audio->FollowScene(scene,self->session.runGeneration,self->content+L"\\Audio\\",float(self->timer.GetElapsedSeconds()));
                        if(self->observedEffectReset!=self->session.effectResetGeneration){self->audio->StopEffects();self->observedEffectReset=self->session.effectResetGeneration;}
                        self->audio->PauseEffects(state==Tomb::State::Paused);
                        self->audio->Update(float(self->timer.GetElapsedSeconds()));
                        std::vector<unsigned> loops;
                        if(state==Tomb::State::Playing||state==Tomb::State::Paused)for(const auto& snake:self->session.snakes)
                            if(snake.active&&snake.alive) {
                                const float dx=(self->session.x-snake.originX-snake.dx*.5f)*.12f;
                                const float dy=(self->session.y-snake.originY-snake.dy*.5f)*.12f;
                                const float distance=std::sqrt(dx*dx+dy*dy);
                                const float volume=state==Tomb::State::Paused?0:snake.volume*std::max(0.0f,1-distance/1.5f);
                                self->audio->SetEffectLoop(snake.effectId,self->content+L"\\Audio\\snakeMoveAudio.wav",volume);
                                loops.push_back(snake.effectId);
                            }
                        const float dotsStart=Tomb::ResultDotsStart(self->session);
                        if(state==Tomb::State::Complete&&self->session.resultShowDots&&
                           self->session.screenElapsed>=dotsStart&&self->session.screenElapsed<dotsStart+1) {
                            self->audio->SetEffectLoop(100,self->content+L"\\Audio\\resultDots.wav",1);
                            loops.push_back(100);
                        }
                        self->audio->KeepEffectLoops(loops);
                        for (const auto& sound : self->session.sounds)
                            self->audio->Play(self->content + L"\\Audio\\" + sound.name + L".wav",false,sound.volume,sound.pitch);
                        self->session.sounds.clear();
                    });
                    self->Render();
                    self->device->Present();
                }
            }), Windows::System::Threading::WorkItemPriority::High,
        Windows::System::Threading::WorkItemOptions::TimeSliced);
}
void GameHost::StopRenderLoop(){if(worker)worker->Cancel();if(audio)audio->Suspend();}
void GameHost::Render() {
    const auto size = device->GetLogicalSize();
    const HRESULT hr = renderer.Render(session,size.Width,size.Height,device->GetOrientationTransform2D());
    if (hr != D2DERR_RECREATE_TARGET) DX::ThrowIfFailed(hr);
}
