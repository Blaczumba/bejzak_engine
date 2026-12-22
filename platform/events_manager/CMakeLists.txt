add_library(PlatformEventsManager INTERFACE events_manager.h)

if(ANDROID)
    add_library(PlatformEventsManagerAndroid events_manager_android.h events_manager_android.cpp)
    target_link_libraries(PlatformEventsManagerAndroid PUBLIC NativeAppGlue android)

    target_link_libraries(PlatformEventsManager INTERFACE PlatformEventsManagerAndroid)
elseif(WIN32 OR UNIX)
	add_library(PlatformEventsManagerGlfw events_manager_glfw.h events_manager_glfw.cpp)
	target_link_libraries(PlatformEventsManagerGlfw PUBLIC glfw)
	target_link_libraries(PlatformEventsManagerGlfw PUBLIC PlatformWindowGlfw)

	target_link_libraries(PlatformEventsManager INTERFACE PlatformEventsManagerGlfw)
endif()
