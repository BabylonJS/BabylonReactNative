#include "pch.h"

#ifdef RNW_NEW_ARCH

#include "EngineViewComponent.h"

using namespace winrt::Microsoft::ReactNative;
namespace Input = winrt::Microsoft::ReactNative::Composition::Input;
namespace UIComposition = winrt::Microsoft::UI::Composition;

namespace winrt::BabylonReactNative::implementation
{
    namespace
    {
        constexpr auto RENDER_INTERVAL{ std::chrono::milliseconds{ 16 } };

        // Babylon Native uses a single graphics device for all views, so the D3D11 device must be shared as well.
        ID3D11Device* GetD3DDevice()
        {
            static winrt::com_ptr<ID3D11Device> device = []() {
                winrt::com_ptr<ID3D11Device> d3dDevice{};
                const UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
                const D3D_FEATURE_LEVEL featureLevels[] = {
                    D3D_FEATURE_LEVEL_11_1,
                    D3D_FEATURE_LEVEL_11_0,
                };
                HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, featureLevels,
                    ARRAYSIZE(featureLevels), D3D11_SDK_VERSION, d3dDevice.put(), nullptr, nullptr);
                if (FAILED(hr))
                {
                    hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, featureLevels,
                        ARRAYSIZE(featureLevels), D3D11_SDK_VERSION, d3dDevice.put(), nullptr, nullptr);
                }
                winrt::check_hresult(hr);

                // The device is used by both Babylon Native and the compositor.
                if (auto multithread = d3dDevice.try_as<ID3D10Multithread>())
                {
                    multithread->SetMultithreadProtected(TRUE);
                }
                return d3dDevice;
            }();
            return device.get();
        }

        HWND GetTopLevelWindow(const ComponentView& view)
        {
            auto hwnd = reinterpret_cast<HWND>(ReactCoreInjection::GetTopLevelWindowId(view.ReactContext().Properties()));
            return hwnd ? hwnd : GetDesktopWindow();
        }
    }

    EngineViewComponent::~EngineViewComponent()
    {
        StopRendering();
    }

    void EngineViewComponent::Initialize(const ComponentView& view) noexcept
    {
        auto compositionView = view.as<winrt::Microsoft::ReactNative::Composition::ComponentView>();
        m_view = compositionView;
        m_tag = view.Tag();

        auto weakThis = get_weak();
        m_pointerPressedToken = view.PointerPressed([weakThis](auto const&, Input::PointerRoutedEventArgs const& args) {
            if (auto self = weakThis.get()) self->OnPointerPressed(args);
        });
        m_pointerMovedToken = view.PointerMoved([weakThis](auto const&, Input::PointerRoutedEventArgs const& args) {
            if (auto self = weakThis.get()) self->OnPointerMoved(args);
        });
        m_pointerReleasedToken = view.PointerReleased([weakThis](auto const&, Input::PointerRoutedEventArgs const& args) {
            if (auto self = weakThis.get()) self->OnPointerReleased(args);
        });
        // React Native Windows can cancel a captured gesture without delivering PointerReleased.
        m_pointerCaptureLostToken = view.PointerCaptureLost([weakThis](auto const&, auto const&) {
            if (auto self = weakThis.get()) self->ReleaseAllPointers();
        });
        m_mountedToken = view.Mounted([weakThis](auto const&, auto const&) {
            if (auto self = weakThis.get()) self->StartRendering();
        });
        m_unmountedToken = view.Unmounted([weakThis](auto const&, auto const&) {
            if (auto self = weakThis.get()) self->StopRendering();
        });
        m_destroyingToken = view.Destroying([weakThis](auto const&, auto const&) {
            if (auto self = weakThis.get()) self->StopRendering();
        });
    }

    UIComposition::Visual EngineViewComponent::CreateVisual(const ComponentView& view) noexcept
    {
        auto compositor = view.as<winrt::Microsoft::ReactNative::Composition::ComponentView>().Compositor();
        m_hwnd = GetTopLevelWindow(view);

        auto compositorInterop = compositor.as<UIComposition::ICompositorInterop>();
        winrt::check_hresult(compositorInterop->CreateGraphicsDevice(GetD3DDevice(), &m_graphicsDevice));

        m_surface = m_graphicsDevice.CreateDrawingSurface2(
            { 1, 1 },
            winrt::Microsoft::Graphics::DirectX::DirectXPixelFormat::B8G8R8A8UIntNormalized,
            winrt::Microsoft::Graphics::DirectX::DirectXAlphaMode::Premultiplied);

        auto brush = compositor.CreateSurfaceBrush(m_surface);
        brush.Stretch(UIComposition::CompositionStretch::Fill);

        m_visual = compositor.CreateSpriteVisual();
        m_visual.Brush(brush);

        StartRendering();
        return m_visual;
    }

    void EngineViewComponent::UpdateProps(
        const ComponentView& view,
        const winrt::com_ptr<BabylonReactNativeCodegen::EngineViewProps>& newProps,
        const winrt::com_ptr<BabylonReactNativeCodegen::EngineViewProps>& oldProps) noexcept
    {
        BaseEngineView::UpdateProps(view, newProps, oldProps);

        // These throw if BabylonNative is not initialized; the JS side applies the values after initialization.
        try
        {
            if (newProps && newProps->isTransparent && (!oldProps || oldProps->isTransparent != newProps->isTransparent))
            {
                BabylonNative::UpdateAlphaPremultiplied(*newProps->isTransparent);
            }
            if (newProps && (!oldProps || oldProps->antiAliasing != newProps->antiAliasing))
            {
                const auto requestedSampleCount = static_cast<uint32_t>(
                    std::max(1, newProps->antiAliasing.value_or(1)));
                uint32_t sampleCount = 1;
                for (uint32_t candidate = 2; candidate <= 16 && candidate <= requestedSampleCount; candidate *= 2)
                {
                    sampleCount = candidate;
                }
                if (sampleCount != m_sampleCount)
                {
                    m_sampleCount = sampleCount;
                    m_viewDirty = true;
                }
                if (newProps->antiAliasing || (oldProps && oldProps->antiAliasing))
                {
                    BabylonNative::UpdateMSAA(static_cast<uint8_t>(sampleCount));
                }
            }
        }
        catch (const std::exception&)
        {
        }
    }

    void EngineViewComponent::UpdateLayoutMetrics(
        const ComponentView& /*view*/,
        const LayoutMetrics& newLayoutMetrics,
        const LayoutMetrics& /*oldLayoutMetrics*/) noexcept
    {
        m_scale = newLayoutMetrics.PointScaleFactor > 0 ? newLayoutMetrics.PointScaleFactor : 1.0f;
        const auto width = static_cast<uint32_t>(std::max(1.0f, newLayoutMetrics.Frame.Width * m_scale));
        const auto height = static_cast<uint32_t>(std::max(1.0f, newLayoutMetrics.Frame.Height * m_scale));
        if (width != m_width || height != m_height)
        {
            m_width = width;
            m_height = height;
            m_viewDirty = true;
        }
    }

    void EngineViewComponent::HandleTakeSnapshotCommand() noexcept
    {
        // Snapshots are not supported on the new architecture. Always answer so the JS promise resolves.
        if (const auto& eventEmitter = EventEmitter())
        {
            eventEmitter->onSnapshotDataReturned({ "" });
        }
    }

    void EngineViewComponent::StartRendering()
    {
        if (m_timer || !m_surface)
        {
            return;
        }

        auto dispatcherQueue = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        if (!dispatcherQueue)
        {
            return;
        }

        m_viewDirty = true;
        m_timer = dispatcherQueue.CreateTimer();
        m_timer.Interval(RENDER_INTERVAL);
        m_timer.IsRepeating(true);
        m_timer.Tick([weakThis = get_weak()](auto const&, auto const&) {
            if (auto self = weakThis.get())
            {
                self->OnTick();
            }
        });
        m_timer.Start();
    }

    void EngineViewComponent::StopRendering()
    {
        if (m_timer)
        {
            m_timer.Stop();
            m_timer = nullptr;
        }
    }

    void EngineViewComponent::OnTick()
    {
        if (m_width == 0 || m_height == 0)
        {
            return;
        }

        try
        {
            if (m_viewDirty && !UpdateBabylonView())
            {
                return;
            }

            BabylonNative::RenderView();
            PresentToSurface();
        }
        catch (...)
        {
            // Rendering errors must not take down the UI thread. Retry on the next tick.
            m_viewDirty = true;
        }
    }

    void EngineViewComponent::EnsureRenderTarget()
    {
        if (m_renderTarget && m_targetWidth == m_width && m_targetHeight == m_height &&
            m_targetRequestedSampleCount == m_sampleCount)
        {
            return;
        }

        m_renderTargetView = nullptr;
        m_resolvedTexture = nullptr;
        m_renderTarget = nullptr;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = m_width;
        desc.Height = m_height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        auto device = GetD3DDevice();
        UINT sampleCount = 1;
        for (UINT candidate = 16; candidate >= 2; candidate /= 2)
        {
            if (candidate > m_sampleCount)
            {
                continue;
            }

            UINT qualityLevels{};
            if (SUCCEEDED(device->CheckMultisampleQualityLevels(desc.Format, candidate, &qualityLevels)) &&
                qualityLevels > 0)
            {
                sampleCount = candidate;
                break;
            }
        }
        desc.SampleDesc.Count = sampleCount;
        desc.SampleDesc.Quality = 0;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

        winrt::check_hresult(device->CreateTexture2D(&desc, nullptr, m_renderTarget.put()));
        winrt::check_hresult(device->CreateRenderTargetView(m_renderTarget.get(), nullptr, m_renderTargetView.put()));
        if (sampleCount > 1)
        {
            desc.SampleDesc.Count = 1;
            desc.BindFlags = 0;
            winrt::check_hresult(device->CreateTexture2D(&desc, nullptr, m_resolvedTexture.put()));
        }

        winrt::check_hresult(m_surface.as<UIComposition::ICompositionDrawingSurfaceInterop>()->Resize(
            { static_cast<LONG>(m_width), static_cast<LONG>(m_height) }));

        m_targetWidth = m_width;
        m_targetHeight = m_height;
        m_targetSampleCount = sampleCount;
        m_targetRequestedSampleCount = m_sampleCount;
    }

    bool EngineViewComponent::UpdateBabylonView()
    {
        EnsureRenderTarget();

        BabylonNative::WindowType window{};
        window.Window = m_hwnd;
        window.Device = GetD3DDevice();
        window.BackBuffer = m_renderTargetView.get();

        try
        {
            BabylonNative::UpdateView(window, m_width, m_height);
        }
        catch (const std::runtime_error&)
        {
            // BabylonNative is not initialized (the JS side has not called BabylonModule.initialize).
            return false;
        }

        m_viewDirty = false;
        return true;
    }

    void EngineViewComponent::PresentToSurface()
    {
        if (!m_renderTarget)
        {
            return;
        }

        auto surfaceInterop = m_surface.as<UIComposition::ICompositionDrawingSurfaceInterop>();
        winrt::com_ptr<ID3D11Texture2D> surfaceTexture{};
        POINT offset{};
        if (FAILED(surfaceInterop->BeginDraw(nullptr, __uuidof(ID3D11Texture2D), surfaceTexture.put_void(), &offset)))
        {
            return;
        }

        winrt::com_ptr<ID3D11DeviceContext> context{};
        GetD3DDevice()->GetImmediateContext(context.put());
        if (m_targetSampleCount > 1)
        {
            context->ResolveSubresource(
                m_resolvedTexture.get(), 0, m_renderTarget.get(), 0, DXGI_FORMAT_B8G8R8A8_UNORM);
        }
        auto source = m_targetSampleCount > 1 ? m_resolvedTexture.get() : m_renderTarget.get();
        context->CopySubresourceRegion(
            surfaceTexture.get(), 0, offset.x, offset.y, 0, source, 0, nullptr);

        surfaceInterop->EndDraw();
    }

    void EngineViewComponent::OnPointerPressed(const Input::PointerRoutedEventArgs& args)
    {
        const auto point = args.GetCurrentPoint(m_tag);
        const auto properties = point.Properties();
        const auto position = point.Position();
        const auto x = static_cast<int32_t>(position.X * m_scale);
        const auto y = static_cast<int32_t>(position.Y * m_scale);
        const auto pointerId = point.PointerId();

        if (auto view = m_view.get())
        {
            view.CapturePointer(args.Pointer());
        }
        m_pressedPointers.insert(pointerId);

        try
        {
            if (point.PointerDeviceType() == Input::PointerDeviceType::Mouse)
            {
                m_mousePosition = { x, y };
                if (properties.IsLeftButtonPressed())
                {
                    m_pressedMouseButtons.insert(BabylonNative::LEFT_MOUSE_BUTTON_ID);
                    BabylonNative::SetMouseButtonState(BabylonNative::LEFT_MOUSE_BUTTON_ID, true, x, y);
                }
                if (properties.IsMiddleButtonPressed())
                {
                    m_pressedMouseButtons.insert(BabylonNative::MIDDLE_MOUSE_BUTTON_ID);
                    BabylonNative::SetMouseButtonState(BabylonNative::MIDDLE_MOUSE_BUTTON_ID, true, x, y);
                }
                if (properties.IsRightButtonPressed())
                {
                    m_pressedMouseButtons.insert(BabylonNative::RIGHT_MOUSE_BUTTON_ID);
                    BabylonNative::SetMouseButtonState(BabylonNative::RIGHT_MOUSE_BUTTON_ID, true, x, y);
                }
            }
            else
            {
                m_touchPositions[pointerId] = { x, y };
                BabylonNative::SetTouchButtonState(pointerId, true, x, y);
            }
        }
        catch (const std::exception&)
        {
        }
        args.Handled(true);
    }

    void EngineViewComponent::OnPointerMoved(const Input::PointerRoutedEventArgs& args)
    {
        const auto point = args.GetCurrentPoint(m_tag);
        const auto position = point.Position();
        const auto x = static_cast<int32_t>(position.X * m_scale);
        const auto y = static_cast<int32_t>(position.Y * m_scale);

        try
        {
            if (point.PointerDeviceType() == Input::PointerDeviceType::Mouse)
            {
                m_mousePosition = { x, y };
                BabylonNative::SetMousePosition(x, y);
            }
            else
            {
                if (auto touch = m_touchPositions.find(point.PointerId()); touch != m_touchPositions.end())
                {
                    touch->second = { x, y };
                }
                BabylonNative::SetTouchPosition(point.PointerId(), x, y);
            }
        }
        catch (const std::exception&)
        {
        }
    }

    void EngineViewComponent::OnPointerReleased(const Input::PointerRoutedEventArgs& args)
    {
        const auto point = args.GetCurrentPoint(m_tag);
        const auto properties = point.Properties();
        const auto position = point.Position();
        const auto x = static_cast<int32_t>(position.X * m_scale);
        const auto y = static_cast<int32_t>(position.Y * m_scale);
        const auto pointerId = point.PointerId();

        try
        {
            if (point.PointerDeviceType() == Input::PointerDeviceType::Mouse)
            {
                m_mousePosition = { x, y };
                const auto release = [&](uint32_t buttonId, bool isPressed) {
                    if (!isPressed && m_pressedMouseButtons.erase(buttonId) > 0)
                    {
                        BabylonNative::SetMouseButtonState(buttonId, false, x, y);
                    }
                };
                release(BabylonNative::LEFT_MOUSE_BUTTON_ID, properties.IsLeftButtonPressed());
                release(BabylonNative::MIDDLE_MOUSE_BUTTON_ID, properties.IsMiddleButtonPressed());
                release(BabylonNative::RIGHT_MOUSE_BUTTON_ID, properties.IsRightButtonPressed());
            }
            else
            {
                m_touchPositions.erase(pointerId);
                BabylonNative::SetTouchButtonState(pointerId, false, x, y);
            }
        }
        catch (const std::exception&)
        {
        }

        // Release capture only after the input is handled: ReleasePointerCapture raises PointerCaptureLost
        // synchronously, and ReleaseAllPointers must find nothing left to release.
        m_pressedPointers.erase(pointerId);
        if (m_pressedPointers.empty())
        {
            if (auto view = m_view.get())
            {
                view.ReleasePointerCapture(args.Pointer());
            }
        }
        args.Handled(true);
    }

    void EngineViewComponent::ReleaseAllPointers()
    {
        m_pressedPointers.clear();
        const auto mouseButtons = std::exchange(m_pressedMouseButtons, {});
        const auto touches = std::exchange(m_touchPositions, {});

        try
        {
            for (const auto buttonId : mouseButtons)
            {
                BabylonNative::SetMouseButtonState(buttonId, false, m_mousePosition.first, m_mousePosition.second);
            }
            for (const auto& [pointerId, position] : touches)
            {
                BabylonNative::SetTouchButtonState(pointerId, false, position.first, position.second);
            }
        }
        catch (const std::exception&)
        {
        }
    }

    void RegisterEngineViewComponent(const IReactPackageBuilder& packageBuilder) noexcept
    {
        BabylonReactNativeCodegen::RegisterEngineViewNativeComponent<EngineViewComponent>(packageBuilder, {});
    }
}

#endif
