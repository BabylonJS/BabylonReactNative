package com.babylonreactnative;

import android.view.View;

import androidx.annotation.Nullable;

import com.facebook.react.uimanager.SimpleViewManager;
import com.facebook.react.uimanager.ViewManagerDelegate;
import com.facebook.react.viewmanagers.EngineViewManagerDelegate;
import com.facebook.react.viewmanagers.EngineViewManagerInterface;

public abstract class EngineViewManagerSpec<T extends View> extends SimpleViewManager<T> implements EngineViewManagerInterface<T> {
    private final ViewManagerDelegate<T> delegate = new EngineViewManagerDelegate<>(this);

    @Nullable
    @Override
    protected ViewManagerDelegate<T> getDelegate() {
        return delegate;
    }
}
