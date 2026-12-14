
/*
 * This file is auto-generated from a NativeModule spec file in js.
 *
 * This is a C++ Spec class that should be used with MakeTurboModuleProvider to register native modules
 * in a way that also verifies at compile time that the native module matches the interface required
 * by the TurboModule JS spec.
 */
#pragma once
// clang-format off


#include <NativeModules.h>
#include <tuple>

namespace BabylonReactNativeCodegen {

struct BabylonModuleSpec : winrt::Microsoft::ReactNative::TurboModuleSpec {
  static constexpr auto methods = std::tuple{
      Method<void(Promise<void>) noexcept>{0, L"initialize"},
      Method<void(Promise<void>) noexcept>{1, L"resetView"},
  };

  template <class TModule>
  static constexpr void ValidateModule() noexcept {
    constexpr auto methodCheckResults = CheckMethods<TModule, BabylonModuleSpec>();

    REACT_SHOW_METHOD_SPEC_ERRORS(
          0,
          "initialize",
          "    REACT_METHOD(initialize) void initialize(::React::ReactPromise<void> &&result) noexcept { /* implementation */ }\n"
          "    REACT_METHOD(initialize) static void initialize(::React::ReactPromise<void> &&result) noexcept { /* implementation */ }\n");
    REACT_SHOW_METHOD_SPEC_ERRORS(
          1,
          "resetView",
          "    REACT_METHOD(resetView) void resetView(::React::ReactPromise<void> &&result) noexcept { /* implementation */ }\n"
          "    REACT_METHOD(resetView) static void resetView(::React::ReactPromise<void> &&result) noexcept { /* implementation */ }\n");
  }
};

} // namespace BabylonReactNativeCodegen
