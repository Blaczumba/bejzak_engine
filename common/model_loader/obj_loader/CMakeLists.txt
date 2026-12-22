add_library(CommonModelLoaderObjLoader obj_loader.h obj_loader.cpp)

target_link_libraries(CommonModelLoaderObjLoader PRIVATE tinyobjloader CommonUtil CommonBuffer glm::glm)
