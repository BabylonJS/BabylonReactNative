package com.babylonreactnative;

import com.facebook.react.bridge.ReactContext;
import com.facebook.react.turbomodule.core.interfaces.CallInvokerHolder;

final class ReactContextHelper {
    private ReactContextHelper() {}

    static CallInvokerHolder getJSCallInvokerHolder(ReactContext reactContext) {
        // Works in both bridgeless and bridge modes.
        return reactContext.getJSCallInvokerHolder();
    }
}
