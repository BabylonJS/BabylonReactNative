#pragma once

#include <jsi/jsi.h>

#if defined(_WIN32)
#include <winapifamily.h>
#endif

#if defined(__APPLE__)
#include <MetalKit/MTKView.h>
#elif defined(ANDROID)
#include <android/native_window.h>
#elif WINAPI_FAMILY == WINAPI_FAMILY_APP
#include <winrt/Windows.UI.Xaml.Controls.h>
#elif defined(_WIN32)
#define BABYLON_REACT_NATIVE_WIN32_BACK_BUFFER 1
struct HWND__;
struct ID3D11Device;
struct ID3D11RenderTargetView;
#endif

namespace BabylonNative
{
    #if defined(__APPLE__)
        using WindowType = MTKView*;
    #elif defined(ANDROID)
        using WindowType = ANativeWindow*;
    #elif WINAPI_FAMILY == WINAPI_FAMILY_APP
        using WindowType = winrt::Windows::UI::Xaml::Controls::SwapChainPanel;
    #elif defined(BABYLON_REACT_NATIVE_WIN32_BACK_BUFFER)
        // Win32 (React Native Windows new architecture): Babylon Native renders into a render target owned by the host view.
        struct WindowType
        {
            // Top level window, only used to query the DPI.
            HWND__* Window{};
            // Device that owns BackBuffer. It must be the same for every view.
            ID3D11Device* Device{};
            ID3D11RenderTargetView* BackBuffer{};
        };
    #else
        #error Unsupported platform
    #endif

    using Dispatcher = std::function<void(std::function<void()>)>;

    void Initialize(facebook::jsi::Runtime& jsiRuntime, Dispatcher jsDispatcher);
    void Deinitialize();

    void UpdateView(WindowType window, size_t width, size_t height);
    void UpdateMSAA(uint8_t value);
    void UpdateAlphaPremultiplied(bool enabled);

    void RenderView();
    void ResetView();
    void SetMouseButtonState(uint32_t buttonId, bool isDown, int32_t x, int32_t y);
    void SetMousePosition(int32_t x, int32_t y);
    void SetTouchButtonState(uint32_t pointerId, bool isDown, int32_t x, int32_t y);
    void SetTouchPosition(uint32_t pointerId, int32_t x, int32_t y);

    bool IsXRActive();

#if defined(__APPLE__) || defined(ANDROID)
    void UpdateXRView(WindowType window);
#endif

    extern const uint32_t LEFT_MOUSE_BUTTON_ID;
    extern const uint32_t MIDDLE_MOUSE_BUTTON_ID;
    extern const uint32_t RIGHT_MOUSE_BUTTON_ID;
}
