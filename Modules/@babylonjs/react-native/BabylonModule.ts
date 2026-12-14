import NativeBabylonModule from './spec/NativeBabylonModule';

declare const global: {
    nativeCallSyncHook?: unknown;
    RN$Bridgeless?: boolean;
};

// Bridgeless mode (New Architecture) does not expose nativeCallSyncHook, but JSI is always available there.
const isRemoteDebuggingEnabled = !global.nativeCallSyncHook && global.RN$Bridgeless !== true;

export async function ensureInitialized(): Promise<boolean> {
    if (isRemoteDebuggingEnabled) {
        // When remote debugging is enabled, JavaScript runs on the debugging host machine, not on the device where the app is running.
        // JSI (which Babylon Native uses heavily) can not work in this mode.
        return false;
    } else {
        if (!NativeBabylonModule) {
            throw new Error("The BabylonModule native module could not be found. Make sure @babylonjs/react-native is linked and the app has been rebuilt.");
        }

        // This does the first stage of Babylon Native initialization, including creating the BabylonNative JSI object.
        await NativeBabylonModule.initialize();
        return true;
    }
}

export async function reset(): Promise<void> {
    return NativeBabylonModule?.resetView();
}
