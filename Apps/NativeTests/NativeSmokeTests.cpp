#include "NativeSmokeTests.h"
#include "NativeArchiveProbe.h"
#include "RetainedNativeObject.h"
#if defined(__APPLE__)
#include "TextDecoderTests.h"
#endif

#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace NativeTests {
const char *Run() {
  std::weak_ptr<int> first;
  std::weak_ptr<int> second;
  std::weak_ptr<int> current;
  {
    BabylonNative::RetainedNativeObject resources;
    auto resource = std::make_shared<int>(1);
    first = resource;
    resources.Update(resource);
    resources.Update(resource);
    resource = std::make_shared<int>(2);
    second = resource;
    resources.Update(resource);
    resource = std::make_shared<int>(3);
    current = resource;
    resources.Update(resource);
    resource.reset();
    if (first.expired() || second.expired() || current.expired()) {
      return "A graphics resource was released before frame completion";
    }
    resources.ReleaseRetired();
    if (!first.expired() || !second.expired() || current.expired()) {
      return "Graphics resources were not retired correctly";
    }
  }
  if (!current.expired()) {
    return "Current graphics resource outlived its owner";
  }
  {
    BabylonNative::RetainedNativeObject resources;
    auto resource = std::make_shared<int>(4);
    current = resource;
    resources.Update(resource);
    resources.Update({});
    resource.reset();
    if (current.expired()) {
      return "Clearing a graphics resource released it before frame completion";
    }
    resources.ReleaseRetired();
    if (!current.expired()) {
      return "Cleared graphics resource was not retired";
    }
  }

  bool caught{};
  try {
    ThrowNativeException();
  } catch (const std::invalid_argument &) {
    caught = true;
  } catch (...) {
    caught = false;
  }
  if (!caught) {
    return "Host did not catch the native archive's std::invalid_argument";
  }

  // These exceptions originate in libc++, not in the host or our probe.
  caught = false;
  try {
    (void)std::stoi("not a number");
  } catch (const std::invalid_argument &) {
    caught = true;
  } catch (...) {
    caught = false;
  }
  if (!caught) {
    return "Host did not catch libc++ std::invalid_argument";
  }

  caught = false;
  try {
    (void)std::stoi("999999999999999999999999999999999999999");
  } catch (const std::out_of_range &) {
    caught = true;
  } catch (...) {
    caught = false;
  }
  if (!caught) {
    return "Host did not catch libc++ std::out_of_range";
  }

  caught = false;
  try {
    (void)std::stoi("not a number");
  } catch (const std::exception &) {
    caught = true;
  } catch (...) {
    caught = false;
  }
  if (!caught) {
    return "Host did not catch libc++ through std::exception";
  }

  const auto object = MakeNativeObject();
  const auto *base = object.get();
  if (dynamic_cast<const Derived *>(base) == nullptr) {
    return "Cross-archive dynamic_cast failed";
  }
  if (typeid(*base) != typeid(Derived)) {
    return "Cross-archive type_info mismatch";
  }
#if defined(__APPLE__)
  if (const char *failure = RunTextDecoderTests()) {
    return failure;
  }
#endif
  return nullptr;
}
} // namespace NativeTests
