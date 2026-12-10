#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
tests="$root/Apps/NativeTests"
build_dir="${NATIVE_TEST_BUILD_DIR:-$tests/Build/iOS}"
result_dir="${NATIVE_TEST_RESULT_DIR:-$tests/Build}"
mkdir -p "$result_dir"
rm -f "$result_dir/ios-result.txt"
cd "$root/Apps/Playground"
module="$(node -p "require('path').dirname(require.resolve('@babylonjs/react-native/package.json'))")"

platform=SIMULATOR64
if [[ "$(uname -m)" == arm64 ]]; then
  platform=SIMULATORARM64
fi
cmake -S "$module/ios" -B "$build_dir" -G Xcode \
  -DPLATFORM="$platform" -DBABYLON_REACT_NATIVE_TESTS_DIR="$tests" "$@"
cmake --build "$build_dir" --config Release --target BabylonNativeSmokeTests -- \
  -quiet -sdk iphonesimulator CODE_SIGNING_ALLOWED=NO

device="$(xcrun simctl create BabylonNativeSmokeTests com.apple.CoreSimulator.SimDeviceType.iPhone-16)"
console_pid=
cleanup() {
  xcrun simctl terminate "$device" org.babylonjs.NativeSmokeTests || true
  if [[ -n "$console_pid" ]]; then
    kill "$console_pid" 2>/dev/null || true
    wait "$console_pid" || true
  fi
  xcrun simctl shutdown "$device" || true
  xcrun simctl delete "$device"
}
trap cleanup EXIT
xcrun simctl boot "$device"
xcrun simctl bootstatus "$device" -b
app="$(find "$build_dir" -name BabylonNativeSmokeTests.app -type d -print -quit)"
test -n "$app"
xcrun simctl install "$device" "$app"
data="$(xcrun simctl get_app_container "$device" org.babylonjs.NativeSmokeTests data)"
timeout_seconds=600
launch_started=$SECONDS
xcrun simctl launch --console "$device" org.babylonjs.NativeSmokeTests > "$result_dir/ios-console.log" 2>&1 &
console_pid=$!

while true; do
  if [[ -f "$data/Documents/native-smoke-tests.txt" ]]; then
    cat "$result_dir/ios-console.log"
    cat "$data/Documents/native-smoke-tests.txt" | tee "$result_dir/ios-result.txt"
    grep -q '^PASS:' "$result_dir/ios-result.txt"
    exit $?
  fi
  if ! kill -0 "$console_pid" 2>/dev/null; then
    cat "$result_dir/ios-console.log"
    echo "Native test host exited without a result." >&2
    exit 1
  fi
  if ((SECONDS - launch_started >= timeout_seconds)); then
    break
  fi
  sleep 1
done
cat "$result_dir/ios-console.log"
echo "Native test host timed out after $((SECONDS - launch_started)) seconds waiting for a result." >&2
exit 1
