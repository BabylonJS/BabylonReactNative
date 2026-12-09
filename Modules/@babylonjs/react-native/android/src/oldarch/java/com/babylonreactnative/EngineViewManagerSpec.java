package com.babylonreactnative;

import android.view.View;

import androidx.annotation.Nullable;

import com.facebook.react.uimanager.SimpleViewManager;

// Old Architecture counterpart of the codegen generated EngineViewManagerInterface.
public abstract class EngineViewManagerSpec<T extends View> extends SimpleViewManager<T> {
    public abstract void setIsTransparent(T view, boolean value);

    public abstract void setAntiAliasing(T view, int value);

    public abstract void setAndroidView(T view, @Nullable String value);

    public abstract void takeSnapshot(T view);
}
