package com.babylonreactnative;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;

import com.facebook.react.bridge.ReadableArray;
import com.facebook.react.common.MapBuilder;
import com.facebook.react.uimanager.ThemedReactContext;
import com.facebook.react.uimanager.annotations.ReactProp;

import java.util.Map;

// EngineViewManagerSpec implements the codegen generated EngineViewManagerInterface/Delegate on the
// New Architecture (Fabric), and is a plain SimpleViewManager on the Old Architecture (Paper).
public final class EngineViewManager extends EngineViewManagerSpec<EngineView> {
    public static final String NAME = "EngineView";
    public static final String COMMAND_TAKE_SNAPSHOT_NAME = "takeSnapshot";

    @NonNull
    @Override
    public String getName() {
        return NAME;
    }

    @Override
    @ReactProp(name = "isTransparent")
    public void setIsTransparent(EngineView view, boolean isTransparent) {
        view.setIsTransparent(isTransparent);
    }

    @Override
    @ReactProp(name = "antiAliasing")
    public void setAntiAliasing(EngineView view, int value) {
        view.setAntiAliasing(value);
    }

    @Override
    @ReactProp(name = "androidView")
    public void setAndroidView(EngineView view, @Nullable String androidView) {
        view.setAndroidView(androidView == null ? "" : androidView);
    }

    @Override
    public void takeSnapshot(EngineView view) {
        view.takeSnapshot();
    }

    @NonNull
    @Override
    protected EngineView createViewInstance(@NonNull ThemedReactContext reactContext) {
        return new EngineView(reactContext);
    }

    @Override
    public void receiveCommand(@NonNull final EngineView view, String commandId, @Nullable ReadableArray args) {
        // This will be called whenever a command is sent from react-native.
        if (COMMAND_TAKE_SNAPSHOT_NAME.equals(commandId)) {
            takeSnapshot(view);
        } else {
            throw new IllegalArgumentException(
                String.format("Invalid command %s specified for EngineView.  Supported Commands: takeSnapshot", commandId));
        }
    }

    @Override
    public Map<String, Object> getExportedCustomDirectEventTypeConstants() {
        return MapBuilder.<String, Object>of(
                SnapshotDataReturnedEvent.EVENT_NAME,
                MapBuilder.of("registrationName", SnapshotDataReturnedEvent.REGISTRATION_NAME));
    }
}
