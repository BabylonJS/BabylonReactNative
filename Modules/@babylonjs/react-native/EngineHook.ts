import { useEffect, useState } from 'react';
import { Platform } from 'react-native';
import { Engine, WebXRSessionManager, WebXRExperienceHelper, Color4 } from '@babylonjs/core';
import { ReactNativeEngine } from './ReactNativeEngine';
import { requestCameraPermissionAsync } from './CameraPermission';

import * as base64 from 'base-64';

// Override the WebXRSessionManager.initializeSessionAsync to insert a camera permissions request. It would be cleaner to do this directly in the native XR implementation, but there are a couple problems with that:
// 1. React Native does not provide a way to hook into the permissions request result (at least on Android).
// 2. If it is done on the native side, then we need one implementation per platform.
{
    const originalInitializeSessionAsync = WebXRSessionManager.prototype.initializeSessionAsync;
    WebXRSessionManager.prototype.initializeSessionAsync = async function (...args: Parameters<typeof originalInitializeSessionAsync>): ReturnType<typeof originalInitializeSessionAsync> {
        if (Platform.OS === "windows")
        {
            // Launching into immersive mode on Windows HMDs doesn't require a runtime permission check.
            // The Spatial Perception capability should be enabled in the project's Package.appxmanifest.
            return originalInitializeSessionAsync.apply(this, args);
        }

        await requestCameraPermissionAsync();

        return originalInitializeSessionAsync.apply(this, args);
    }
}

if (Platform.OS === "android" || Platform.OS === "ios") {
    const originalEnterXRAsync: (...args: any[]) => Promise<WebXRSessionManager> = WebXRExperienceHelper.prototype.enterXRAsync;
    WebXRExperienceHelper.prototype.enterXRAsync = async function (...args: any[]): Promise<WebXRSessionManager> {
        // TODO: https://github.com/BabylonJS/BabylonNative/issues/649
        // Android/iOS require manually clearing the default frame buffer to prevent garbage from being rendered for a few frames during the XR transition
        const sessionManager = await originalEnterXRAsync.apply(this, args);
        const scene = sessionManager.scene;
        const beforeRenderObserver = scene.onBeforeRenderObservable.add(() => {
            scene.getEngine().unBindFramebuffer(undefined!);
            scene.getEngine().clear(scene.clearColor, true, false);
        });
        sessionManager.onXRSessionEnded.add(() => {
            scene.onBeforeRenderObservable.remove(beforeRenderObserver);
        });
        return sessionManager;
    };
} else if (Platform.OS === "windows") {
    const originalEnterXRAsync: (...args: any[]) => Promise<WebXRSessionManager> = WebXRExperienceHelper.prototype.enterXRAsync;
    WebXRExperienceHelper.prototype.enterXRAsync = async function (...args: any[]): Promise<WebXRSessionManager> {
        // TODO: https://github.com/BabylonJS/BabylonNative/issues/577
        // Windows HMDs require different rendering behaviors than default xr rendering for mobile devices
        const sessionManager = await originalEnterXRAsync.apply(this, args);
        sessionManager.scene.clearColor = new Color4(0, 0, 0, 0);
        sessionManager.scene.autoClear = true;
        return sessionManager;
    };
}

// Babylon Native includes a native atob polyfill, but it relies JSI to deal with the strings, and JSI has a bug where it assumes strings are null terminated, and a base 64 string can contain one of these.
// So for now, provide a JavaScript based atob polyfill.
declare const global: any;
global.atob = base64.decode;

// Polyfill console.time and console.timeEnd if needed (as of React Native 0.64 these are not implemented).
if (!console.time) {
    const consoleTimes = new Map<string, number>();

    console.time = (label = "default"): void => {
        consoleTimes.set(label, performance.now());
    };

    console.timeEnd = (label = "default"): void => {
        const end = performance.now();
        const start = consoleTimes.get(label);
        if (!!start) {
            consoleTimes.delete(label);
            console.log(`${label}: ${end - start} ms`);
        }
    }
}

export function useEngine(): Engine | undefined {
    const [engine, setEngine] = useState<Engine>();

    useEffect(() => {
        const abortController = new AbortController();
        let engine: ReactNativeEngine | undefined = undefined;

        (async () => {
            setEngine(engine = await ReactNativeEngine.tryCreateAsync(abortController.signal) ?? undefined);
        })();

        return () => {
            abortController.abort();
            // NOTE: Do not use setEngine with a callback to dispose the engine instance as that callback does not get called during component unmount when compiled in release.
            engine?.dispose();
            setEngine(undefined);
        };
    }, []);

    return engine;
}
