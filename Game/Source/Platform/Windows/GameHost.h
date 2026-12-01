#pragma once
#include "Platform/Windows/Common/DeviceResources.h"
#include "Platform/Windows/Common/StepTimer.h"
#include "Gameplay/GameSession.h"
#include "Audio/GameAudio.h"
#include "Rendering/GameRenderer.h"
#include "UI/GameUi.h"
#include "UI/ScrollMotion.h"
#include <atomic>
#include <map>
#include <concrt.h>
namespace TombOfTheMask {
class GameHost : public DX::IDeviceNotify, public std::enable_shared_from_this<GameHost> {
public:
    explicit GameHost(const std::shared_ptr<DX::DeviceResources>& resources);
    ~GameHost();
    void StartTracking(float x,float y);
    void TrackingUpdate(float x,float y);
    void StopTracking();
    bool IsTracking(){return down;}
    void BackPressed();
    void KeyPressed(int key);
    void SaveProgress();
    void StartRenderLoop();
    void StopRenderLoop();
    void ClosePlatformUi();
    void CreateWindowSizeDependentResources(){}
    Concurrency::critical_section& GetCriticalSection(){return mutex;}
    void OnDeviceLost() override;
    void OnDeviceRestored() override;
private:
    void Render();
    void UpdateScroll(float dt);
    void Tap();
    Tomb::UiAction UiAt(float x,float y) const;
    void ActivateUi(Tomb::UiAction action);
    std::shared_ptr<DX::DeviceResources> device;
    Windows::Foundation::IAsyncAction^ worker;
    Concurrency::critical_section mutex;
    DX::StepTimer timer;
    Tomb::GameSession session;
    std::unique_ptr<Tomb::GameAudio> audio;
    Tomb::GameRenderer renderer;
    std::wstring content;
    bool down=false,swiped=false;
    float startX=0,startY=0,currentX=0,currentY=0;
    int unlocked=1;
    Tomb::UiAction downAction=Tomb::UiAction::None;
    bool mapDragTracking=false;
    float mapDragStartOffset=0;
    int savedCoins=-1,savedStage=-1;
    int savedShields=-1;
    std::wstring savedStory;
    std::wstring savedPurchases;
    std::wstring savedMissions;
    std::wstring savedIntroduction;
    std::wstring savedLevelNotices;
    bool firstIntroduction=false;
    std::wstring savedLanguage;
    unsigned savedPurchasedMasks=1;
    int savedMask=0;
    int savedBestArcadeScore=-1;
    int savedMaxArcadeZone=-1;
    long long savedAllScore=0;
    std::vector<int> savedPowerupLevels;
    bool shopDragTracking=false;
    float shopDragStartOffset=0;
    Tomb::ScrollMotion mapMotion,shopMotion;
    int scrollShopTab=0;
    std::uint64_t observedShopPresentation=0;
    float scrollViewport=0;
    int savedEnergy=-1;
    long long savedEnergyTimestamp=-1;
    bool savedEnergyRefund=false;
    bool savedMusic=false,savedSound=false;
    std::uint64_t observedEffectReset=0;
    Windows::Foundation::IAsyncOperation<Windows::UI::Popups::IUICommand^>^ scoreDialogOperation=nullptr;
    Windows::ApplicationModel::DataTransfer::DataTransferManager^ shareManager=nullptr;
    Windows::Foundation::EventRegistrationToken shareToken;
    Windows::UI::Core::CoreDispatcher^ uiDispatcher=nullptr;
    std::atomic<bool> platformUiClosed{false};
};
}
