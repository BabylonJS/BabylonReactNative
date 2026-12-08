const mockCommands = { takeSnapshot: jest.fn() };
const mockComponent = "EngineView";
let mockSpecModuleLoads = 0;

jest.mock("../../../Modules/@babylonjs/react-native/spec/EngineViewNativeComponent", () => {
  mockSpecModuleLoads += 1;
  return {
    __esModule: true,
    default: mockComponent,
    Commands: mockCommands,
  };
});

describe("NativeEngineView module cache", () => {
  afterEach(() => {
    delete (global as any).EngineViewSpec;
  });

  it("loads the codegen spec once across duplicate package bundles", () => {
    let first: typeof import("../../../Modules/@babylonjs/react-native/NativeEngineView");
    jest.isolateModules(() => {
      first = require("../../../Modules/@babylonjs/react-native/NativeEngineView");
    });

    let second: typeof import("../../../Modules/@babylonjs/react-native/NativeEngineView");
    jest.isolateModules(() => {
      second = require("../../../Modules/@babylonjs/react-native/NativeEngineView");
    });

    expect(mockSpecModuleLoads).toBe(1);
    expect(second!.NativeEngineView).toBe(first!.NativeEngineView);
    expect(second!.NativeEngineViewCommands).toBe(first!.NativeEngineViewCommands);
  });
});
