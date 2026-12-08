#include "NativeSmokeTests.h"
#include "NativeArchiveProbe.h"

#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace NativeTests
{
    namespace
    {
        void Require(bool condition, const char* message)
        {
            if (!condition)
            {
                throw std::runtime_error{message};
            }
        }
    }

    void Run()
    {
        bool caught{};
        // These exceptions originate in libc++, not in the host or our probe.
        try
        {
            (void)std::stoi("not a number");
        }
        catch (const std::invalid_argument&)
        {
            caught = true;
        }
        Require(caught, "Host did not catch libc++ std::invalid_argument");

        caught = false;
        try
        {
            (void)std::stoi("999999999999999999999999999999999999999");
        }
        catch (const std::out_of_range&)
        {
            caught = true;
        }
        Require(caught, "Host did not catch libc++ std::out_of_range");

        caught = false;
        try
        {
            (void)std::stoi("not a number");
        }
        catch (const std::exception&)
        {
            caught = true;
        }
        Require(caught, "Host did not catch libc++ through std::exception");

        caught = false;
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
        Require(caught, "Host did not catch the native archive's std::invalid_argument");

        const auto object = MakeNativeObject();
        const auto* base = object.get();
        Require(dynamic_cast<const Derived*>(base) != nullptr, "Cross-archive dynamic_cast failed");
        Require(typeid(*base) == typeid(Derived), "Cross-archive type_info mismatch");
    }
}
