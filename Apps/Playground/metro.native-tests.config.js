const path = require("path");
const { getDefaultConfig, mergeConfig } = require("@react-native/metro-config");

const htmlInCanvasModule = path.join(
  path.dirname(require.resolve("@babylonjs/core/package.json")),
  "Materials", "Textures", "HTML", "htmlInCanvasPolyfill.js"
);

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
      const resolved = context.resolveRequest(context, moduleName, platform);
      if (resolved.type === "sourceFile" && resolved.filePath === htmlInCanvasModule) {
        return {
          type: "sourceFile",
          filePath: path.resolve(__dirname, "../NativeTests/htmlInCanvasPolyfill.js"),
        };
      }
      return resolved;
    },
  },
  serializer: {
    getModulesRunBeforeMainModule: () => [],
    getPolyfills: () => [],
  },
});
