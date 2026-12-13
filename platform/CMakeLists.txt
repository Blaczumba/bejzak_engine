add_library(Platform system.h system.cpp)
target_include_directories(Platform PUBLIC ${PROJECT_SOURCE_DIR})
target_include_directories(Platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(window)
add_subdirectory(events_manager)
add_subdirectory(input_manager)
add_subdirectory(file_loader)