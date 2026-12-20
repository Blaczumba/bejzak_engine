add_library(OpenxrSpaceManager space_manager.h space_manager.cpp)

target_link_libraries(OpenxrSpaceManager PRIVATE OpenXR::headers)
target_link_libraries(OpenxrSpaceManager PRIVATE OpenxrSpace)

target_include_directories(OpenxrSpaceManager PRIVATE ${PROJECT_SOURCE_DIR})
target_include_directories(OpenxrSpaceManager PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
