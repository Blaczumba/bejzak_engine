add_library(CommonModelLoaderImageLoader image_loader.h image_loader.cpp types.h)

target_link_libraries(CommonModelLoaderImageLoader PUBLIC ktx stb_image)
