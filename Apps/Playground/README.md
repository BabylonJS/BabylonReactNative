# BabylonReactNative Playground App

This is a new example app for BabylonReactNative, based on `react-native-test-app`.

To run it (on an Android device):

1. `npm i`
2. `npm run android`

(assuming that you have your setup working for running [RN Android apps on device](https://reactnative.dev/docs/running-on-device?platform=android))

The Android test app uses ARCore SDK 1.56.0, configured through `ext.arcoreVersion` in `android/build.gradle`. This overrides the BabylonReactNative module's default for the Playground only.

React Native Windows is pinned to 0.81.35 in both Playground manifests to match its published NuGet packages. Keep this exact pin and both lockfiles in sync when updating RNW; installing the packaged BabylonReactNative artifact must not select a newer npm-only RNW release.

## Metro

Run `npm start` from this directory. The configuration uses `@react-native/metro-config` directly: `@rnx-kit/metro-config` 2.1.0 is incompatible with Metro 0.83.7's `exclusionList` default export. The local Babylon module is watched for changes. Its imports of its peer dependencies (React, React Native, Babylon.js and `react-native-permissions`, read from the module's `peerDependencies`) and of Metro-injected `@babel/runtime` helpers resolve from the app, so the symlinked module doesn't bundle duplicate copies. Its own dependencies, such as `semver` and `base-64`, and relative imports still resolve from the module, so it gets the versions it declares. Windows bundles retain the `react-native` to `react-native-windows` mapping and native initialization module previously supplied by the wrapper.

## iOS

Use the [repository setup instructions](../../README.md#preparing-a-new-repo), then run `pod install` in `ios` and open `ios/BRNPlayground.xcworkspace`. See [React Native architecture](../../Modules/@babylonjs/react-native/README.md#react-native-architecture) for selecting the legacy or New Architecture.

The scaling slider uses a Fabric-only iOS implementation and is hidden when running the Playground with the legacy architecture.

The Podfile uses the `react-native-test-app` `post_install` callback, preserving React Native's own post-install setup. It raises pod deployment targets below iOS 16.0 (including `RNPermissions` privacy bundles) to 16.0 and overrides only `fmt` to C++17. These settings avoid Xcode 27's unsupported deployment-target errors and fmt 11.0.2's C++20 `consteval` failure. Higher deployment targets and other pods' C++ settings are preserved. Rerun `pod install` after pulling these changes; the native Xcode build still requires macOS and Xcode.

## Configuration regression tests

From this directory, run `npm test -- --runInBand` for the Playground and Metro resolver tests. With Ruby installed, run `ruby ios/Podfile.test.rb` to check the pod build-setting overrides without CocoaPods or Xcode. These tests do not replace a native iOS build.
