jest.mock("@babylonjs/react-native", () => ({}));
jest.mock("@react-native-community/slider", () => () => null);
jest.mock("@babylonjs/core", () => ({}));

const originalTextDecoder = global.TextDecoder;

afterEach(() => {
  global.TextDecoder = originalTextDecoder;
  jest.resetModules();
  jest.dontMock("../textDecoderPolyfill");
});

it("loads the entry point and real loaders without a native TextDecoder", () => {
  global.TextDecoder = undefined;

  jest.isolateModules(() => {
    require("../index");
  });

  expect(typeof global.TextDecoder).toBe("function");
});

it("fails in the loader if the entry point does not install a decoder", () => {
  global.TextDecoder = undefined;
  jest.doMock("../textDecoderPolyfill", () => ({}));

  let startupError;
  try {
    jest.isolateModules(() => {
      require("../index");
    });
  } catch (error) {
    startupError = error;
  }

  expect(startupError).toBeInstanceOf(TypeError);
  expect(startupError.message).toMatch(/TextDecoder/);
  expect(startupError.stack).toContain("usdSceneMaterializer");
});
