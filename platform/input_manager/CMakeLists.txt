add_library(PlatformInputManager INTERFACE mouse_keyboard_manager.h)

if((WIN32 OR UNIX) AND NOT ANDROID)
	add_library(PlatformInputManagerGlfw mouse_keyboard_manager_glfw.h mouse_keyboard_manager_glfw.cpp)
	target_link_libraries(PlatformInputManagerGlfw PRIVATE glfw)
	target_link_libraries(PlatformInputManagerGlfw PUBLIC glm::glm)
	target_link_libraries(PlatformInputManagerGlfw PUBLIC PlatformWindowGLFW)
	target_include_directories(PlatformInputManagerGlfw PUBLIC ${PROJECT_SOURCE_DIR})
	target_include_directories(PlatformInputManagerGlfw PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

	target_include_directories(PlatformInputManagerGlfw PUBLIC ${PROJECT_SOURCE_DIR})
	target_include_directories(PlatformInputManagerGlfw PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

	target_link_libraries(PlatformInputManager INTERFACE PlatformInputManagerGlfw)
endif()

target_link_libraries(PlatformInputManager INTERFACE glm::glm)

target_include_directories(PlatformInputManager INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(PlatformInputManager INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
