cmake_minimum_required(VERSION 3.22)

project(BejzakEngine LANGUAGES C CXX)

if(ANDROID)
    set(BUILD_TESTS_DEFAULT OFF)
else()
    set(BUILD_TESTS_DEFAULT ON)
endif()
option(BEJZAK_ENGINE_BUILD_TESTS "Build the engine tests" ${BUILD_TESTS_DEFAULT})

# ---------------------------------------------------------------------------------------------------
# Build settings
# ---------------------------------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build (Debug or Release)" FORCE)
endif()

if(NOT ANDROID)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
endif()

include(CheckIPOSupported)
check_ipo_supported(RESULT IPO_SUPPORTED OUTPUT IPO_ERROR)
if(IPO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
    # LTO makes debugging harder and linking slower.
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_DEBUG OFF)
else()
    message(STATUS "IPO / LTO is not supported: ${IPO_ERROR}")
endif()

# ---------------------------------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------------------------------

find_package(Vulkan REQUIRED)
include(cmake/Dependencies.cmake)

# ---------------------------------------------------------------------------------------------------
# Settings of the engine modules. They come after the dependencies in order not to affect them.
# ---------------------------------------------------------------------------------------------------

# The pinned Vulkan headers have to be found before the ones from the installed SDK / NDK.
set(ENGINE_INCLUDE_DIRS ${PROJECT_SOURCE_DIR} ${vulkan_headers_SOURCE_DIR}/include)
include_directories(${ENGINE_INCLUDE_DIRS})

add_compile_definitions(
    GLM_FORCE_NO_CTOR_INIT
    GLM_FORCE_DEPTH_ZERO_TO_ONE
    $<$<NOT:$<CONFIG:Release,RelWithDebInfo>>:VALIDATION_LAYERS_ENABLED>
)

if(MSVC)
    add_compile_options($<$<CONFIG:Debug>:/W3>)
else()
    add_compile_options("$<$<CONFIG:Debug>:-Wall;-Wextra;-pedantic>")
endif()

# ---------------------------------------------------------------------------------------------------
# Engine modules
# ---------------------------------------------------------------------------------------------------

add_subdirectory(lib)
add_subdirectory(common)
add_subdirectory(platform)
add_subdirectory(engine)
add_subdirectory(presentation)
add_subdirectory(presentation_graphics_communication)
add_subdirectory(graphics)
add_subdirectory(xr)

add_library(BejzakEngineCOMMON INTERFACE)
target_include_directories(BejzakEngineCOMMON INTERFACE ${ENGINE_INCLUDE_DIRS})
target_link_libraries(BejzakEngineCOMMON INTERFACE
    CommonAbstractions
    CommonBuffer
    CommonCamera
    CommonEntityComponentSystem
    CommonFile
    CommonMath
    CommonModelLoader
    CommonNetworking
    CommonObject
    CommonRef
    CommonScene
    CommonUtil

    PlatformEventsManager
    PlatformFileLoader
    PlatformInputManager
    PlatformWindow

    # Move it to other place
    Engine
    Graphics
    Presentation
)

add_library(BejzakEngineVulkan INTERFACE)
target_link_libraries(BejzakEngineVulkan INTERFACE
    GraphicsVulkanGraphicsContext
    GraphicsVulkanResourceManager
    GraphicsVulkanWrapperBuilders
    GraphicsVulkanWrapperCommandBuffer
    GraphicsVulkanWrapperDebugMessenger
    GraphicsVulkanWrapperDescriptorSet
    GraphicsVulkanWrapperFramebuffer
    GraphicsVulkanWrapperInstance
    GraphicsVulkanWrapperLogicalDevice
    GraphicsVulkanWrapperMemoryAllocator
    GraphicsVulkanWrapperMemoryObjects
    GraphicsVulkanWrapperPhysicalDevice
    GraphicsVulkanWrapperPipeline
    GraphicsVulkanWrapperRenderPass
    GraphicsVulkanWrapperSampler
    GraphicsVulkanWrapperSurface
    GraphicsVulkanWrapperSwapchain
    GraphicsVulkanWrapperSynchronization
    GraphicsVulkanWrapperUtil
)

add_library(BejzakEngineOpenxr INTERFACE)
target_link_libraries(BejzakEngineOpenxr INTERFACE
    OpenXR::headers
    XrOpenxrWrapperAction
    XrOpenxrCore
    XrOpenxrGraphicsContext
    XrOpenxrInputManager
    XrOpenxrWrapperInstance
    XrOpenxrPlatform
    XrOpenxrWrapperPresentation
    XrOpenxrWrapperSession
    XrOpenxrWrapperSpace
    XrOpenxrSpaceManager
    XrOpenxrWrapperSwapchain
    XrOpenxrWrapperSystem
)

if (Vulkan_FOUND)
    target_link_libraries(BejzakEngineOpenxr INTERFACE XrOpenxrGraphicsContextVulkan)
endif ()

add_library(BejzakEngine INTERFACE)
target_link_libraries(BejzakEngine INTERFACE
    BejzakEngineCOMMON
    PresentationGraphicsCommunication
    BejzakEngineVulkan
    BejzakEngineOpenxr
)
