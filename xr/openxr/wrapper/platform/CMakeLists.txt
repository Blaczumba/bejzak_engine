add_library(XrOpenxrWrapperPlatform platform.h events_manager.h events_manager.cpp)

if (ANDROID)
	add_library(XrOpenxrWrapperPlatformAndroid android_platform.h android_platform.cpp)
	target_compile_definitions(XrOpenxrWrapperPlatformAndroid PUBLIC XR_USE_PLATFORM_ANDROID)
	target_link_libraries(XrOpenxrWrapperPlatformAndroid PUBLIC OpenXR::headers NativeAppGlue android spdlog)
	target_link_libraries(XrOpenxrWrapperPlatformAndroid PRIVATE XrOpenxrWrapperGraphicsPlugin) # TODO: this theoretically is not needed but it looks like it demads it when linking.
	
	target_link_libraries(XrOpenxrWrapperPlatform PUBLIC XrOpenxrWrapperPlatformAndroid)
endif()

target_link_libraries(XrOpenxrWrapperPlatform PUBLIC OpenXR::headers)
