#pragma once

#include <BabylonNative.h>

#include <memory>
#include <string>

namespace NativeTests
{
    using RuntimeFactory = std::unique_ptr<facebook::jsi::Runtime> (*)();

    void Run(BabylonNative::WindowType window, RuntimeFactory makeRuntime, const std::string& engineScript);
}
