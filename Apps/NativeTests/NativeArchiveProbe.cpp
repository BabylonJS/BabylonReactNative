#include "NativeArchiveProbe.h"

#include <stdexcept>

// Compile this translation unit as part of NativeEngine, with its actual RTTI flags.
namespace NativeTests
{
    std::unique_ptr<Base> MakeNativeObject()
    {
        return std::make_unique<Derived>();
    }

    void ThrowNativeException()
    {
        throw std::invalid_argument{"Native archive exception"};
    }
}
