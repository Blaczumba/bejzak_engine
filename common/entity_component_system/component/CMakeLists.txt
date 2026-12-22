add_library(CommonEntityComponentSystemComponent component_pool.cpp velocity.h position.h transform.h material.h)

target_link_libraries(CommonEntityComponentSystemComponent PUBLIC glm::glm)
target_link_libraries(CommonEntityComponentSystemComponent PUBLIC CommonUtil CommonRef)
