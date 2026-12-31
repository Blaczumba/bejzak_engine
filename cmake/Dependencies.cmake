# Third-party libraries, downloaded at configure time into <build>/_deps.
#
# Everything is pinned to an exact version and verified with a checksum. To work with a local copy
# (or offline) pass -DFETCHCONTENT_SOURCE_DIR_<NAME>=<path>, e.g. FETCHCONTENT_SOURCE_DIR_GLM.

include(FetchContent)

# Let the plain set() calls below override the options of the fetched projects.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

# Rebuild files whose archive has changed, regardless of the timestamps stored in the archive.
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# ---------------------------------------------------------------------------------------------------
# Libraries built with their own CMake project
# ---------------------------------------------------------------------------------------------------

# 1.0.1
FetchContent_Declare(glm
    URL https://github.com/g-truc/glm/archive/0af55ccecd98d4e5a8d1fad7de25ba429d60e863.tar.gz
    URL_HASH SHA256=e7f187d83523f505eb38dd25d297ea6c0d4ed856d733e808f18253f5a8fa88a0
)

set(SPDLOG_USE_STD_FORMAT ON)
FetchContent_Declare(spdlog
    URL https://github.com/gabime/spdlog/archive/refs/tags/v1.13.0.tar.gz
    URL_HASH SHA256=534f2ee1a4dcbeb22249856edfb2be76a1cf4f708a20b0ac2ed090ee24cfdbc9
)

# 2.0.0-rc.13
FetchContent_Declare(tinyobjloader
    URL https://github.com/tinyobjloader/tinyobjloader/archive/3956fd33db7917efabaf6f43fe951e01fb8ba144.tar.gz
    URL_HASH SHA256=3b938e14ba80782c12e79244fbde27d97265f6c9131c48019b9174ac0bf55a81
)

# Throw on malformed YAML instead of calling abort().
set(RYML_DEFAULT_CALLBACK_USES_EXCEPTIONS ON)
set(RYML_INSTALL OFF)
FetchContent_Declare(ryml
    URL https://github.com/biojppm/rapidyaml/releases/download/v0.16.0/rapidyaml.v0.16.0.src.tgz
    URL_HASH SHA256=a0ce80a8f4211580c8703e57acb813a28ca6ec80908f6eb926be94be8e98d39d
)

FetchContent_MakeAvailable(glm spdlog tinyobjloader ryml)

if(NOT ANDROID)
    set(GLFW_BUILD_EXAMPLES OFF)
    set(GLFW_BUILD_TESTS OFF)
    set(GLFW_BUILD_DOCS OFF)
    set(GLFW_INSTALL OFF)
    FetchContent_Declare(glfw
        URL https://github.com/glfw/glfw/archive/refs/tags/3.3.8.tar.gz
        URL_HASH SHA256=f30f42e05f11e5fc62483e513b0488d5bceeab7d9c5da0ffe2252ad81816c713
    )
    FetchContent_MakeAvailable(glfw)
endif()

# The Android application provides OpenXR with the loader package from Gradle.
if(NOT TARGET OpenXR::headers)
    # Must match the OpenXR version of the Meta Quest loader:
    # https://developer.oculus.com/downloads/package/oculus-openxr-mobile-sdk#current-openxr-version
    FetchContent_Declare(OpenXR
        URL https://github.com/KhronosGroup/OpenXR-SDK/archive/refs/tags/release-1.0.34.tar.gz
        URL_HASH SHA256=5fa2fac1b442a31e267ea522799a247e3aff6e6f5a418b1e31c337b8ca835b69
    )
    FetchContent_MakeAvailable(OpenXR)
endif()

if(BEJZAK_ENGINE_BUILD_TESTS)
    set(BUILD_GMOCK OFF)
    set(INSTALL_GTEST OFF)
    # Use the same MSVC runtime as the rest of the project, otherwise the tests do not link in Debug.
    set(gtest_force_shared_crt ON)
    # v1.14.0-94-g5df0241e
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/5df0241ea4880e5a846775d3efc8b873f7b36c31.tar.gz
        URL_HASH SHA256=dd65d71f0e4a17b4ae6fbd2125721eb3d34345ae02381fb1b1a56ddf7f28b4d3
    )
    FetchContent_MakeAvailable(googletest)
endif()

# ---------------------------------------------------------------------------------------------------
# Libraries used only as headers. SOURCE_SUBDIR names a directory that does not exist, so that their
# own CMake projects (samples, install rules) are not added.
# ---------------------------------------------------------------------------------------------------

FetchContent_Declare(vulkan_headers
    URL https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.3.273.tar.gz
    URL_HASH SHA256=b46c77265a0b0f235a3df755742bab273fe2083ddd52b2134e8f4c7ad3154a43
    SOURCE_SUBDIR headers_only
)

FetchContent_Declare(vma
    URL https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/archive/refs/tags/v3.2.0.tar.gz
    URL_HASH SHA256=e59a80307daa1d048e48f62bfee8c02e4a60180ca0d14b9b28181fc17eb36b07
    SOURCE_SUBDIR headers_only
)

# 2.29
FetchContent_Declare(stb
    URL https://github.com/nothings/stb/archive/0bc88af4de5fb022db643c2d8e549a0927749354.tar.gz
    URL_HASH SHA256=0e05332f08c3c45405fda367ecd290558f3d8493bc9f536cc53e0e00ebe98898
    SOURCE_SUBDIR headers_only
)

# 2.4.2
FetchContent_Declare(tinygltf
    URL https://github.com/syoyo/tinygltf/archive/8a127d5771e5173578f4afc75306b639dfdd628b.tar.gz
    URL_HASH SHA256=787205ff6474809e30f1a61ac77e3351656f0be4abd3de0984e091430c9f4966
    SOURCE_SUBDIR headers_only
)

FetchContent_MakeAvailable(vulkan_headers vma stb tinygltf)

add_library(vma INTERFACE)
target_include_directories(vma INTERFACE ${vma_SOURCE_DIR}/include)

add_library(stb_image INTERFACE)
target_include_directories(stb_image INTERFACE ${stb_SOURCE_DIR})

add_library(tinygltf INTERFACE)
target_include_directories(tinygltf INTERFACE ${tinygltf_SOURCE_DIR})

# ---------------------------------------------------------------------------------------------------
# KTX: only the texture reader is needed, so just its files are downloaded. The whole repository is
# large and contains symbolic links, which cannot be extracted on Windows without extra privileges.
# ---------------------------------------------------------------------------------------------------

set(KTX_VERSION v3.0.1)
set(KTX_DIR ${FETCHCONTENT_BASE_DIR}/ktx-${KTX_VERSION})
set(KTX_FILES
    include/ktx.h                   7090cd2db6f5a7684951bce689e2ae9337744e11856d21f821e14a976f6b34af
    lib/checkheader.c               96106fe58718e1756c3a76a9a4ab3bf2a8e96b108a17a45cfaea7fbb2273610a
    lib/filestream.c                abb665b075cdc6be4a0a13a1d6cea20da5a74577d6dc78b4cc2ec560221423e8
    lib/filestream.h                0b5e3b9c0dc08e5d6513ba18619b9b64b95dd11a4193392609bd1b59166efdfe
    lib/gl_format.h                 f07fbfcb30892ae9b585a9e1c4da71f6ff593895b5a23431a704827f5d6a9302
    lib/hashlist.c                  25b221319666f87890af7af1acffa80cc0b284648690f7da9287e250e21f2f25
    lib/ktxint.h                    95ae6f155bb38d5fcab08cb776541fc5c6955160bd27f4aa2ed1e91408b016ab
    lib/memstream.c                 dce1d2678280b0ed51913db308e52b9e4a71ebb5ad19161433ae1eee71a5c0fa
    lib/memstream.h                 e8bf3305e2e58b5680f6709451fa272ea2a3daba15df46b26343787c5095089b
    lib/stream.h                    601ef9bee13f2dea2ae5d773cec2c284893e19e929c89bd0b15b90bb433c1841
    lib/swap.c                      e8fd23d0651b717dfa97fb8a2f7a6ebab676b20b25aef922ff2625f06953bd27
    lib/texture.c                   4052e29db147b88714ff60e67dcd3d57cfc7fd35410f771f36e5df50c41fb43b
    lib/uthash.h                    2e0f7084a8d6e420a4d0413f44c94b8bbe85daca86e83b77d99c0e8a625f6e92
    other_include/KHR/khrplatform.h 7631de0f2ce64747bfd893486eaa41aa08b9e8c5e5c6501b81c045c6ebf04b2a
)

while(KTX_FILES)
    list(POP_FRONT KTX_FILES file hash)
    # Does nothing when the file is already there with the expected checksum.
    file(DOWNLOAD
        https://raw.githubusercontent.com/KhronosGroup/KTX-Software/${KTX_VERSION}/${file}
        ${KTX_DIR}/${file}
        EXPECTED_HASH SHA256=${hash}
    )
endwhile()

add_library(ktx STATIC
    ${KTX_DIR}/lib/checkheader.c
    ${KTX_DIR}/lib/filestream.c
    ${KTX_DIR}/lib/hashlist.c
    ${KTX_DIR}/lib/memstream.c
    ${KTX_DIR}/lib/swap.c
    ${KTX_DIR}/lib/texture.c
)
target_include_directories(ktx PUBLIC ${KTX_DIR}/include ${KTX_DIR}/other_include)
