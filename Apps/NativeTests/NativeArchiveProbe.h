#pragma once

#include <memory>

namespace NativeTests
{
    struct Base
    {
        virtual ~Base() = default;
    };

    struct Derived final : Base
    {
    };

    std::unique_ptr<Base> MakeNativeObject();
    void ThrowNativeException();
}
