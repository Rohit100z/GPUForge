cmake_minimum_required(VERSION 3.20)

project(GPUForge
    VERSION 0.1.0
    DESCRIPTION "High-performance heterogeneous computing suite"
    LANGUAGES CXX
)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GPUFORGE_ENABLE_OPENMP "Enable the OpenMP matrix multiplication backend when available" ON)

find_package(Threads REQUIRED)
if(GPUFORGE_ENABLE_OPENMP)
    find_package(OpenMP QUIET COMPONENTS CXX)
endif()

add_library(gpuforge-core
    src/core/application.cpp
    src/cpu/matrix.cpp
    src/cpu/matrix_multiplication.cpp
)

target_include_directories(gpuforge-core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(gpuforge-core PUBLIC Threads::Threads)
if(GPUFORGE_ENABLE_OPENMP AND OpenMP_CXX_FOUND)
    target_link_libraries(gpuforge-core PUBLIC OpenMP::OpenMP_CXX)
    target_compile_definitions(gpuforge-core PUBLIC GPUFORGE_HAS_OPENMP=1)
    message(STATUS "GPUForge OpenMP backend enabled")
else()
    message(STATUS "GPUForge OpenMP backend unavailable; using the portable fallback")
endif()

target_compile_features(gpuforge-core PUBLIC cxx_std_17)
target_compile_definitions(gpuforge-core
    PUBLIC
        GPUFORGE_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(gpuforge-core PRIVATE /W4 /permissive-)
else()
    target_compile_options(gpuforge-core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(gpuforge src/main.cpp)

target_link_libraries(gpuforge PRIVATE gpuforge-core)

if(MSVC)
    target_compile_options(gpuforge PRIVATE /W4 /permissive-)
else()
    target_compile_options(gpuforge PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
        URL_HASH SHA256=8ad598c73ad796e0d8280b082cebd82a630d73e73cd3c70057938a6501bba5d7
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests/unit)
    add_subdirectory(tests/integration)
endif()
