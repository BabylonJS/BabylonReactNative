#pragma once

#ifdef RNW_NEW_ARCH

#include "codegen/react/components/BabylonReactNativeSpec/EngineView.g.h"

#include <map>
#include <set>
#include <utility>

namespace winrt::BabylonReactNative::implementation
{
    // Fabric (new architecture) implementation of the EngineView component.
    // Babylon Native renders into an offscreen D3D11 render target that is copied into a Composition drawing surface.
    struct EngineViewComponent : winrt::implements<EngineViewComponent, winrt::Windows::Foundation::IInspectable>,
                                 BabylonReactNativeCodegen::BaseEngineView<EngineViewComponent>
    {
        ~EngineViewComponent();

        void Initialize(const winrt::Microsoft::ReactNative::ComponentView& view) noexcept override;
        winrt::Microsoft::UI::Composition::Visual CreateVisual(const winrt::Microsoft::ReactNative::ComponentView& view) noexcept override;
        void UpdateProps(
            const winrt::Microsoft::ReactNative::ComponentView& view,
            const winrt::com_ptr<BabylonReactNativeCodegen::EngineViewProps>& newProps,
            const winrt::com_ptr<BabylonReactNativeCodegen::EngineViewProps>& oldProps) noexcept override;
        void UpdateLayoutMetrics(
            const winrt::Microsoft::ReactNative::ComponentView& view,
            const winrt::Microsoft::ReactNative::LayoutMetrics& newLayoutMetrics,
            const winrt::Microsoft::ReactNative::LayoutMetrics& oldLayoutMetrics) noexcept override;
        void HandleTakeSnapshotCommand() noexcept override;

    private:
        void StartRendering();
        void StopRendering();
        void OnTick();
        void EnsureRenderTarget();
        bool UpdateBabylonView();
        void PresentToSurface();

        void OnPointerPressed(const winrt::Microsoft::ReactNative::Composition::Input::PointerRoutedEventArgs& args);
        void OnPointerMoved(const winrt::Microsoft::ReactNative::Composition::Input::PointerRoutedEventArgs& args);
        void OnPointerReleased(const winrt::Microsoft::ReactNative::Composition::Input::PointerRoutedEventArgs& args);
        void ReleaseAllPointers();

        winrt::weak_ref<winrt::Microsoft::ReactNative::Composition::ComponentView> m_view{};
        int32_t m_tag{};
        HWND m_hwnd{};

        winrt::Microsoft::UI::Composition::CompositionGraphicsDevice m_graphicsDevice{ nullptr };
        winrt::Microsoft::UI::Composition::CompositionDrawingSurface m_surface{ nullptr };
        winrt::Microsoft::UI::Composition::SpriteVisual m_visual{ nullptr };

        winrt::com_ptr<ID3D11Texture2D> m_renderTarget{};
        winrt::com_ptr<ID3D11Texture2D> m_resolvedTexture{};
        winrt::com_ptr<ID3D11RenderTargetView> m_renderTargetView{};

        winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{ nullptr };

        float m_scale{ 1.0f };
        uint32_t m_width{};
        uint32_t m_height{};
        uint32_t m_targetWidth{};
        uint32_t m_targetHeight{};
        uint32_t m_sampleCount{ 1 };
        uint32_t m_targetSampleCount{};
        uint32_t m_targetRequestedSampleCount{};
        bool m_viewDirty{ true };

        std::set<uint32_t> m_pressedMouseButtons{};
        std::set<uint32_t> m_pressedPointers{};
        std::map<uint32_t, std::pair<int32_t, int32_t>> m_touchPositions{};
        std::pair<int32_t, int32_t> m_mousePosition{};

        winrt::event_token m_pointerPressedToken{};
        winrt::event_token m_pointerMovedToken{};
        winrt::event_token m_pointerReleasedToken{};
        winrt::event_token m_pointerCaptureLostToken{};
        winrt::event_token m_mountedToken{};
        winrt::event_token m_unmountedToken{};
        winrt::event_token m_destroyingToken{};
    };

    void RegisterEngineViewComponent(const winrt::Microsoft::ReactNative::IReactPackageBuilder& packageBuilder) noexcept;
}

#endif
