add_library(XrOpenxrPlatform platform.h events_manager.h events_manager.cpp)

if (ANDROID)
	add_library(XrOpenxrPlatformAndroid android_platform.h android_platform.cpp)
	target_compile_definitions(XrOpenxrPlatformAndroid PUBLIC XR_USE_PLATFORM_ANDROID)
	target_link_libraries(XrOpenxrPlatformAndroid PUBLIC OpenXR::headers NativeAppGlue android spdlog)
	target_link_libraries(XrOpenxrPlatformAndroid PRIVATE XrOpenxrGraphicsContext) # TODO: this theoretically is not needed but it looks like it demads it when linking.
	
	target_link_libraries(XrOpenxrPlatform PUBLIC XrOpenxrPlatformAndroid)
endif()

target_link_libraries(XrOpenxrPlatform PUBLIC OpenXR::headers)
