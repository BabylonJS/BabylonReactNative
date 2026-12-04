package org.babylonjs.nativetests;

import android.content.Intent;
import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;
import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(AndroidJUnit4.class)
public class NativeSmokeTests {
    private static native void runNativeTests(android.app.Activity activity, android.view.Surface surface, android.content.res.AssetManager assets);

    @Test(timeout = 120000)
    public void rttiInitializationAndEngineFrames() throws Exception {
        System.loadLibrary("ReactNativeBabylon");
        Intent intent = new Intent(InstrumentationRegistry.getInstrumentation().getContext(), SmokeTestActivity.class);
        try (ActivityScenario<SmokeTestActivity> scenario = ActivityScenario.launch(intent)) {
            AtomicReference<SmokeTestActivity> activity = new AtomicReference<>();
            scenario.onActivity(activity::set);
            runNativeTests(activity.get(), activity.get().surface.get(30, TimeUnit.SECONDS),
                InstrumentationRegistry.getInstrumentation().getContext().getAssets());
        }
    }
}
