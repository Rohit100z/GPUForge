add_executable(gpuforge-unit-tests
    workload_test.cpp
    application_test.cpp
    benchmark_test.cpp
    numerical_validation_test.cpp
    opencl_backend_test.cpp
    matrix_test.cpp
    matrix_multiplication_test.cpp
)

target_compile_definitions(gpuforge-unit-tests
    PRIVATE
        GPUFORGE_TEST_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(gpuforge-unit-tests
    PRIVATE
        gpuforge-core
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(gpuforge-unit-tests
    DISCOVERY_MODE PRE_TEST
    DISCOVERY_TIMEOUT 90
)
