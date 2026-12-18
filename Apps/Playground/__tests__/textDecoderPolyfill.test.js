const Polyfill = function TextDecoder() {};

jest.mock("@exodus/bytes/encoding.js", () => ({
  TextDecoder: mockTextDecoder,
}));

const mockTextDecoder = Polyfill;
const originalTextDecoder = global.TextDecoder;

afterEach(() => {
  global.TextDecoder = originalTextDecoder;
  jest.resetModules();
});

it("installs a decoder when the runtime does not provide one", () => {
  global.TextDecoder = undefined;

  require("../textDecoderPolyfill");

  expect(global.TextDecoder).toBe(Polyfill);
});

it("preserves an existing decoder", () => {
  const nativeDecoder = function NativeTextDecoder() {};
  global.TextDecoder = nativeDecoder;

  require("../textDecoderPolyfill");

  expect(global.TextDecoder).toBe(nativeDecoder);
});
