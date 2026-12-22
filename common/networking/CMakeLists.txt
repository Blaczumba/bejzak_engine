add_library(CommonNetworking socket.h socket.cpp)

if(WIN32)
    target_link_libraries(CommonNetworking PRIVATE ws2_32)
endif()
