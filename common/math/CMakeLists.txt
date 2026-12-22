add_library(CommonMath engine_math.h engine_math.cpp)

target_link_libraries(CommonMath PUBLIC glm::glm)
