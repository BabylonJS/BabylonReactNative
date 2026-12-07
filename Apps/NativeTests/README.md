# Mobile native smoke tests

The source and package-validation iOS/Android CI jobs **run** these tests on a simulator/emulator, in Release builds. Test-only targets and dependencies are opt-in and are not shipped in the npm package.

Android CI follows BabylonNative's test setup: Ubuntu 24.04 with KVM acceleration and an API 33 `google_apis` x86_64 emulator. The pre-emulator Android build retries Maven Central HTTP 429 responses; instrumentation failures are not retried. The iOS host links CoreVideo for the native camera/XR archives and explicitly builds for the iOS Simulator SDK and destination, as in BabylonNative's mobile test build.

The smoke-test Metro config replaces the browser-only HTML-in-Canvas polyfill, whose dynamic import Metro cannot bundle. The standalone host does not provide a DOM.

Source-tree assembly corrects the pinned BabylonNative Node-API-JSI CMake paths to match its `Include` and `Source` directories on case-sensitive filesystems.

The same C++ tests exercise:

- `dynamic_cast` and `typeid` across a translation unit compiled into the actual `NativeEngine` archive, using that target's RTTI policy.
- Host catches of an archive-thrown `std::invalid_argument`, libc++-thrown `std::invalid_argument` and `std::out_of_range`, and a libc++ exception caught through `std::exception`.
- BRN initialization, JSI host-object access, repeated initialization preserving the module, and the graphics initialization promise.
- Twenty rapid `ReactNativeEngine` create/render/dispose cycles, with a scene containing a box, shadows and glow. Each engine must submit commands and render three ready frames.

The last check targets [#773](https://github.com/BabylonJS/BabylonReactNative/issues/773). It uses the real `ReactNativeEngine.ts` lifecycle and does **not** await its asynchronous `resetView` before starting the next engine. The standalone host substitutes only the legacy bridge calls with a JS-thread initializer and a render-thread reset queue. It does not mount React components or reproduce React Native's complete view scheduling, and a passing run cannot rule out the original UI race. iOS uses JavaScriptCore; Android uses Hermes.

A 120-second native watchdog terminates the **process** on a deadlock, including one blocked inside `SubmitCommands` or teardown. A JavaScript timer alone cannot detect that failure. Android reports failures through JUnit instrumentation; iOS requires a fresh explicit PASS result from the installed test app. Crashes, missing results and timeouts fail CI.

## Known gating failure

The Android emulator and iOS simulator have passed the RTTI and initialization checks and rendered the first engine's scene, but stalled during the second rapid engine creation. An Android control run that awaited each previous reset completed all twenty cycles. The rapid-recreation regression is intentionally gating, not skipped or marked as an expected failure. The exact `SubmitCommands` stack from #773 has not been confirmed.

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

The Android script defaults to `x86_64`; set `NATIVE_TEST_ABI=arm64-v8a` for an ARM device. On Windows, run the bundle command from `run-android.sh` in `Apps/Playground`, then its Gradle command with `gradlew.bat` from `Apps/Playground/android`.

To check the RTTI regression's sensitivity, configure a **fresh** iOS test build directory with `-DBABYLON_NATIVE_ENABLE_RTTI=OFF` added to the CMake command in `run-ios.sh`. The native archive probe must fail or crash rather than report PASS. The test host itself deliberately retains RTTI.
