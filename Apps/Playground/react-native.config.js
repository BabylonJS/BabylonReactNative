const project = (() => {
  try {
    const { configureProjects } = require("react-native-test-app");
    return configureProjects({
      android: {
        sourceDir: "android",
      },
      ios: {
        sourceDir: "ios",
      },
      windows: {
        sourceDir: "windows",
        solutionFile: "windows/Playground.sln",
      },
    });
  } catch (_) {
    return undefined;
  }
})();

// Mirrors generate-windows-test-app.mjs: the Windows test app uses Fabric unless BABYLON_RN_WINDOWS_ARCH=paper.
const windowsFabric = process.env.BABYLON_RN_WINDOWS_ARCH !== "paper";

module.exports = {
  ...(project ? { project } : undefined),
  ...(windowsFabric
    ? {
        dependencies: {
          // The slider's Windows implementation is UWP/Paper-only and cannot be linked into the Fabric (Win32) test app.
          "@react-native-community/slider": {
            platforms: {
              windows: null,
            },
          },
        },
      }
    : undefined),
};
