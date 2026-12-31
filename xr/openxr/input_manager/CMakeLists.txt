add_library(XrOpenxrInputManager input_manager.h input_manager.cpp)

target_link_libraries(XrOpenxrInputManager PRIVATE OpenXR::headers spdlog glm::glm)
target_link_libraries(XrOpenxrInputManager PRIVATE LibFile XrOpenxrWrapperAction)

target_link_libraries(XrOpenxrInputManager PUBLIC PlatformFileLoader ryml::ryml)

# On Android the file is packaged as an asset by the application.
if (ANDROID)
    target_compile_definitions(XrOpenxrInputManager PRIVATE INTERACTION_PROFILES_PATH="openxr/interaction_profiles.yaml")
else ()
    target_compile_definitions(XrOpenxrInputManager PRIVATE INTERACTION_PROFILES_PATH="${CMAKE_CURRENT_SOURCE_DIR}/interaction_profiles.yaml")
endif ()
