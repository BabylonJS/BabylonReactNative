const path = require("path");

const { getDefaultConfig, mergeConfig } = require("@react-native/metro-config");
const babylonRoot = path.dirname(
  require.resolve("@babylonjs/react-native/package.json")
);
const defaultConfig = getDefaultConfig(__dirname);
// Babel helpers are injected by Metro's transform, so they also come from the app.
const sharedPackages = new Set([
  ...Object.keys(require(path.join(babylonRoot, "package.json")).peerDependencies),
  "@babel/runtime",
]);

function getPackageName(moduleName) {
  const segments = moduleName.split("/");
  return moduleName.startsWith("@")
    ? segments.slice(0, 2).join("/")
    : segments[0];
}

module.exports = mergeConfig(defaultConfig, {
  resolver: {
    platforms: [...defaultConfig.resolver.platforms, "windows"],
    resolveRequest: (context, moduleName, platform) => {
      // @babylonjs/core 9.38's htmlInCanvasPolyfill.js calls import() with a non-literal specifier,
      // which Metro rejects ("Invalid call ... import(specifier)") when bundling on every platform and
      // architecture. Apps that import the @babylonjs/core barrel need the same redirect; see the module README.
      if (
        moduleName.endsWith("/htmlInCanvasPolyfill.js") &&
        context.originModulePath.includes(`${path.sep}@babylonjs${path.sep}core${path.sep}`)
      ) {
        return {
          type: "sourceFile",
          filePath: path.join(__dirname, "metro-shims", "htmlInCanvasPolyfill.js"),
        };
      }
      const relativePath = path.relative(babylonRoot, context.originModulePath);
      if (
        !relativePath.startsWith(`..${path.sep}`) &&
        !path.isAbsolute(relativePath) &&
        sharedPackages.has(getPackageName(moduleName))
      ) {
        // Resolve the linked module's peers from the app so they are not duplicated;
        // its own dependencies keep resolving from the module.
        context = {
          ...context,
          originModulePath: path.join(__dirname, "index.js"),
        };
      }
      if (
        platform === "windows" &&
        (moduleName === "react-native" ||
          moduleName.startsWith("react-native/"))
      ) {
        moduleName = moduleName.replace("react-native", "react-native-windows");
      }
      return context.resolveRequest(context, moduleName, platform);
    },
  },
  serializer: {
    getModulesRunBeforeMainModule: () => [
      ...defaultConfig.serializer.getModulesRunBeforeMainModule(),
      require.resolve("react-native-windows/Libraries/Core/InitializeCore"),
    ],
  },
  transformer: {
    getTransformOptions: async () => ({
      transform: {
        experimentalImportSupport: false,
        inlineRequires: false,
      },
    }),
  },
  watchFolders: [babylonRoot],
});
