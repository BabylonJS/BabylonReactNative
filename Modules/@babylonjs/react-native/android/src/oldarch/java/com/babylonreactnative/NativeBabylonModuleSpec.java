package com.babylonreactnative;

import com.facebook.react.bridge.Promise;
import com.facebook.react.bridge.ReactApplicationContext;
import com.facebook.react.bridge.ReactContextBaseJavaModule;

// Old Architecture counterpart of the codegen generated NativeBabylonModuleSpec.
public abstract class NativeBabylonModuleSpec extends ReactContextBaseJavaModule {
    public NativeBabylonModuleSpec(ReactApplicationContext reactContext) {
        super(reactContext);
    }

    public abstract void initialize(Promise promise);

    public abstract void resetView(Promise promise);
}
