add_library(PlatformFileLoader INTERFACE file_loader.h)

if (ANDROID)
    add_library(PlatformAndroidFileLoader file_loader.h android_file_loader.h android_file_loader.cpp)
    target_link_libraries(PlatformAndroidFileLoader PUBLIC NativeAppGlue android)

    target_include_directories(PlatformAndroidFileLoader PUBLIC ${PROJECT_SOURCE_DIR})
    target_include_directories(PlatformAndroidFileLoader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(PlatformFileLoader INTERFACE PlatformAndroidFileLoader)
else()
    add_library(PlatformStandardFileLoader standard_file_loader.h standard_file_loader.cpp)

    target_include_directories(PlatformStandardFileLoader PUBLIC ${PROJECT_SOURCE_DIR})
    target_include_directories(PlatformStandardFileLoader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

    target_link_libraries(PlatformFileLoader INTERFACE PlatformStandardFileLoader)
endif()

target_include_directories(PlatformFileLoader INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(PlatformFileLoader INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})