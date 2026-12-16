#include <Babylon/Polyfills/TextDecoder.h>
#include <jsc/JSCRuntime.h>
#include <jsi/jsi.h>
#include <napi/env.h>

#include <stdexcept>

int main()
{
    auto runtime = facebook::jsc::makeJSCRuntime();
    auto env = Napi::Attach(*runtime);
    auto check = [&](const char* script) {
        auto result = runtime->evaluateJavaScript(
            std::make_shared<facebook::jsi::StringBuffer>(script), "TextDecoderTests.js");
        if (!result.getBool())
        {
            throw std::runtime_error(script);
        }
    };

    check("globalThis.TextDecoder = function Existing() {}; globalThis.existing = TextDecoder; true");
    Babylon::Polyfills::TextDecoder::Initialize(env);
    check("TextDecoder === existing");

    check("delete globalThis.TextDecoder; typeof TextDecoder === 'undefined'");
    Babylon::Polyfills::TextDecoder::Initialize(env);
    check("typeof TextDecoder === 'function' && new TextDecoder().decode(new Uint8Array([0,72,105,0]).subarray(1,3)) === 'Hi'");
    check("new TextDecoder('utf-16le').decode(new Uint8Array([0xff,0xfe,72,0,105,0])) === 'Hi'");
    check("(() => { try { new TextDecoder('gb18030'); return false; } catch { return true; } })()");

    Napi::Detach(env);
}
