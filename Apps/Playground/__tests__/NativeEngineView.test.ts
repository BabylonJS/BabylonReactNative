const mockSpecCommands = { takeSnapshot: jest.fn() };
let mockRegistrations = 0;

jest.mock("../../../Modules/@babylonjs/react-native/spec/EngineViewNativeComponent", () => {
  mockRegistrations += 1;
  return {
    __esModule: true,
    default: "EngineView",
    Commands: mockSpecCommands,
  };
});

type NativeEngineViewModule = typeof import("../../../Modules/@babylonjs/react-native/NativeEngineView");

function loadCurrentBundle(): NativeEngineViewModule {
  let module: NativeEngineViewModule;
  jest.isolateModules(() => {
    module = require("../../../Modules/@babylonjs/react-native/NativeEngineView");
  });
  return module!;
}

// Mirrors NativeEngineView.tsx from releases before the codegen spec.
function loadLegacyBundle(): unknown {
  const g = global as any;
  return g.EngineView || (g.EngineView = (mockRegistrations += 1, "LegacyEngineView"));
}

describe("NativeEngineView registration", () => {
  beforeEach(() => {
    mockRegistrations = 0;
  });

  afterEach(() => {
    delete (global as any).EngineView;
    delete (global as any).EngineViewCommands;
  });

  it("registers once across duplicate copies of this version", () => {
    const first = loadCurrentBundle();
    const second = loadCurrentBundle();

    expect(mockRegistrations).toBe(1);
    expect(second.NativeEngineView).toBe(first.NativeEngineView);
    expect(second.NativeEngineViewCommands).toBe(mockSpecCommands);
  });

  it("reuses a component registered by an older bundle", () => {
    const legacy = loadLegacyBundle();
    const current = loadCurrentBundle();

    expect(mockRegistrations).toBe(1);
    expect(current.NativeEngineView).toBe(legacy);
    expect(current.NativeEngineViewCommands).not.toBe(mockSpecCommands);
    expect(typeof current.NativeEngineViewCommands.takeSnapshot).toBe("function");
  });

  it("shares its component with an older bundle loaded later", () => {
    const current = loadCurrentBundle();
    const legacy = loadLegacyBundle();

    expect(mockRegistrations).toBe(1);
    expect(legacy).toBe(current.NativeEngineView);
  });
});
