add_library(OpenxrCore core.h core.cpp)

target_link_libraries(OpenxrCore PRIVATE OpenXR::headers)
target_link_libraries(OpenxrCore PRIVATE OpenxrGraphicsPlugin)

target_include_directories(OpenxrCore PRIVATE ${PROJECT_SOURCE_DIR})
target_include_directories(OpenxrCore PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})