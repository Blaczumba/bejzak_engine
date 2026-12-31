add_library(CommonModelLoaderTinyGltfLoader tiny_gltf_loader.h tiny_gltf_loader.cpp)

target_link_libraries(CommonModelLoaderTinyGltfLoader PRIVATE tinygltf CommonUtil LibFile glm::glm)

target_compile_definitions(CommonModelLoaderTinyGltfLoader PUBLIC TINYGLTF_NO_EXTERNAL_IMAGE TINYGLTF_NO_STB_IMAGE_WRITE)

if (ANDROID)
    target_compile_definitions(CommonModelLoaderTinyGltfLoader PRIVATE TINYGLTF_ANDROID_LOAD_FROM_ASSETS)
endif ()
