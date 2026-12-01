add_library(CommonWindow INTERFACE window.h)

target_link_libraries(CommonWindow INTERFACE CommonInputManager)

if(ANDROID)
    add_library(CommonWindowAndroid window_android.h window_android.cpp)
    target_link_libraries(CommonWindowAndroid PUBLIC NativeAppGlue android)
    target_include_directories(CommonWindowAndroid PUBLIC ${PROJECT_SOURCE_DIR})
    target_include_directories(CommonWindowAndroid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(CommonWindow INTERFACE CommonWindowAndroid)
elseif(WIN32 OR UNIX)
	add_library(CommonWindowGLFW window_glfw.h window_glfw.cpp)
	target_link_libraries(CommonWindowGLFW PUBLIC glfw)
	target_link_libraries(CommonWindowGLFW PUBLIC CommonInputManagerGlfw)
	target_include_directories(CommonWindowGLFW PUBLIC ${PROJECT_SOURCE_DIR})
	target_include_directories(CommonWindowGLFW PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

	target_link_libraries(CommonWindow INTERFACE CommonWindowGLFW)
endif()

target_include_directories(CommonWindow INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(CommonWindow INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
