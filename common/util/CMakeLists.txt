add_library(CommonUtil geometry.cpp
    types.h geometry.h primitives.h engine_exception.h resource_handles.h)

target_link_libraries(CommonUtil PUBLIC CommonModelLoaderImageLoader)
target_link_libraries(CommonUtil PUBLIC glm::glm)
