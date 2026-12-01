//
// DirectXPage.xaml.cpp
// Implementation of the DirectXPage class.
//

#include "Platform/Windows/pch.h"
#include "Platform/Windows/DirectXPage.xaml.h"
#include "Platform/Windows/WindowPolicy.h"

using namespace TombOfTheMask;

using namespace Platform;
using namespace Windows::Foundation;
using namespace Windows::Foundation::Collections;
using namespace Windows::Graphics::Display;
using namespace Windows::System::Threading;
using namespace Windows::UI::Core;
using namespace Windows::UI::Input;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Xaml::Controls::Primitives;
using namespace Windows::UI::Xaml::Data;
using namespace Windows::UI::Xaml::Input;
using namespace Windows::UI::Xaml::Media;
using namespace Windows::UI::Xaml::Navigation;
using namespace concurrency;

DirectXPage::DirectXPage() : m_windowVisible(true), m_coreInput(nullptr)
{
    InitializeComponent();
    ApplyFullScreen();

    // Register event handlers for page lifecycle.
    CoreWindow ^ window = Window::Current->CoreWindow;

    window->VisibilityChanged += ref new TypedEventHandler < CoreWindow ^,
        VisibilityChangedEventArgs ^ > (this, &DirectXPage::OnVisibilityChanged);

    DisplayInformation ^ currentDisplayInformation = DisplayInformation::GetForCurrentView();

    currentDisplayInformation->DpiChanged += ref new TypedEventHandler < DisplayInformation ^,
        Object ^ > (this, &DirectXPage::OnDpiChanged);

    currentDisplayInformation->OrientationChanged += ref new TypedEventHandler < DisplayInformation ^,
        Object ^ > (this, &DirectXPage::OnOrientationChanged);

    DisplayInformation::DisplayContentsInvalidated += ref new TypedEventHandler < DisplayInformation ^,
        Object ^ > (this, &DirectXPage::OnDisplayContentsInvalidated);

    swapChainPanel->CompositionScaleChanged += ref new TypedEventHandler < SwapChainPanel ^,
        Object ^ > (this, &DirectXPage::OnCompositionScaleChanged);

    swapChainPanel->SizeChanged += ref new SizeChangedEventHandler(this, &DirectXPage::OnSwapChainPanelSizeChanged);

    // At this point we have access to the device.
    // We can create the device-dependent resources.
    m_deviceResources = std::make_shared<DX::DeviceResources>();
    m_deviceResources->SetSwapChainPanel(swapChainPanel);

    m_main = std::make_shared<GameHost>(m_deviceResources);
#if defined(TOMB_OF_THE_MASK_PHONE81)
    m_backToken = Windows::Phone::UI::Input::HardwareButtons::BackPressed +=
        ref new EventHandler<Windows::Phone::UI::Input::BackPressedEventArgs ^>(this, &DirectXPage::OnBackPressed);
#elif defined(TOMB_OF_THE_MASK_UWP)
    m_backToken = SystemNavigationManager::GetForCurrentView()->BackRequested +=
        ref new EventHandler<BackRequestedEventArgs ^>(this, &DirectXPage::OnBackRequested);
#endif
    window->KeyDown += ref new TypedEventHandler < CoreWindow ^, KeyEventArgs ^ > (this, &DirectXPage::OnKeyDown);

    // Register our SwapChainPanel to get independent input pointer events
    auto workItemHandler = ref new WorkItemHandler(
        [this](IAsyncAction ^)
        {
            // The CoreIndependentInputSource will raise pointer events for the specified device types on whichever
            // thread it's created on.
            m_coreInput = swapChainPanel->CreateCoreIndependentInputSource(
                Windows::UI::Core::CoreInputDeviceTypes::Mouse | Windows::UI::Core::CoreInputDeviceTypes::Touch |
                Windows::UI::Core::CoreInputDeviceTypes::Pen);

            // Register for pointer events, which will be raised on the background thread.
            m_coreInput->PointerPressed += ref new TypedEventHandler < Object ^,
                PointerEventArgs ^ > (this, &DirectXPage::OnPointerPressed);
            m_coreInput->PointerMoved += ref new TypedEventHandler < Object ^,
                PointerEventArgs ^ > (this, &DirectXPage::OnPointerMoved);
            m_coreInput->PointerReleased += ref new TypedEventHandler < Object ^,
                PointerEventArgs ^ > (this, &DirectXPage::OnPointerReleased);

            // Begin processing input messages as they're delivered.
            m_coreInput->Dispatcher->ProcessEvents(CoreProcessEventsOption::ProcessUntilQuit);
        });

    // Run task on a dedicated high priority background thread.
    m_inputLoopWorker = ThreadPool::RunAsync(workItemHandler, WorkItemPriority::High, WorkItemOptions::TimeSliced);

    m_main->StartRenderLoop();
}

DirectXPage::~DirectXPage()
{
#if defined(TOMB_OF_THE_MASK_PHONE81)
    Windows::Phone::UI::Input::HardwareButtons::BackPressed -= m_backToken;
#elif defined(TOMB_OF_THE_MASK_UWP)
    SystemNavigationManager::GetForCurrentView()->BackRequested -= m_backToken;
#endif
    // Stop rendering and processing events on destruction.
    m_main->ClosePlatformUi();
    m_main->StopRenderLoop();
    if (m_coreInput != nullptr)
        m_coreInput->Dispatcher->StopProcessEvents();
}

// Saves the current state of the app for suspend and terminate events.
void DirectXPage::SaveInternalState(IPropertySet ^ state)
{
    critical_section::scoped_lock lock(m_main->GetCriticalSection());
    m_deviceResources->Trim();

    // Stop rendering when the app is suspended.
    m_main->StopRenderLoop();

    m_main->SaveProgress();
}

// Loads the current state of the app for resume events.
void DirectXPage::LoadInternalState(IPropertySet ^ state)
{
    ApplyFullScreen();
    // Put code to load app state here.

    // Start rendering when the app is resumed.
    m_main->StartRenderLoop();
}

// Window event handlers.

void DirectXPage::OnVisibilityChanged(CoreWindow ^ sender, VisibilityChangedEventArgs ^ args)
{
    m_windowVisible = args->Visible;
    if (m_windowVisible)
    {
        ApplyFullScreen();
        m_main->StartRenderLoop();
    }
    else
    {
        m_main->StopRenderLoop();
    }
}

void DirectXPage::ApplyFullScreen()
{
    ApplyOrientation();
#if defined(TOMB_OF_THE_MASK_PHONE81)
    auto view = Windows::UI::ViewManagement::ApplicationView::GetForCurrentView();
    view->SuppressSystemOverlays = true;
    view->SetDesiredBoundsMode(Windows::UI::ViewManagement::ApplicationViewBoundsMode::UseCoreWindow);
    Windows::UI::ViewManagement::StatusBar::GetForCurrentView()->HideAsync();
#elif defined(TOMB_OF_THE_MASK_UWP)
    auto view = Windows::UI::ViewManagement::ApplicationView::GetForCurrentView();
    view->SetDesiredBoundsMode(Windows::UI::ViewManagement::ApplicationViewBoundsMode::UseCoreWindow);
    view->TryEnterFullScreenMode();
#endif
}

void DirectXPage::ApplyOrientation()
{
    bool phone81 = false, universal = false, mobile = false, touch = false;
#if defined(TOMB_OF_THE_MASK_PHONE81)
    phone81 = true;
#elif defined(TOMB_OF_THE_MASK_UWP)
    universal = true;
    mobile = Windows::System::Profile::AnalyticsInfo::VersionInfo->DeviceFamily == L"Windows.Mobile";
    touch = Windows::UI::ViewManagement::UIViewSettings::GetForCurrentView()->UserInteractionMode ==
            Windows::UI::ViewManagement::UserInteractionMode::Touch;
#endif
    const auto preference = TombOfTheMask::PortraitOnly(phone81, universal, mobile, touch)
                                ? DisplayOrientations::Portrait : DisplayOrientations::None;
    if (DisplayInformation::AutoRotationPreferences != preference)
        DisplayInformation::AutoRotationPreferences = preference;
}

// DisplayInformation event handlers.

void DirectXPage::OnDpiChanged(DisplayInformation ^ sender, Object ^ args)
{
    critical_section::scoped_lock lock(m_main->GetCriticalSection());
    m_deviceResources->SetDpi(sender->LogicalDpi);
    m_main->CreateWindowSizeDependentResources();
}

void DirectXPage::OnOrientationChanged(DisplayInformation ^ sender, Object ^ args)
{
    ApplyOrientation();
    critical_section::scoped_lock lock(m_main->GetCriticalSection());
    m_deviceResources->SetCurrentOrientation(sender->CurrentOrientation);
    m_main->CreateWindowSizeDependentResources();
}

void DirectXPage::OnDisplayContentsInvalidated(DisplayInformation ^ sender, Object ^ args)
{
    critical_section::scoped_lock lock(m_main->GetCriticalSection());
    m_deviceResources->ValidateDevice();
}

void DirectXPage::OnPointerPressed(Object ^ sender, PointerEventArgs ^ e)
{
    // When the pointer is pressed begin tracking the pointer movement.
    m_main->StartTracking(e->CurrentPoint->Position.X, e->CurrentPoint->Position.Y);
}

void DirectXPage::OnPointerMoved(Object ^ sender, PointerEventArgs ^ e)
{
    // Update the pointer tracking code.
    if (m_main->IsTracking())
    {
        m_main->TrackingUpdate(e->CurrentPoint->Position.X, e->CurrentPoint->Position.Y);
    }
}

void DirectXPage::OnPointerReleased(Object ^ sender, PointerEventArgs ^ e)
{
    // Stop tracking pointer movement when the pointer is released.
    m_main->TrackingUpdate(e->CurrentPoint->Position.X, e->CurrentPoint->Position.Y);
    m_main->StopTracking();
}

#if defined(TOMB_OF_THE_MASK_PHONE81)
void DirectXPage::OnBackPressed(Object ^ sender, Windows::Phone::UI::Input::BackPressedEventArgs ^ e)
{
    e->Handled = true;
    m_main->BackPressed();
}
#elif defined(TOMB_OF_THE_MASK_UWP)
void DirectXPage::OnBackRequested(Object ^ sender, BackRequestedEventArgs ^ e)
{
    e->Handled = true;
    m_main->BackPressed();
}
#endif

void DirectXPage::OnKeyDown(CoreWindow ^ sender, KeyEventArgs ^ e)
{
    m_main->KeyPressed(static_cast<int>(e->VirtualKey));
    if (e->VirtualKey == Windows::System::VirtualKey::Escape)
    {
        e->Handled = true;
        m_main->BackPressed();
    }
}

void DirectXPage::OnCompositionScaleChanged(SwapChainPanel ^ sender, Object ^ args)
{
    critical_section::scoped_lock lock(m_main->GetCriticalSection());
    m_deviceResources->SetCompositionScale(sender->CompositionScaleX, sender->CompositionScaleY);
    m_main->CreateWindowSizeDependentResources();
}

void DirectXPage::OnSwapChainPanelSizeChanged(Object ^ sender, SizeChangedEventArgs ^ e)
{
    ApplyOrientation();
    critical_section::scoped_lock lock(m_main->GetCriticalSection());
    m_deviceResources->SetLogicalSize(e->NewSize);
    m_main->CreateWindowSizeDependentResources();
}

// Uncomment this if using the app bar in your phone application.
// Called when the app bar button is clicked.
// void DirectXPage::AppBarButton_Click(Object^ sender, RoutedEventArgs^ e)
//{
//	// Use the app bar if it is appropriate for your app. Design the app bar,
//	// then fill in event handlers (like this one).
//}
