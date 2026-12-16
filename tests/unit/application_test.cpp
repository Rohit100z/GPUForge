#include "gpuforge/core/application.hpp"

#include <gtest/gtest.h>

#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

#ifndef GPUFORGE_TEST_VERSION
#error "GPUFORGE_TEST_VERSION must be provided by CMake"
#endif

namespace {

struct CliOutput {
    std::ostringstream output;
    std::ostringstream error;
};

int run_application(CliOutput& streams, std::initializer_list<const char*> arguments) {
    std::vector<std::string> owned_arguments;
    owned_arguments.reserve(arguments.size());
    for (const char* argument : arguments) {
        owned_arguments.emplace_back(argument);
    }
    std::vector<char*> argv;
    argv.reserve(owned_arguments.size() + 2);

    std::string executable = "gpuforge";
    argv.push_back(executable.data());
    for (auto& argument : owned_arguments) {
        argv.push_back(argument.data());
    }
    argv.push_back(nullptr);

    return gpuforge::core::run_application(static_cast<int>(argv.size() - 1), argv.data(),
                                           streams.output, streams.error);
}

TEST(ApplicationTest, NameAndVersion) {
    EXPECT_STREQ(gpuforge::core::project_name, "GPUForge");
    EXPECT_STREQ(gpuforge::core::project_version, GPUFORGE_TEST_VERSION);
}

TEST(ApplicationTest, NoArguments) {
    CliOutput streams;
    const int exit_code = run_application(streams, {});

    EXPECT_EQ(exit_code, 0);
    EXPECT_TRUE(streams.error.str().empty());
    EXPECT_EQ(streams.output.str(), std::string("GPUForge ") + GPUFORGE_TEST_VERSION +
                                        "\nHigh-performance heterogeneous computing suite\n");
}

TEST(ApplicationTest, HelpArguments) {
    for (const char* argument : {"-h", "--help"}) {
        CliOutput streams;
        const int exit_code = run_application(streams, {argument});

        EXPECT_EQ(exit_code, 0);
        EXPECT_TRUE(streams.error.str().empty());
        EXPECT_NE(streams.output.str().find("Usage: gpuforge [COMMAND]"), std::string::npos);
    }
}

TEST(ApplicationTest, VersionArguments) {
    for (const char* argument : {"-v", "--version"}) {
        CliOutput streams;
        const int exit_code = run_application(streams, {argument});

        EXPECT_EQ(exit_code, 0);
        EXPECT_TRUE(streams.error.str().empty());
        EXPECT_EQ(streams.output.str(), std::string("GPUForge ") + GPUFORGE_TEST_VERSION + "\n");
    }
}

TEST(ApplicationTest, UnknownArgument) {
    CliOutput streams;
    const int exit_code = run_application(streams, {"--unknown"});

    EXPECT_EQ(exit_code, 2);
    EXPECT_TRUE(streams.output.str().empty());
    EXPECT_EQ(streams.error.str(), "Error: unknown argument '--unknown'.\n"
                                   "Run 'gpuforge --help' for usage.\n");
}

TEST(ApplicationTest, ExtraArguments) {
    CliOutput streams;
    const int exit_code = run_application(streams, {"--help", "extra"});

    EXPECT_EQ(exit_code, 2);
    EXPECT_TRUE(streams.output.str().empty());
    EXPECT_EQ(streams.error.str(), "Error: unexpected extra arguments.\n"
                                   "Run 'gpuforge --help' for usage.\n");
}

TEST(ApplicationTest, RejectsInvalidOpenClBufferReuseSetting) {
    CliOutput streams;
    const int exit_code = run_application(streams, {"benchmark", "--reuse-buffers", "sometimes"});

    EXPECT_EQ(exit_code, 2);
    EXPECT_TRUE(streams.output.str().empty());
    EXPECT_EQ(streams.error.str(), "Error: --reuse-buffers must be on or off.\n");
}

TEST(ApplicationTest, RejectsWorkgroupTuningWithoutOpenClAlgorithm) {
    CliOutput streams;
    const int exit_code =
        run_application(streams, {"benchmark", "--backend", "cpu", "--tune-workgroup"});

    EXPECT_EQ(exit_code, 2);
    EXPECT_TRUE(streams.output.str().empty());
    EXPECT_EQ(streams.error.str(), "Error: --tune-workgroup requires an OpenCL algorithm.\n");
}

} // namespace

TEST(WorkloadCli, RejectsMismatchedOptions) {
    CliOutput streams;
    EXPECT_EQ(
        run_application(streams, {"benchmark", "--workload", "sum", "--rows", "3", "--cols", "5"}),
        2);
    EXPECT_EQ(run_application(streams, {"benchmark", "--workload", "sobel", "--tile-size", "8"}),
              2);
    EXPECT_EQ(run_application(
                  streams, {"benchmark", "--workload", "transpose", "--rows", "5", "--cols", "3"}),
              0);
}
