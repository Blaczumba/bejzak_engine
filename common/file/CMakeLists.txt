add_library(CommonFile INTERFACE file.h file.cpp)

target_include_directories(CommonFile INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(CommonFile INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})