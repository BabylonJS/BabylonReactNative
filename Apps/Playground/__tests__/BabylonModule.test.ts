const mockInitialize = jest.fn();
const mockGetNativeModule = jest.fn();
const mockCheck = jest.fn();

jest.mock("../../../Modules/@babylonjs/react-native/spec/NativeBabylonModule", () => mockGetNativeModule());
const libraryPath = require("node:path").dirname(require.resolve("../../../Modules/@babylonjs/react-native/package.json"));

const originalNavigator = Object.getOwnPropertyDescriptor(global, "navigator");
const runtime = global as typeof global & { nativeCallSyncHook?: () => void };
const originalSyncHook = runtime.nativeCallSyncHook;

function importBindings() {
  let bindings!: typeof import("../../../Modules/@babylonjs/react-native/BabylonModule");
  jest.isolateModules(() => {
    jest.doMock(require.resolve("react-native", { paths: [libraryPath] }), () => ({
      Platform: { OS: "ios" },
    }));
    jest.doMock(require.resolve("react-native-permissions", { paths: [libraryPath] }), () => ({
      PERMISSIONS: { IOS: { CAMERA: "camera" }, ANDROID: { CAMERA: "camera" } },
      check: mockCheck,
    }));
    jest.doMock(require.resolve("@babylonjs/core", { paths: [libraryPath] }), () => ({
      NativeEngine: class {},
      WebXRSessionManager: class {},
      WebXRExperienceHelper: class {},
      Tools: class {
        static set PerformanceLogLevel(_level: number) {}
      },
    }));
    require("../../../Modules/@babylonjs/react-native/EngineHook");
    bindings = require("../../../Modules/@babylonjs/react-native/BabylonModule");
  });
  return bindings;
}

beforeEach(() => {
  jest.resetModules();
  jest.clearAllMocks();
  runtime.nativeCallSyncHook = jest.fn();
  Object.defineProperty(global, "navigator", { configurable: true, value: { mediaDevices: { getUserMedia: jest.fn() } } });
  mockGetNativeModule.mockReturnValue({
    __esModule: true,
    default: { initialize: mockInitialize },
  });
  mockInitialize.mockResolvedValue(undefined);
  mockCheck.mockResolvedValue("granted");
});

afterEach(() => {
  if (originalNavigator) {
    Object.defineProperty(global, "navigator", originalNavigator);
  } else {
    Reflect.deleteProperty(global, "navigator");
  }
  if (originalSyncHook) {
    runtime.nativeCallSyncHook = originalSyncHook;
  } else {
    delete runtime.nativeCallSyncHook;
  }
});

it("does not look up or initialize the native module on import", () => {
  importBindings();

  expect(mockGetNativeModule).not.toHaveBeenCalled();
  expect(mockInitialize).not.toHaveBeenCalled();
});

it("reports a missing native module only when initialization is requested", async () => {
  mockGetNativeModule.mockReturnValue({ __esModule: true, default: null });
  const { ensureInitialized } = importBindings();

  await expect(ensureInitialized()).rejects.toThrow("The BabylonModule native module could not be found");
});

it("initializes without getUserMedia when the native camera plugin is disabled", async () => {
  Object.defineProperty(global, "navigator", { configurable: true, value: {} });
  const { ensureInitialized } = importBindings();

  await expect(ensureInitialized()).resolves.toBe(true);
  expect(mockInitialize).toHaveBeenCalledTimes(1);
  expect(mockCheck).not.toHaveBeenCalled();
});

it("installs the permission check after native initialization without stacking wrappers", async () => {
  const mediaDevices = { getUserMedia: jest.fn().mockResolvedValue("stream") };
  const originalGetUserMedia = mediaDevices.getUserMedia;
  Object.defineProperty(global, "navigator", { configurable: true, value: {} });
  mockInitialize.mockImplementation(async () => {
    Object.assign(navigator, { mediaDevices });
  });
  const { ensureInitialized } = importBindings();

  await Promise.all([ensureInitialized(), ensureInitialized()]);

  const constraints = { video: true };
  await expect(mediaDevices.getUserMedia(constraints)).resolves.toBe("stream");
  expect(mockCheck).toHaveBeenCalledTimes(1);
  expect(originalGetUserMedia).toHaveBeenCalledWith(constraints);
  expect(originalGetUserMedia.mock.contexts[0]).toBe(mediaDevices);
});
