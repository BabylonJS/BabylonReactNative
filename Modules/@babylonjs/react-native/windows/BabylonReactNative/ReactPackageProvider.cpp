#include "pch.h"
#include "ReactPackageProvider.h"
#if __has_include("ReactPackageProvider.g.cpp")
#include "ReactPackageProvider.g.cpp"
#endif

#include "NativeModules.h"
#include "BabylonModule.h"
#ifdef RNW_NEW_ARCH
#include "EngineViewComponent.h"
#else
#include "EngineViewManager.h"
#endif

using namespace winrt::Microsoft::ReactNative;

namespace winrt::BabylonReactNative::implementation {

void ReactPackageProvider::CreatePackage(IReactPackageBuilder const &packageBuilder) noexcept
{
#ifdef RNW_NEW_ARCH
  // New architecture (Fabric): BabylonModule is exposed as a TurboModule and EngineView as a Composition component.
  AddAttributedModules(packageBuilder, true);
  RegisterEngineViewComponent(packageBuilder);
#else
  AddAttributedModules(packageBuilder);

  // Different module providers exist, we could look into codegen to make sure that javascript interfaces map 1:1 with constructed modules at compile time
  packageBuilder.AddModule(L"BabylonModule", MakeModuleProvider<BabylonModule>());
  packageBuilder.AddViewManager(L"EngineViewManager", []() { return winrt::make<EngineViewManager>(); });
#endif
}

} // namespace winrt::BabylonReactNative::implementation
