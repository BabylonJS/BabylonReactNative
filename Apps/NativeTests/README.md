# Mobile native smoke tests

The source and package-validation iOS/Android CI jobs **run** these tests on a simulator/emulator, in Release builds. Test-only targets and dependencies are opt-in and are not shipped in the npm package.

Android CI follows BabylonNative's test setup: Ubuntu 24.04 with KVM acceleration and an API 33 `google_apis` x86_64 emulator. Android package validation runs on both Paper and Fabric. The pre-emulator Android build retries Maven Central HTTP 429 responses; instrumentation failures are not retried. The iOS host builds with the iOS Simulator SDK.

The same C++ tests exercise:

- BRN's `BabylonNative::Initialize` registration of the native `TextDecoder` fallback on Android (Hermes) and iOS (JavaScriptCore), including preservation of an existing decoder, UTF-8/UTF-16 decoding and TypeErrors for unsupported `fatal`, `ignoreBOM`, and streaming options.
- `dynamic_cast` and `typeid` across a translation unit compiled into the actual `NativeEngine` archive, using that target's RTTI policy.
- Host catches of an archive-thrown `std::invalid_argument`, libc++-thrown `std::invalid_argument` and `std::out_of_range`, and a libc++ exception caught through `std::exception`.
- Retention and retirement of replaced graphics resources across multiple updates.

Android reports failures through JUnit instrumentation. The iOS runner waits up to 600 seconds from launch for a fresh result and requires an explicit PASS from the installed test app.

## Running

First follow the developer setup (`node setup_dev.js` from `Package`) and install the Playground's iOS pods when building iOS. The scripts use the module resolved by the Playground, so the same commands also test an installed npm artifact.

From the repository root on macOS, with Xcode and an iOS simulator runtime installed:

```sh
bash Apps/NativeTests/run-ios.sh
```

With an Android emulator or device connected and the Android SDK/NDK configured:

```sh
bash Apps/NativeTests/run-android.sh
```

The Android script defaults to `x86_64`; set `NATIVE_TEST_ABI=arm64-v8a` for an ARM device. On Windows, run the Gradle command from `run-android.sh` with `gradlew.bat` from `Apps/Playground/android`.

The test host is compiled with RTTI enabled. The iOS source CI also builds `NativeEngine` with `BABYLON_NATIVE_ENABLE_RTTI=OFF` in a fresh build directory and requires an explicit exception-matching failure from the host. A simulator timeout or a missing result does not satisfy this check.
