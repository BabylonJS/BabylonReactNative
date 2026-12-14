package com.babylonreactnative;

import androidx.annotation.Nullable;

import com.facebook.react.bridge.Arguments;
import com.facebook.react.bridge.WritableMap;
import com.facebook.react.uimanager.events.Event;

public class SnapshotDataReturnedEvent extends Event<SnapshotDataReturnedEvent> {
    public static final String EVENT_NAME = "topSnapshotDataReturned";
    public static final String REGISTRATION_NAME = "onSnapshotDataReturned";
    public static final String DATA_NAME = "data";
    private final String imageData;

    public SnapshotDataReturnedEvent(int surfaceId, int viewId, String imageData) {
        super(surfaceId, viewId);
        this.imageData = imageData;
    }

    @Override
    public String getEventName() {
        return EVENT_NAME;
    }

    @Nullable
    @Override
    protected WritableMap getEventData() {
        WritableMap payload = Arguments.createMap();
        payload.putString(DATA_NAME, this.imageData);
        return payload;
    }
}
