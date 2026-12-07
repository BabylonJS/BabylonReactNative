// The standalone host has no DOM, and Metro cannot bundle the browser polyfill's dynamic import.
export function _IsHtmlInCanvasPolyfillInstalled() {
  return false;
}

export function IsHtmlInCanvasSupportedNatively() {
  return false;
}

export async function InstallHtmlInCanvasPolyfill() {
  throw new Error("HTML-in-Canvas is not supported by the native smoke test host");
}

export function UninstallHtmlInCanvasPolyfill() {}
