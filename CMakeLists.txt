cmake_minimum_required(VERSION 3.20)

project(GPUForge
    VERSION 1.0.0
    DESCRIPTION "High-performance heterogeneous computing suite"
    LANGUAGES CXX
)

include(CTest)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

option(GPUFORGE_ENABLE_SANITIZERS "Enable ASan and UBSan on Linux with GCC or Clang" OFF)
if(GPUFORGE_ENABLE_SANITIZERS)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
        message(FATAL_ERROR "The combined ASan/UBSan configuration requires Linux GCC or Clang")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GPUFORGE_ENABLE_OPENMP "Enable the OpenMP matrix multiplication backend when available" ON)
option(GPUFORGE_ENABLE_SIMD "Enable compiler-supported SSE2 matrix multiplication" ON)
option(GPUFORGE_ENABLE_OPENCL "Enable the optional dynamic OpenCL GPU backend" ON)

find_package(Threads REQUIRED)
if(GPUFORGE_ENABLE_OPENMP)
    find_package(OpenMP QUIET COMPONENTS CXX)
endif()
if(GPUFORGE_ENABLE_SIMD)
    include(CheckCXXSourceCompiles)
    check_cxx_source_compiles(
        "#if !defined(_M_X64) && !defined(_M_AMD64) && !defined(__x86_64__)
        #error SSE2 is only enabled when guaranteed by the x64 ABI
        #endif
        #include <emmintrin.h>
        int main() {
            __m128 values = _mm_setzero_ps();
            values = _mm_add_ps(values, _mm_mul_ps(values, values));
            return _mm_cvtsi128_si32(_mm_castps_si128(values));
        }"
        GPUFORGE_COMPILER_HAS_X64_SSE2
    )
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    kernels/opencl/vector_add.cl kernels/opencl/workloads.cl)
file(READ kernels/opencl/vector_add.cl VECTOR_ADD_SOURCE)
file(READ kernels/opencl/workloads.cl WORKLOAD_SOURCE)
configure_file(src/gpu/workload_source.hpp.in generated/workload_source.hpp @ONLY)

add_library(gpuforge-core
    src/core/application.cpp
    src/benchmark/benchmark.cpp
    src/benchmark/metadata.cpp
    src/benchmark/numerical_validation.cpp
    src/benchmark/result_export.cpp
    src/benchmark/statistics.cpp
    src/cpu/workload.cpp
    src/cpu/matrix.cpp
    src/cpu/matrix_multiplication.cpp
    src/gpu/opencl_backend.cpp
)

target_include_directories(gpuforge-core
    PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(gpuforge-core PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(GPUFORGE_ENABLE_OPENMP AND OpenMP_CXX_FOUND)
    target_link_libraries(gpuforge-core PUBLIC OpenMP::OpenMP_CXX)
    target_compile_definitions(gpuforge-core PUBLIC GPUFORGE_HAS_OPENMP=1)
    message(STATUS "GPUForge OpenMP backend enabled")
else()
    message(STATUS "GPUForge OpenMP backend unavailable; using the portable fallback")
endif()
if(GPUFORGE_ENABLE_SIMD AND GPUFORGE_COMPILER_HAS_X64_SSE2)
    target_compile_definitions(gpuforge-core PUBLIC GPUFORGE_HAS_SIMD=1)
    message(STATUS "GPUForge SSE2 SIMD backend enabled")
else()
    message(STATUS "GPUForge SSE2 SIMD backend unavailable; using the portable fallback")
endif()

target_compile_features(gpuforge-core PUBLIC cxx_std_17)
target_compile_definitions(gpuforge-core
    PUBLIC
        GPUFORGE_VERSION="${PROJECT_VERSION}"
)
if(GPUFORGE_ENABLE_OPENCL)
    target_compile_definitions(gpuforge-core PUBLIC GPUFORGE_ENABLE_OPENCL=1)
    message(STATUS "GPUForge OpenCL backend enabled; runtime availability is detected dynamically")
else()
    target_compile_definitions(gpuforge-core PUBLIC GPUFORGE_ENABLE_OPENCL=0)
    message(STATUS "GPUForge OpenCL backend disabled")
endif()

find_package(Git QUIET)
set(GPUFORGE_GIT_COMMIT_HASH "unknown")
if(Git_FOUND)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE GPUFORGE_GIT_COMMIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE GPUFORGE_GIT_RESULT
    )
    if(NOT GPUFORGE_GIT_RESULT EQUAL 0 OR GPUFORGE_GIT_COMMIT_HASH STREQUAL "")
        set(GPUFORGE_GIT_COMMIT_HASH "unknown")
    endif()
endif()

target_compile_definitions(gpuforge-core
    PUBLIC
        GPUFORGE_GIT_COMMIT_HASH="${GPUFORGE_GIT_COMMIT_HASH}"
        GPUFORGE_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}"
        GPUFORGE_COMPILER_VERSION="${CMAKE_CXX_COMPILER_VERSION}"
        GPUFORGE_BUILD_CONFIGURATION="${CMAKE_BUILD_TYPE}"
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

include(cmake/Packaging.cmake)
