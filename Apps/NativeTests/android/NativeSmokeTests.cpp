#include "NativeSmokeTests.h"

#include <android/log.h>
#include <jni.h>

#include <exception>

extern "C" JNIEXPORT void JNICALL
Java_org_babylonjs_nativetests_NativeSmokeTests_runNativeTests(JNIEnv *env,
                                                               jclass) {
  try {
    if (const auto *error = NativeTests::Run()) {
      __android_log_print(ANDROID_LOG_ERROR, "BRNNativeTests", "%s", error);
      env->ThrowNew(env->FindClass("java/lang/RuntimeException"), error);
    } else {
      __android_log_write(
          ANDROID_LOG_INFO, "BRNNativeTests",
          "PASS: native smoke and TextDecoder registration checks");
    }
  } catch (const std::exception &error) {
    __android_log_print(ANDROID_LOG_ERROR, "BRNNativeTests", "%s",
                        error.what());
    env->ThrowNew(env->FindClass("java/lang/RuntimeException"), error.what());
  }
}
