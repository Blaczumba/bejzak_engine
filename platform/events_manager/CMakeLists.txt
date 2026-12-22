add_library(PlatformEventsManager INTERFACE events_manager.h)

if(ANDROID)
    add_library(PlatformEventsManagerAndroid events_manager_android.h events_manager_android.cpp)
    target_link_libraries(PlatformEventsManagerAndroid PUBLIC NativeAppGlue android)
    target_include_directories(PlatformEventsManagerAndroid PUBLIC ${PROJECT_SOURCE_DIR})
    target_include_directories(PlatformEventsManagerAndroid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(PlatformEventsManager INTERFACE PlatformEventsManagerAndroid)
elseif(WIN32 OR UNIX)
	add_library(PlatformEventsManagerGLFW events_manager_glfw.h events_manager_glfw.cpp)
	target_link_libraries(PlatformEventsManagerGLFW PUBLIC glfw)
	target_link_libraries(PlatformEventsManagerGLFW PUBLIC PlatformWindowGLFW)
	target_include_directories(PlatformEventsManagerGLFW PUBLIC ${PROJECT_SOURCE_DIR})
	target_include_directories(PlatformEventsManagerGLFW PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

	target_link_libraries(PlatformEventsManager INTERFACE PlatformEventsManagerGLFW)
endif()

target_include_directories(PlatformEventsManager INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(PlatformEventsManager INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
