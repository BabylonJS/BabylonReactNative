package org.babylonjs.nativetests;

import androidx.test.ext.junit.runners.AndroidJUnit4;
import org.junit.Test;
import org.junit.runner.RunWith;

@RunWith(AndroidJUnit4.class)
public class NativeSmokeTests {
    private static native void runNativeTests();

    @Test(timeout = 120000)
    public void rttiAndExceptions() {
        System.loadLibrary("ReactNativeBabylon");
        runNativeTests();
    }
}
