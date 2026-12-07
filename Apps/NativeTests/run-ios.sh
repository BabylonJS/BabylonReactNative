#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
tests="$root/Apps/NativeTests"
cd "$root/Apps/Playground"
mkdir -p "$tests/Build/assets"
npx react-native bundle --config metro.native-tests.config.js --entry-file NativeSmokeTests.js \
  --platform ios --dev false --bundle-output "$tests/Build/assets/engine.js"
module="$(node -p "require('path').dirname(require.resolve('@babylonjs/react-native/package.json'))")"

platform=SIMULATOR64
if [[ "$(uname -m)" == arm64 ]]; then
  platform=SIMULATORARM64
fi
cmake -S "$module/ios" -B "$tests/Build/iOS" -G Xcode \
  -DPLATFORM="$platform" -DBABYLON_REACT_NATIVE_TESTS_DIR="$tests"
cmake --build "$tests/Build/iOS" --config Release --target BabylonNativeSmokeTests -- \
  -quiet -sdk iphonesimulator -destination 'generic/platform=iOS Simulator' CODE_SIGNING_ALLOWED=NO

device="$(xcrun simctl create BabylonNativeSmokeTests com.apple.CoreSimulator.SimDeviceType.iPhone-16)"
console_pid=
cleanup() {
  xcrun simctl terminate "$device" org.babylonjs.NativeSmokeTests || true
  if [[ -n "$console_pid" ]]; then
    wait "$console_pid" || true
  fi
  xcrun simctl shutdown "$device" || true
  xcrun simctl delete "$device"
}
trap cleanup EXIT
xcrun simctl boot "$device"
xcrun simctl bootstatus "$device" -b
app="$(find "$tests/Build/iOS" -name BabylonNativeSmokeTests.app -type d -print -quit)"
test -n "$app"
xcrun simctl install "$device" "$app"
data="$(xcrun simctl get_app_container "$device" org.babylonjs.NativeSmokeTests data)"
xcrun simctl launch --console "$device" org.babylonjs.NativeSmokeTests > "$tests/Build/ios-console.log" 2>&1 &
console_pid=$!

for ((second=0; second<150; second++)); do
  if [[ -f "$data/Documents/native-smoke-tests.txt" ]]; then
    cat "$tests/Build/ios-console.log"
    cat "$data/Documents/native-smoke-tests.txt" | tee "$tests/Build/ios-result.txt"
    grep -q '^PASS:' "$tests/Build/ios-result.txt"
    exit $?
  fi
  if ! kill -0 "$console_pid" 2>/dev/null; then
    cat "$tests/Build/ios-console.log"
    echo "Native test host exited without a result." >&2
    exit 1
  fi
  sleep 1
done
cat "$tests/Build/ios-console.log"
echo "Native test host timed out (possible #773 deadlock)." >&2
exit 1
