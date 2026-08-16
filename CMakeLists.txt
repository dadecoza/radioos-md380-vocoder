cmake_minimum_required(VERSION 3.20)
project(radioos_md380_vocoder VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(CTest)
set(RMDV_TEST_FIRMWARE "" CACHE FILEPATH "D002.032.bin for firmware tests")
set(RMDV_TEST_CORE "" CACHE FILEPATH "d02032-core.img for firmware tests")
set(RMDV_BACKEND "AUTO" CACHE STRING "AUTO, DYNARMIC, or NATIVE_ARMV7")
set_property(CACHE RMDV_BACKEND PROPERTY STRINGS AUTO DYNARMIC NATIVE_ARMV7)

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" RMDV_PROCESSOR)
if(RMDV_BACKEND STREQUAL "AUTO")
    if((ANDROID AND ANDROID_ABI STREQUAL "armeabi-v7a") OR
            RMDV_PROCESSOR MATCHES "^(armv7|armv7l|arm)$")
        set(RMDV_SELECTED_BACKEND NATIVE_ARMV7)
    else()
        set(RMDV_SELECTED_BACKEND DYNARMIC)
    endif()
else()
    set(RMDV_SELECTED_BACKEND "${RMDV_BACKEND}")
endif()

set(RMDV_SOURCES src/firmware_runtime.cpp src/rmdv_abi.cpp)
if(RMDV_SELECTED_BACKEND STREQUAL "NATIVE_ARMV7")
    if(NOT ((ANDROID AND ANDROID_ABI STREQUAL "armeabi-v7a") OR
            CMAKE_SIZEOF_VOID_P EQUAL 4 AND RMDV_PROCESSOR MATCHES "arm"))
        message(FATAL_ERROR "NATIVE_ARMV7 requires a 32-bit ARM target")
    endif()
    list(APPEND RMDV_SOURCES src/runtime_native_armv7.cpp)
elseif(RMDV_SELECTED_BACKEND STREQUAL "DYNARMIC")
    include(FetchContent)
    set(DYNARMIC_TESTS OFF CACHE BOOL "" FORCE)
    set(DYNARMIC_USE_ARMV7 ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        dynarmic
        GIT_REPOSITORY https://github.com/yuzu-mirror/dynarmic.git
        GIT_TAG 9d4582339990d4eae53f1dc7160686920fc2075c
    )
    FetchContent_MakeAvailable(dynarmic)
    list(APPEND RMDV_SOURCES src/runtime_dynarmic.cpp
        third_party/md380_vocoder_dynarmic/md380_vocoder.cpp)
else()
    message(FATAL_ERROR "Unknown RMDV_BACKEND=${RMDV_SELECTED_BACKEND}")
endif()

if(ANDROID)
    set(RMDV_LIBRARY_TYPE STATIC)
else()
    set(RMDV_LIBRARY_TYPE SHARED)
endif()

add_library(
    radioos_md380_vocoder ${RMDV_LIBRARY_TYPE}
    ${RMDV_SOURCES}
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
if(RMDV_SELECTED_BACKEND STREQUAL "DYNARMIC")
    target_link_libraries(radioos_md380_vocoder PRIVATE dynarmic)
endif()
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
if(ANDROID)
    target_link_options(rmdv_probe PRIVATE "-pie")
endif()
target_compile_options(
    rmdv_probe PRIVATE
    $<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

if(BUILD_TESTING)
    add_executable(rmdv_abi_test tests/abi_test.cpp)
    target_link_libraries(rmdv_abi_test PRIVATE radioos_md380_vocoder)
    add_test(NAME rmdv_abi_test COMMAND rmdv_abi_test)
    add_executable(rmdv_firmware_test tests/firmware_test.cpp)
    target_link_libraries(rmdv_firmware_test PRIVATE radioos_md380_vocoder)
    if(RMDV_TEST_FIRMWARE AND RMDV_TEST_CORE)
        add_test(NAME rmdv_firmware_test COMMAND rmdv_firmware_test
            "${RMDV_TEST_FIRMWARE}" "${RMDV_TEST_CORE}")
    endif()
endif()

install(TARGETS radioos_md380_vocoder rmdv_probe)
install(FILES include/radioos_md380_vocoder.h DESTINATION include)
