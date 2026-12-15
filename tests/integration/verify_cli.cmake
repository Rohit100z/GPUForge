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
    set(expected_stdout "Usage: gpuforge [OPTION]\n\nOptions:\n  -h, --help      Display this help message\n  -v, --version   Display the version\n")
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

if(NOT actual_stdout STREQUAL expected_stdout)
    message(FATAL_ERROR
        "Stdout mismatch for ${CLI_SCENARIO}:\n"
        "Expected:\n${expected_stdout}\nActual:\n${actual_stdout}")
endif()

if(NOT actual_stderr STREQUAL expected_stderr)
    message(FATAL_ERROR
        "Stderr mismatch for ${CLI_SCENARIO}:\n"
        "Expected:\n${expected_stderr}\nActual:\n${actual_stderr}")
endif()
