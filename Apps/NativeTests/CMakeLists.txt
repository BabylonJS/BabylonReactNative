# Included only by explicitly opted-in mobile builds, after the BRN target exists.
target_sources(NativeEngine PRIVATE "${CMAKE_CURRENT_LIST_DIR}/NativeArchiveProbe.cpp")

if(ANDROID)
    set(TEST_HOST ReactNativeBabylon)
    target_sources(${TEST_HOST} PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}/NativeSmokeTests.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/android/NativeSmokeTests.cpp")
    target_include_directories(${TEST_HOST} PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
else()
    set(TEST_HOST BabylonNativeSmokeTests)
    add_executable(BabylonNativeSmokeTests MACOSX_BUNDLE
        "${CMAKE_CURRENT_LIST_DIR}/NativeSmokeTests.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/TextDecoderTests.cpp"
        "${REACTNATIVE_DIR}/ReactCommon/jsc/JSCRuntime.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/ios/main.mm")
    target_include_directories(BabylonNativeSmokeTests PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}"
        "${REACTNATIVE_DIR}/ReactCommon/jsc")
    target_link_libraries(BabylonNativeSmokeTests PRIVATE
        BabylonNative
        "-framework UIKit"
        "-framework CoreVideo"
        "-framework JavaScriptCore")
    set_target_properties(BabylonNativeSmokeTests PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/ios/Info.plist"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.babylonjs.NativeSmokeTests"
        XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED NO
        XCODE_ATTRIBUTE_CLANG_ENABLE_OBJC_ARC YES)
endif()

target_include_directories(${TEST_HOST} PRIVATE "${BABYLON_REACT_NATIVE_SHARED_DIR}")
target_compile_options(${TEST_HOST} PRIVATE -frtti -fexceptions)
