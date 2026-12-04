#include "NativeSmokeTests.h"

#include <AndroidExtensions/Globals.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <android/native_window_jni.h>
#include <hermes/hermes.h>
#include <jni.h>

#include <exception>
#include <memory>
#include <stdexcept>

extern "C" JNIEXPORT void JNICALL
Java_org_babylonjs_nativetests_NativeSmokeTests_runNativeTests(JNIEnv* env, jclass, jobject activity, jobject surface, jobject assets)
{
    try
    {
        JavaVM* vm{};
        if (env->GetJavaVM(&vm) != JNI_OK)
        {
            throw std::runtime_error{"Failed to get Java VM"};
        }
        android::global::Initialize(vm, activity);
        android::global::SetCurrentActivity(activity);
        std::unique_ptr<ANativeWindow, decltype(&ANativeWindow_release)> window{
            ANativeWindow_fromSurface(env, surface), ANativeWindow_release};
        if (!window)
        {
            throw std::runtime_error{"Failed to get native test surface"};
        }
        auto manager = AAssetManager_fromJava(env, assets);
        std::unique_ptr<AAsset, decltype(&AAsset_close)> asset{
            AAssetManager_open(manager, "engine.js", AASSET_MODE_BUFFER), AAsset_close};
        if (!asset)
        {
            throw std::runtime_error{"Failed to read engine.js from the test assets"};
        }
        const std::string source{static_cast<const char*>(AAsset_getBuffer(asset.get())), static_cast<size_t>(AAsset_getLength(asset.get()))};
        NativeTests::Run(window.get(), []() -> std::unique_ptr<facebook::jsi::Runtime>
        {
            return facebook::hermes::makeHermesRuntime();
        }, source);
    }
    catch (const std::exception& error)
    {
        __android_log_print(ANDROID_LOG_ERROR, "BRNNativeTests", "%s", error.what());
        env->ThrowNew(env->FindClass("java/lang/RuntimeException"), error.what());
    }
}
