add_library(PlatformFileLoader INTERFACE file_loader.h)

if (ANDROID)
    add_library(PlatformFileLoaderAndroid file_loader.h android_file_loader.h android_file_loader.cpp)
    target_link_libraries(PlatformFileLoaderAndroid PUBLIC NativeAppGlue android)

    target_link_libraries(PlatformFileLoader INTERFACE PlatformFileLoaderAndroid)
else()
    add_library(PlatformFileLoaderStandard standard_file_loader.h standard_file_loader.cpp)

    target_link_libraries(PlatformFileLoader INTERFACE PlatformFileLoaderStandard)
endif()
