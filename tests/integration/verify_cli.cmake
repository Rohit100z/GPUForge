if(NOT DEFINED CLI_EXECUTABLE)
    message(FATAL_ERROR "CLI_EXECUTABLE is required")
endif()

if(NOT DEFINED CLI_SCENARIO)
    message(FATAL_ERROR "CLI_SCENARIO is required")
endif()

if(NOT DEFINED CLI_EXPECTED_VERSION)
    message(FATAL_ERROR "CLI_EXPECTED_VERSION is required")
endif()

set(arguments "")
set(expected_exit 0)
set(expected_stdout "")
set(expected_stderr "")

if(CLI_SCENARIO STREQUAL "no_arguments")
    set(expected_stdout "GPUForge ${CLI_EXPECTED_VERSION}\nHigh-performance heterogeneous computing suite\n")
elseif(CLI_SCENARIO STREQUAL "help")
    set(arguments "--help")
    string(CONCAT expected_stdout
        "Usage: gpuforge [COMMAND] [OPTIONS]\n\n"
        "Commands:\n"
        "  info                         Show build and hardware information\n"
        "  list-workloads               List available workloads\n"
        "  list-backends                List available CPU backends\n"
        "  benchmark --workload NAME    Benchmark a listed workload (default: matmul)\n\n"
        "Benchmark options:\n"
        "  --backend cpu|opencl         Select the CPU or OpenCL backend\n"
        "  --size N                     Vector length or square side\n"
        "  --rows M --inner K --cols N  Omit --inner for transpose and images\n"
        "  --algorithm NAME             naive, ikj, tiled, parallel, openmp, simd, opencl, opencl-tiled, all\n"
        "  --warmups N                  Warmup iterations (default: 1)\n"
        "  --repetitions N              Measured iterations (default: 3)\n"
        "  --threads N                  Worker threads (default: 1)\n"
        "  --tile-size N                CPU/GPU square tile size (default: 32)\n"
        "  --tune-workgroup             Measure supported OpenCL tiles 8, 16, and 32\n"
        "  --reuse-buffers on|off       Reuse OpenCL input/output buffers (default: on)\n"
        "  --seed N                     Deterministic input seed\n"
        "  --output PATH                Export report using the selected format\n"
        "  --format json|csv|both       Report format (default: json)\n"
        "  --abs-tolerance VALUE        Absolute validation tolerance\n"
        "  --rel-tolerance VALUE        Relative validation tolerance\n\n"
        "Options:\n"
        "  -h, --help                   Display this help message\n"
        "  -v, --version                Display the version\n")
elseif(CLI_SCENARIO STREQUAL "version")
    set(arguments "--version")
    set(expected_stdout "GPUForge ${CLI_EXPECTED_VERSION}\n")
elseif(CLI_SCENARIO STREQUAL "unknown")
    set(arguments "--unknown")
    set(expected_exit 2)
    set(expected_stderr "Error: unknown argument '--unknown'.\nRun 'gpuforge --help' for usage.\n")
elseif(CLI_SCENARIO STREQUAL "extra_arguments")
    set(arguments --help extra)
    set(expected_exit 2)
    set(expected_stderr "Error: unexpected extra arguments.\nRun 'gpuforge --help' for usage.\n")
elseif(CLI_SCENARIO STREQUAL "benchmark_smoke")
    set(arguments benchmark --workload matmul --backend cpu --rows 3 --inner 5
        --cols 7 --algorithm all --tile-size 4 --warmups 0 --repetitions 1
        --threads 2 --seed 41)
    set(expected_stdout "")
elseif(CLI_SCENARIO STREQUAL "info")
    set(arguments info)
    set(expected_stdout "")
elseif(CLI_SCENARIO STREQUAL "list_workloads")
    set(arguments list-workloads)
    set(expected_stdout "matmul  Dense float32 matrix multiplication\nvector-add\nvector-multiply\ndot-product\nsum\ntranspose\ngrayscale\nbox-blur\nsobel\n")
elseif(CLI_SCENARIO STREQUAL "list_backends")
    set(arguments list-backends)
    set(expected_stdout "")
elseif(CLI_SCENARIO STREQUAL "benchmark_invalid")
    set(arguments benchmark --repetitions 0)
    set(expected_exit 2)
    set(expected_stderr "Error: --repetitions must be a positive integer.\n")
else()
    message(FATAL_ERROR "Unknown CLI_SCENARIO: ${CLI_SCENARIO}")
endif()

execute_process(
    COMMAND "${CLI_EXECUTABLE}" ${arguments}
    RESULT_VARIABLE actual_exit
    OUTPUT_VARIABLE actual_stdout
    ERROR_VARIABLE actual_stderr
)

if(NOT "${actual_exit}" MATCHES "^-?[0-9]+$")
    message(FATAL_ERROR
        "Failed to launch '${CLI_EXECUTABLE}' for ${CLI_SCENARIO}: ${actual_exit}")
endif()

if(NOT actual_exit EQUAL expected_exit)
    message(FATAL_ERROR
        "Exit code mismatch for ${CLI_SCENARIO}: "
        "expected ${expected_exit}, got ${actual_exit}")
endif()

if(NOT CLI_SCENARIO STREQUAL "benchmark_smoke" AND
   NOT CLI_SCENARIO STREQUAL "info" AND
   NOT CLI_SCENARIO STREQUAL "list_backends" AND
   NOT actual_stdout STREQUAL expected_stdout)
    message(FATAL_ERROR
        "Stdout mismatch for ${CLI_SCENARIO}:\n"
        "Expected:\n${expected_stdout}\nActual:\n${actual_stdout}")
endif()

if(NOT actual_stderr STREQUAL expected_stderr)
    message(FATAL_ERROR
        "Stderr mismatch for ${CLI_SCENARIO}:\n"
        "Expected:\n${expected_stderr}\nActual:\n${actual_stderr}")
endif()

if(CLI_SCENARIO STREQUAL "info")
    foreach(required_text IN ITEMS
            "GPUForge ${CLI_EXPECTED_VERSION}"
            "Operating system:"
            "CPU:"
            "Compiler:"
            "Git commit:")
        string(FIND "${actual_stdout}" "${required_text}" found_at)
        if(found_at EQUAL -1)
            message(FATAL_ERROR
                "Info output did not contain '${required_text}':\n${actual_stdout}")
        endif()
    endforeach()
elseif(CLI_SCENARIO STREQUAL "list_backends")
    foreach(required_text IN ITEMS "cpu: available" "openmp:" "simd:" "opencl:")
        string(FIND "${actual_stdout}" "${required_text}" found_at)
        if(found_at EQUAL -1)
            message(FATAL_ERROR
                "Backend output did not contain '${required_text}':\n${actual_stdout}")
        endif()
    endforeach()
elseif(CLI_SCENARIO STREQUAL "benchmark_smoke")
    foreach(required_text IN ITEMS
            "3x5 * 5x7"
            "algorithm,status"
            "naive,passed,"
            "ikj,passed,"
            "tiled,passed,"
            "parallel,passed,"
            "openmp,"
            "simd,"
            "opencl,")
        string(FIND "${actual_stdout}" "${required_text}" found_at)
        if(found_at EQUAL -1)
            message(FATAL_ERROR
                "Benchmark smoke output did not contain '${required_text}':\n${actual_stdout}")
        endif()
    endforeach()
endif()
