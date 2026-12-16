add_test(
    NAME cli.no_arguments
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=no_arguments"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.help
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=help"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.version
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=version"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.unknown
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=unknown"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.extra_arguments
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=extra_arguments"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.benchmark_smoke
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=benchmark_smoke"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.info
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=info"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.list_workloads
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=list_workloads"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.list_backends
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=list_backends"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

add_test(
    NAME cli.benchmark_invalid
    COMMAND "${CMAKE_COMMAND}"
        "-DCLI_EXECUTABLE=$<TARGET_FILE:gpuforge>"
        "-DCLI_EXPECTED_VERSION=${PROJECT_VERSION}"
        "-DCLI_SCENARIO=benchmark_invalid"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/verify_cli.cmake"
)

foreach(workload IN ITEMS matmul vector-add vector-multiply dot-product sum transpose grayscale box-blur sobel)
    add_test(NAME benchmark.smoke.${workload}
        COMMAND "${CMAKE_COMMAND}"
            "-DCLI=$<TARGET_FILE:gpuforge>"
            "-DWORKLOAD=${workload}"
            "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/smoke/${workload}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/benchmark_smoke.cmake")
endforeach()

add_test(NAME release.version_matches
    COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
        "-DRELEASE_TAG=v${PROJECT_VERSION}" -P "${PROJECT_SOURCE_DIR}/scripts/check-release-version.cmake")
math(EXPR next_patch "${PROJECT_VERSION_PATCH} + 1")
add_test(NAME release.version_mismatch
    COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
        "-DRELEASE_TAG=v${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${next_patch}"
        -P "${PROJECT_SOURCE_DIR}/scripts/check-release-version.cmake")
set_tests_properties(release.version_mismatch PROPERTIES WILL_FAIL TRUE)
