// Replaces @babylonjs/core's htmlInCanvasPolyfill.js, whose non-literal dynamic import() Metro cannot bundle.
// HTML-in-Canvas is a browser-only feature, so only an explicitly provided polyfill module is supported.
import { Logger } from "@babylonjs/core/Misc/logger.js";

let _InstalledModule = null;

export function _IsHtmlInCanvasPolyfillInstalled() {
  return _InstalledModule !== null;
}

export function IsHtmlInCanvasSupportedNatively() {
  if (typeof document === "undefined") {
    return false;
  }
  const canvas = document.createElement("canvas");
  return typeof canvas.captureElementImage === "function";
}

export async function InstallHtmlInCanvasPolyfill(options = {}) {
  const module = options.polyfillModule;
  if (!module || typeof module.installHtmlInCanvasPolyfill !== "function") {
    Logger.Warn("HTML-in-Canvas: pass a polyfillModule exposing installHtmlInCanvasPolyfill; nothing was installed.");
    return false;
  }
  module.installHtmlInCanvasPolyfill(options.force ? { force: true } : undefined);
  _InstalledModule = module;
  return true;
}

export function UninstallHtmlInCanvasPolyfill() {
  if (_InstalledModule && typeof _InstalledModule.uninstallHtmlInCanvasPolyfill === "function") {
    _InstalledModule.uninstallHtmlInCanvasPolyfill();
  }
  _InstalledModule = null;
}
