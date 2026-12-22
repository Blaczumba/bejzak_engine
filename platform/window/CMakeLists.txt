add_library(PlatformWindow INTERFACE window.h)

target_link_libraries(PlatformWindow INTERFACE PlatformInputManager)

if(ANDROID)
    add_library(PlatformWindowAndroid window_android.h window_android.cpp)
    target_link_libraries(PlatformWindowAndroid PUBLIC NativeAppGlue android)

    target_link_libraries(PlatformWindow INTERFACE PlatformWindowAndroid)
elseif(WIN32 OR UNIX)
	add_library(PlatformWindowGlfw window_glfw.h window_glfw.cpp)
	target_link_libraries(PlatformWindowGlfw PUBLIC glfw)
	target_link_libraries(PlatformWindowGlfw PUBLIC PlatformInputManagerGlfw)

	target_link_libraries(PlatformWindow INTERFACE PlatformWindowGlfw)
endif()
