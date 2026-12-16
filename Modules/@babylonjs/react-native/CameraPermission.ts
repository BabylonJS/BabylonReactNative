import { Platform } from 'react-native';

// Match the errors thrown by browser WebXR so consumers can share browser and native code.
enum DOMError {
    NotSupportedError = 9,
    SecurityError = 18,
}

class DOMException {
    public constructor(private readonly error: DOMError) { }
    get code(): number { return this.error; }
    get name(): string { return DOMError[this.error]; }
}

export async function requestCameraPermissionAsync(): Promise<void> {
    if (Platform.OS !== "android" && Platform.OS !== "ios") {
        throw new DOMException(DOMError.NotSupportedError);
    }

    // The permissions TurboModule is not registered on Windows.
    const { PERMISSIONS, check, request } = require('react-native-permissions') as typeof import('react-native-permissions');
    const cameraPermission = Platform.OS === "android" ? PERMISSIONS.ANDROID.CAMERA : PERMISSIONS.IOS.CAMERA;

    let permissionStatus = await check(cameraPermission);
    if (permissionStatus === "denied") {
        permissionStatus = await request(cameraPermission);
    }

    switch (permissionStatus) {
        case "unavailable":
            throw new DOMException(DOMError.NotSupportedError);
        case "denied":
        case "blocked":
            throw new DOMException(DOMError.SecurityError);
    }
}
