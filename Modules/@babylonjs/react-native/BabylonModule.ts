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

    // The native camera plugin installs getUserMedia during initialization, when enabled.
    await nativeModule.initialize();
    const mediaDevices = globalThis.navigator?.mediaDevices;
    const getUserMedia = mediaDevices?.getUserMedia;
    if (mediaDevices && getUserMedia && getUserMedia !== wrappedGetUserMedia) {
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
