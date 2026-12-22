add_library(CommonObject object.h object.cpp)

target_link_libraries(CommonObject PUBLIC CommonEntityComponentSystemEntity)
target_link_libraries(CommonObject PRIVATE glm::glm)
