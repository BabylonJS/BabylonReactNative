import { Tools } from '@babylonjs/core';
import { requestCameraPermissionAsync } from './CameraPermission';

function getNativeBabylonModule(): typeof import('./spec/NativeBabylonModule').default {
    return require('./spec/NativeBabylonModule').default;
}

declare const global: {
    nativeCallSyncHook?: unknown;
    RN$Bridgeless?: boolean;
};

// Bridgeless mode (New Architecture) does not expose nativeCallSyncHook, but JSI is always available there.
const isRemoteDebuggingEnabled = !global.nativeCallSyncHook && global.RN$Bridgeless !== true;

// Babylon.js 9 manages native tracing itself, but even its setter reads the undeclared
// _native global before the first engine or view has initialized the runtime.
declare const _native: unknown;
let pendingPerformanceLogLevel: number | undefined;
const setPerformanceLogLevel = Object.getOwnPropertyDescriptor(Tools, "PerformanceLogLevel")?.set;
if (setPerformanceLogLevel) {
    Object.defineProperty(Tools, "PerformanceLogLevel", {
        set(level: number) {
            if (typeof _native === "undefined") {
                pendingPerformanceLogLevel = level;
            } else {
                setPerformanceLogLevel.call(Tools, level);
                pendingPerformanceLogLevel = undefined;
            }
        },
    });
} else {
    console.warn("Cannot defer performance logging because Tools.PerformanceLogLevel has no setter.");
}

let wrappedGetUserMedia: MediaDevices['getUserMedia'] | undefined;

export async function ensureInitialized(): Promise<boolean> {
    if (isRemoteDebuggingEnabled) {
        // When remote debugging is enabled, JavaScript runs on the debugging host machine, not on the device where the app is running.
        // JSI (which Babylon Native uses heavily) can not work in this mode.
        return false;
    }

    const nativeModule = getNativeBabylonModule();
    if (!nativeModule) {
        throw new Error("The BabylonModule native module could not be found. Make sure @babylonjs/react-native is linked and the app has been rebuilt.");
    }

    const previousGetUserMedia = globalThis.navigator?.mediaDevices?.getUserMedia;
    await nativeModule.initialize();

    if (pendingPerformanceLogLevel !== undefined) {
        Tools.PerformanceLogLevel = pendingPerformanceLogLevel;
    }

    // Only wrap the camera API installed by initialization, not an app's existing implementation.
    const mediaDevices = globalThis.navigator?.mediaDevices;
    const getUserMedia = mediaDevices?.getUserMedia;
    if (mediaDevices && getUserMedia && getUserMedia !== previousGetUserMedia && getUserMedia !== wrappedGetUserMedia) {
        wrappedGetUserMedia = async function (this: MediaDevices, ...args) {
            await requestCameraPermissionAsync();
            return getUserMedia.apply(this, args);
        };
        mediaDevices.getUserMedia = wrappedGetUserMedia;
    }
    return true;
}

export async function reset(): Promise<void> {
    return getNativeBabylonModule()?.resetView();
}
