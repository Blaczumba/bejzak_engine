add_library(PlatformWindow INTERFACE window.h)

target_link_libraries(PlatformWindow INTERFACE PlatformInputManager)

if(ANDROID)
    add_library(PlatformWindowAndroid window_android.h window_android.cpp)
    target_link_libraries(PlatformWindowAndroid PUBLIC NativeAppGlue android)
    target_include_directories(PlatformWindowAndroid PUBLIC ${PROJECT_SOURCE_DIR})
    target_include_directories(PlatformWindowAndroid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(PlatformWindow INTERFACE PlatformWindowAndroid)
elseif(WIN32 OR UNIX)
	add_library(PlatformWindowGLFW window_glfw.h window_glfw.cpp)
	target_link_libraries(PlatformWindowGLFW PUBLIC glfw)
	target_link_libraries(PlatformWindowGLFW PUBLIC PlatformInputManagerGlfw)
	target_include_directories(PlatformWindowGLFW PUBLIC ${PROJECT_SOURCE_DIR})
	target_include_directories(PlatformWindowGLFW PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

	target_link_libraries(PlatformWindow INTERFACE PlatformWindowGLFW)
endif()

target_include_directories(PlatformWindow INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(PlatformWindow INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
