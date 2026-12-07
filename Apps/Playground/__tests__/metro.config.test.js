const path = require("path");

jest.mock("@react-native/metro-config", () => ({
  getDefaultConfig: () => ({
    resolver: { platforms: ["android", "ios"] },
    serializer: { getModulesRunBeforeMainModule: () => [] },
  }),
  mergeConfig: (defaults, config) => ({ ...defaults, ...config }),
}));

const config = require("../metro.config");
const nativeTestsConfig = require("../metro.native-tests.config");
const appRoot = path.resolve(__dirname, "..");
const babylonRoot = path.dirname(
  require.resolve("@babylonjs/react-native/package.json")
);

describe("Playground Metro resolution", () => {
  it.each([
    "react",
    "react-native",
    "@babylonjs/core",
    "@babylonjs/core/Engines",
    "react-native-permissions",
    "@babel/runtime/helpers/interopRequireDefault",
  ])(
    "resolves %s from the app when imported by the linked module",
    (moduleName) => {
      const resolveRequest = jest.fn().mockReturnValue({ type: "sourceFile" });
      const context = {
        originModulePath: path.join(babylonRoot, "NativeEngine.js"),
        resolveRequest,
      };

      expect(
        config.resolver.resolveRequest(context, moduleName, "ios")
      ).toEqual({ type: "sourceFile" });
      expect(resolveRequest).toHaveBeenCalledWith(
        { ...context, originModulePath: path.join(appRoot, "index.js") },
        moduleName,
        "ios"
      );
      expect(context.originModulePath).toBe(
        path.join(babylonRoot, "NativeEngine.js")
      );
    }
  );

  it.each([
    [path.join(babylonRoot, "index.js"), "./NativeEngine"],
    [path.join(babylonRoot, "nested", "index.js"), "../NativeEngine"],
    [
      path.join(babylonRoot, "index.js"),
      path.join(babylonRoot, "NativeEngine.js"),
    ],
    [path.join(babylonRoot, "VersionValidation.js"), "semver"],
    [path.join(babylonRoot, "EngineHook.js"), "base-64"],
    [path.join(babylonRoot, "index.js"), "@babylonjs/core-other"],
    [path.join(appRoot, "App.tsx"), "react"],
    [path.join(`${babylonRoot}-other`, "index.js"), "react"],
  ])(
    "preserves the origin of %s importing %s",
    (originModulePath, moduleName) => {
      const resolveRequest = jest.fn();
      const context = { originModulePath, resolveRequest };

      config.resolver.resolveRequest(context, moduleName, "android");

      expect(resolveRequest).toHaveBeenCalledWith(
        context,
        moduleName,
        "android"
      );
    }
  );

  it.each([
    ["react-native", "react-native-windows"],
    [
      "react-native/Libraries/Core/InitializeCore",
      "react-native-windows/Libraries/Core/InitializeCore",
    ],
    ["react-native-permissions", "react-native-permissions"],
  ])("resolves %s as %s on Windows", (moduleName, expectedModuleName) => {
    const resolveRequest = jest.fn();
    const context = {
      originModulePath: path.join(babylonRoot, "EngineView.js"),
      resolveRequest,
    };

    config.resolver.resolveRequest(context, moduleName, "windows");

    expect(resolveRequest).toHaveBeenCalledWith(
      { ...context, originModulePath: path.join(appRoot, "index.js") },
      expectedModuleName,
      "windows"
    );
  });

  it("substitutes only Babylon's browser polyfill in the native smoke bundle", () => {
    const htmlDirectory = path.join(
      path.dirname(require.resolve("@babylonjs/core/package.json")),
      "Materials", "Textures", "HTML"
    );
    const moduleName = "./htmlInCanvasPolyfill.js";
    const resolveRequest = jest.fn();
    const context = { resolveRequest, originModulePath: path.join(htmlDirectory, "index.js") };
    resolveRequest.mockReturnValueOnce({
      type: "sourceFile",
      filePath: path.join(htmlDirectory, moduleName),
    });
    expect(nativeTestsConfig.resolver.resolveRequest(context, moduleName, "ios")).toEqual({
      type: "sourceFile",
      filePath: path.resolve(appRoot, "../NativeTests/htmlInCanvasPolyfill.js"),
    });

    const otherModule = { type: "sourceFile", filePath: path.join(appRoot, moduleName) };
    resolveRequest.mockReturnValueOnce(otherModule);
    expect(nativeTestsConfig.resolver.resolveRequest(context, moduleName, "android")).toBe(otherModule);
  });
});
