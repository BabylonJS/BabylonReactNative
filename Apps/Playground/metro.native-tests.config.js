const path = require("path");
const { getDefaultConfig, mergeConfig } = require("@react-native/metro-config");

module.exports = mergeConfig(getDefaultConfig(__dirname), {
  watchFolders: [
    path.dirname(require.resolve("@babylonjs/react-native/package.json")),
    path.resolve(__dirname, "../NativeTests"),
  ],
  resolver: {
    nodeModulesPaths: [path.resolve(__dirname, "node_modules")],
    resolveRequest(context, moduleName, platform) {
      if (moduleName === "react-native") {
        return {
          type: "sourceFile",
          filePath: path.resolve(__dirname, "../NativeTests/react-native.js"),
        };
      }
      return context.resolveRequest(context, moduleName, platform);
    },
  },
  serializer: {
    getModulesRunBeforeMainModule: () => [],
    getPolyfills: () => [],
  },
});
