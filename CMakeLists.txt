cmake_minimum_required(VERSION 3.20)

project(GPUForge
    VERSION 0.1.0
    DESCRIPTION "High-performance heterogeneous computing suite"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(gpuforge-core
    src/core/application.cpp
)

target_include_directories(gpuforge-core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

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
