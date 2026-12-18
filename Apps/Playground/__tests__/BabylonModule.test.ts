const mockInitialize = jest.fn();
const mockGetNativeModule = jest.fn();
const mockCheck = jest.fn();
const mockSetLevel = jest.fn();

jest.mock("../../../Modules/@babylonjs/react-native/spec/NativeBabylonModule", () => mockGetNativeModule());
const libraryPath = require("node:path").dirname(require.resolve("../../../Modules/@babylonjs/react-native/package.json"));

const originalNavigator = Object.getOwnPropertyDescriptor(global, "navigator");
const runtime = global as typeof global & {
  nativeCallSyncHook?: () => void;
  _native?: { enablePerformanceLogging: jest.Mock; disablePerformanceLogging: jest.Mock };
};
const originalSyncHook = runtime.nativeCallSyncHook;
const originalNative = Object.getOwnPropertyDescriptor(global, "_native");

function importBindings() {
  let bindings!: typeof import("../../../Modules/@babylonjs/react-native/BabylonModule");
  class Tools {
    static PerformanceNoneLogLevel = 0;
    static set PerformanceLogLevel(level: number) {
      mockSetLevel(level);
      if (!runtime._native) {
        throw new ReferenceError("_native is not defined");
      }
      if (level === Tools.PerformanceNoneLogLevel) {
        runtime._native.disablePerformanceLogging();
      } else {
        runtime._native.enablePerformanceLogging(level);
      }
    }
  }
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
      Tools,
    }));
    require("../../../Modules/@babylonjs/react-native/EngineHook");
    bindings = require("../../../Modules/@babylonjs/react-native/BabylonModule");
  });
  return { ...bindings, Tools };
}

beforeEach(() => {
  jest.resetModules();
  jest.clearAllMocks();
  runtime.nativeCallSyncHook = jest.fn();
  delete runtime._native;
  Object.defineProperty(global, "navigator", { configurable: true, value: { mediaDevices: { getUserMedia: jest.fn() } } });
  mockGetNativeModule.mockReturnValue({
    __esModule: true,
    default: { initialize: mockInitialize },
  });
  mockInitialize.mockReset().mockResolvedValue(undefined);
  mockCheck.mockResolvedValue("granted");
});

afterEach(() => {
  if (originalNative) {
    Object.defineProperty(global, "_native", originalNative);
  } else {
    delete runtime._native;
  }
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

it("applies only the latest pending performance level once after native initialization", async () => {
  const { ensureInitialized, Tools } = importBindings();
  const tracing = { enablePerformanceLogging: jest.fn(), disablePerformanceLogging: jest.fn() };
  mockInitialize.mockImplementation(async () => {
    runtime._native = tracing;
  });

  Tools.PerformanceLogLevel = 1;
  Tools.PerformanceLogLevel = 2;
  expect(mockSetLevel).not.toHaveBeenCalled();
  expect(mockInitialize).not.toHaveBeenCalled();

  await Promise.all([ensureInitialized(), ensureInitialized()]);
  expect(mockSetLevel).toHaveBeenCalledTimes(1);
  expect(tracing.enablePerformanceLogging).toHaveBeenCalledTimes(1);
  expect(tracing.enablePerformanceLogging).toHaveBeenCalledWith(2);

  Tools.PerformanceLogLevel = Tools.PerformanceNoneLogLevel;
  expect(tracing.disablePerformanceLogging).toHaveBeenCalledTimes(1);
});

it("keeps a pending logging request through a failed initialization", async () => {
  const { ensureInitialized, Tools } = importBindings();
  mockInitialize.mockRejectedValueOnce(new Error("initialization failed"));
  Tools.PerformanceLogLevel = 1;
  await expect(ensureInitialized()).rejects.toThrow("initialization failed");
  expect(mockSetLevel).not.toHaveBeenCalled();

  runtime._native = { enablePerformanceLogging: jest.fn(), disablePerformanceLogging: jest.fn() };
  await ensureInitialized();
  expect(runtime._native.enablePerformanceLogging).toHaveBeenCalledWith(1);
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

  const replacement = jest.fn();
  mediaDevices.getUserMedia = replacement;
  await ensureInitialized();
  expect(mediaDevices.getUserMedia).toBe(replacement);
});

it("does not wrap an existing camera API if initialization leaves it unchanged", async () => {
  const getUserMedia = navigator.mediaDevices.getUserMedia;
  const { ensureInitialized } = importBindings();
  await ensureInitialized();
  expect(navigator.mediaDevices.getUserMedia).toBe(getUserMedia);
});
