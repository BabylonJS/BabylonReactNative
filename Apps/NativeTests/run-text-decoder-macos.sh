#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
react="$root/Apps/Playground/node_modules/react-native/ReactCommon"
host="$root/Apps/Playground/node_modules/@babylonjs/react-native/shared/BabylonNative/Repo/Dependencies/JsRuntimeHost"
build="$root/Apps/NativeTests/Build"
mkdir -p "$build"

xcrun clang++ -std=c++20 -Wno-deprecated-declarations \
  -I"$react" -I"$react/jsi" -I"$host/Core/Node-API-JSI/Include" \
  -I"$host/Core/Foundation/Include" -I"$host/Polyfills/TextDecoder/Include" \
  "$root/Apps/NativeTests/TextDecoderTests.cpp" \
  "$react/jsi/jsi/jsi.cpp" "$react/jsc/JSCRuntime.cpp" \
  "$host/Core/Node-API-JSI/Source/env.cc" "$host/Polyfills/TextDecoder/Source/TextDecoder.cpp" \
  -framework JavaScriptCore -o "$build/TextDecoderTests"
"$build/TextDecoderTests"
echo "Native TextDecoder checks passed"
