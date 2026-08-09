cmake_minimum_required(VERSION 3.20)
project(radioos_md380_vocoder VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(CTest)
include(FetchContent)

set(DYNARMIC_TESTS OFF CACHE BOOL "" FORCE)
set(DYNARMIC_USE_ARMV7 ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    dynarmic
    GIT_REPOSITORY https://github.com/yuzu-mirror/dynarmic.git
    GIT_TAG 9d4582339990d4eae53f1dc7160686920fc2075c
)
FetchContent_MakeAvailable(dynarmic)

add_library(
    radioos_md380_vocoder SHARED
    src/firmware_runtime.cpp
    src/rmdv_abi.cpp
    third_party/md380_vocoder_dynarmic/md380_vocoder.cpp
)
target_include_directories(
    radioos_md380_vocoder
    PUBLIC include
    PRIVATE
        src
        third_party/md380_vocoder_dynarmic
        third_party/picosha2
)
target_compile_definitions(radioos_md380_vocoder PRIVATE RMDV_BUILDING=1)
target_link_libraries(radioos_md380_vocoder PRIVATE dynarmic)
target_compile_options(
    radioos_md380_vocoder PRIVATE
    $<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)
set_target_properties(
    radioos_md380_vocoder PROPERTIES
    OUTPUT_NAME radioos_md380_vocoder
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

add_executable(rmdv_probe tools/rmdv_probe.cpp)
target_link_libraries(rmdv_probe PRIVATE radioos_md380_vocoder)
target_compile_options(
    rmdv_probe PRIVATE
    $<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

if(BUILD_TESTING)
    add_executable(rmdv_abi_test tests/abi_test.cpp)
    target_link_libraries(rmdv_abi_test PRIVATE radioos_md380_vocoder)
    add_test(NAME rmdv_abi_test COMMAND rmdv_abi_test)
endif()

install(TARGETS radioos_md380_vocoder rmdv_probe)
install(FILES include/radioos_md380_vocoder.h DESTINATION include)
