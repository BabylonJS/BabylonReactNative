#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
mkdir -p "$root/Apps/NativeTests/Build"
trap 'adb logcat -d -v threadtime -s BRNNativeTests AndroidRuntime libc DEBUG > "$root/Apps/NativeTests/Build/android-logcat.log" || true' EXIT
cd "$root/Apps/Playground"
mkdir -p ../NativeTests/Build/assets
npx react-native bundle --config metro.native-tests.config.js --entry-file NativeSmokeTests.js \
  --platform android --dev false --bundle-output ../NativeTests/Build/assets/engine.js
cd android
./gradlew :babylonjs_react-native:connectedReleaseAndroidTest \
  -PnativeSmokeTests -PreactNativeArchitectures="${NATIVE_TEST_ABI:-x86_64}" --stacktrace
