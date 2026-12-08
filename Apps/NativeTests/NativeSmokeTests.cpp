#include "NativeSmokeTests.h"
#include "NativeArchiveProbe.h"

#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace NativeTests
{
    const char* Run()
    {
        bool caught{};
        try
        {
            ThrowNativeException();
        }
        catch (const std::invalid_argument&)
        {
            caught = true;
        }
        catch (...)
        {
            caught = false;
        }
        if (!caught)
        {
            return "Host did not catch the native archive's std::invalid_argument";
        }

        // These exceptions originate in libc++, not in the host or our probe.
        caught = false;
        try
        {
            (void)std::stoi("not a number");
        }
        catch (const std::invalid_argument&)
        {
            caught = true;
        }
        catch (...)
        {
            caught = false;
        }
        if (!caught)
        {
            return "Host did not catch libc++ std::invalid_argument";
        }

        caught = false;
        try
        {
            (void)std::stoi("999999999999999999999999999999999999999");
        }
        catch (const std::out_of_range&)
        {
            caught = true;
        }
        catch (...)
        {
            caught = false;
        }
        if (!caught)
        {
            return "Host did not catch libc++ std::out_of_range";
        }

        caught = false;
        try
        {
            (void)std::stoi("not a number");
        }
        catch (const std::exception&)
        {
            caught = true;
        }
        catch (...)
        {
            caught = false;
        }
        if (!caught)
        {
            return "Host did not catch libc++ through std::exception";
        }

        const auto object = MakeNativeObject();
        const auto* base = object.get();
        if (dynamic_cast<const Derived*>(base) == nullptr)
        {
            return "Cross-archive dynamic_cast failed";
        }
        if (typeid(*base) != typeid(Derived))
        {
            return "Cross-archive type_info mismatch";
        }
        return nullptr;
    }
}
