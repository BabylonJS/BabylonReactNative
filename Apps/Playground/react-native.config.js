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
// When the variable is not set (e.g. autolink --check during the MSBuild build), infer the architecture
// from the generated solution, which references the app project under either UWP (Paper) or Win32 (Fabric).
const windowsFabric = (() => {
  const arch = process.env.BABYLON_RN_WINDOWS_ARCH;
  if (arch) {
    return arch !== "paper";
  }
  try {
    const solution = require("fs").readFileSync(require("path").join(__dirname, "windows", "Playground.sln"), "utf8");
    return !/[\\/]\.generated[\\/]windows[\\/]UWP[\\/]/.test(solution);
  } catch (_) {
    return true;
  }
})();

module.exports = {
  ...(project ? { project } : undefined),
  dependencies: {
    // Used only by the iOS/Android builds; keep its UWP implementation out of the Windows solution.
    "react-native-config": {
      platforms: {
        windows: null,
      },
    },
    ...(windowsFabric
      ? {
          // The slider's Windows implementation is UWP/Paper-only and cannot be linked into the Fabric (Win32) test app.
          "@react-native-community/slider": {
            platforms: {
              windows: null,
            },
          },
        }
      : undefined),
  },
};
