# Mobile native smoke tests

The source and package-validation iOS/Android CI jobs **run** these tests on a simulator/emulator, in Release builds. Test-only targets and dependencies are opt-in and are not shipped in the npm package.

Android CI follows BabylonNative's test setup: Ubuntu 24.04 with KVM acceleration and an API 33 `google_apis` x86_64 emulator. The pre-emulator Android build retries Maven Central HTTP 429 responses; instrumentation failures are not retried. The iOS host explicitly builds for the iOS Simulator SDK and destination.

Source-tree assembly corrects the pinned BabylonNative Node-API-JSI CMake paths to match its `Include` and `Source` directories on case-sensitive filesystems.

The same C++ tests exercise:

- `dynamic_cast` and `typeid` across a translation unit compiled into the actual `NativeEngine` archive, using that target's RTTI policy.
- Host catches of an archive-thrown `std::invalid_argument`, libc++-thrown `std::invalid_argument` and `std::out_of_range`, and a libc++ exception caught through `std::exception`.

The tests do not initialize an engine or load a JavaScript bundle. Android reports failures through JUnit instrumentation; iOS requires a fresh explicit PASS result from the installed test app.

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

To check the RTTI regression's sensitivity, configure a **fresh** iOS test build directory with `-DBABYLON_NATIVE_ENABLE_RTTI=OFF` added to the CMake command in `run-ios.sh`. The native archive probe must fail or crash rather than report PASS. The test host itself deliberately retains RTTI.
