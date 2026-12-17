add_library(CommonRef INTERFACE ref.h ref_traits.h allocation_strategy.h reference_counter.h reference_counter_with_metadata.h reference_counter_with_metadata_hashing.h)

target_include_directories(CommonRef INTERFACE ${PROJECT_SOURCE_DIR})
target_include_directories(CommonRef INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})