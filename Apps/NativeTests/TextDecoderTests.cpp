#include "TextDecoderTests.h"

#include <BabylonNative.h>
#if defined(__ANDROID__)
#include <hermes/hermes.h>
#else
#include <JSCRuntime.h>
#endif
#include <jsi/jsi.h>

#include <functional>
#include <memory>

namespace {
auto MakeRuntime() {
#if defined(__ANDROID__)
    return facebook::hermes::makeHermesRuntime();
#else
    return facebook::jsc::makeJSCRuntime();
#endif
}

struct DeinitializeBabylonNative {
    ~DeinitializeBabylonNative() {
        BabylonNative::Deinitialize();
    }
};
}

const char *NativeTests::RunTextDecoderTests() {
    try {
        {
            auto runtime = MakeRuntime();
            auto existingDecoder = facebook::jsi::Function::createFromHostFunction(
                *runtime,
                facebook::jsi::PropNameID::forAscii(*runtime, "TextDecoder"),
                0,
                [](facebook::jsi::Runtime &, const facebook::jsi::Value &, const facebook::jsi::Value *, size_t) {
                    return facebook::jsi::Value::undefined();
                });
            runtime->global().setProperty(*runtime, "TextDecoder", existingDecoder);
            runtime->global().setProperty(*runtime, "existingTextDecoder", existingDecoder);
            BabylonNative::Initialize(*runtime, [](std::function<void()> callback) {
                callback();
            });
            DeinitializeBabylonNative deinitialize;

            const auto result = runtime->evaluateJavaScript(
                std::make_shared<facebook::jsi::StringBuffer>(
                    "TextDecoder === existingTextDecoder"),
                "TextDecoderExisting.js");
            if (!result.getBool()) {
                return "BRN replaced an existing TextDecoder";
            }
        }

        auto runtime = MakeRuntime();
        DeinitializeBabylonNative deinitialize;
        runtime->global().setProperty(*runtime, "TextDecoder", facebook::jsi::Value::undefined());
        BabylonNative::Initialize(*runtime, [](std::function<void()> callback) {
            callback();
        });

        const auto result = runtime->evaluateJavaScript(
            std::make_shared<facebook::jsi::StringBuffer>(R"JS(
                (() => {
                    if (typeof TextDecoder !== "function") return false;
                    const decoder = new TextDecoder("utf-8", { fatal: false, ignoreBOM: false });
                    if (!(decoder instanceof TextDecoder) || decoder.decode() !== "") return false;
                    if (decoder.decode(new Uint8Array([0x48, 0x69])) !== "Hi") return false;
                    if (new TextDecoder("utf-16le").decode(new Uint8Array([0xff, 0xfe, 0x48, 0, 0x69, 0])) !== "Hi") return false;
                    for (const unsupportedCall of [
                        () => TextDecoder(),
                        () => new TextDecoder("utf-8", { fatal: true }),
                        () => new TextDecoder("utf-8", { ignoreBOM: true }),
                        () => decoder.decode(new Uint8Array([0x61]), { stream: true }),
                    ]) {
                        try {
                            unsupportedCall();
                            return false;
                        } catch (error) {
                            if (!(error instanceof TypeError)) return false;
                        }
                    }
                    return true;
                })()
            )JS"),
            "TextDecoderTests.js");

        return result.getBool() ? nullptr : "BRN TextDecoder registration or unsupported-option checks failed";
    } catch (...) {
        return "BRN TextDecoder initialization or decoding threw unexpectedly";
    }
}
