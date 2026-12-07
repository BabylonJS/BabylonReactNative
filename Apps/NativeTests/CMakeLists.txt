# Included only by explicitly opted-in mobile builds, after the BRN target exists.
set(ENGINE_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/Build/assets/engine.js")
if(NOT EXISTS "${ENGINE_SCRIPT}")
    message(FATAL_ERROR "Bundle the native smoke test JavaScript before configuring (see Apps/NativeTests/README.md).")
endif()

target_sources(NativeEngine PRIVATE "${CMAKE_CURRENT_LIST_DIR}/NativeArchiveProbe.cpp")

if(ANDROID)
    find_package(hermes-engine REQUIRED CONFIG)
    set(TEST_HOST ReactNativeBabylon)
    target_sources(${TEST_HOST} PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/NativeSmokeTests.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/android/NativeSmokeTests.cpp")
    target_include_directories(${TEST_HOST} PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
    target_link_libraries(${TEST_HOST} hermes-engine::libhermes)
else()
    set(TEST_HOST BabylonNativeSmokeTests)
    add_executable(BabylonNativeSmokeTests MACOSX_BUNDLE
        "${CMAKE_CURRENT_LIST_DIR}/NativeSmokeTests.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/ios/main.mm"
        "${ENGINE_SCRIPT}"
        "${REACTNATIVE_DIR}/ReactCommon/jsc/JSCRuntime.cpp")
    set_source_files_properties("${ENGINE_SCRIPT}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_include_directories(BabylonNativeSmokeTests PRIVATE
        "${BABYLON_REACT_NATIVE_SHARED_DIR}"
        "${CMAKE_CURRENT_LIST_DIR}"
        "${REACTNATIVE_DIR}/ReactCommon/jsc")
    target_link_libraries(BabylonNativeSmokeTests PRIVATE BabylonNative NativeEngine "-framework JavaScriptCore" "-framework UIKit" "-framework MetalKit" "-framework CoreVideo")
    set_target_properties(BabylonNativeSmokeTests PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/ios/Info.plist"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.babylonjs.NativeSmokeTests"
        XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED NO
        XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
endif()

target_compile_options(${TEST_HOST} PRIVATE -frtti -fexceptions)
