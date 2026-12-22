add_library(CommonCamera    
	projection.h projection.cpp camera.h camera.cpp camera_controller.h
)

target_link_libraries(CommonCamera PUBLIC PlatformWindow PlatformInputManager)
target_link_libraries(CommonCamera PRIVATE glm::glm)
