#include "gpuforge/benchmark/metadata.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <thread>

#if defined(_M_X64) || defined(_M_IX86)
#include <intrin.h>
#elif defined(__i386__) || defined(__x86_64__)
#include <cpuid.h>
#endif

#ifndef GPUFORGE_VERSION
#define GPUFORGE_VERSION "unknown"
#endif
#ifndef GPUFORGE_GIT_COMMIT_HASH
#define GPUFORGE_GIT_COMMIT_HASH "unknown"
#endif
#ifndef GPUFORGE_COMPILER_ID
#define GPUFORGE_COMPILER_ID "unknown"
#endif
#ifndef GPUFORGE_COMPILER_VERSION
#define GPUFORGE_COMPILER_VERSION "unknown"
#endif
#ifndef GPUFORGE_BUILD_CONFIGURATION
#define GPUFORGE_BUILD_CONFIGURATION "unknown"
#endif

namespace gpuforge::benchmark {
namespace {

std::string utc_timestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    std::tm utc_time{};
#if defined(_WIN32)
    gmtime_s(&utc_time, &now);
#else
    gmtime_r(&now, &utc_time);
#endif
    std::ostringstream output;
    output << std::put_time(&utc_time, "%Y-%m-%dT%H:%M:%SZ");
    return output.str();
}

std::string cpu_brand() {
    char brand[49]{};
#if defined(_M_X64) || defined(_M_IX86)
    int registers[4]{};
    __cpuid(registers, static_cast<int>(0x80000000U));
    if (static_cast<unsigned int>(registers[0]) < 0x80000004U) {
        return "unavailable";
    }
    for (int leaf = 0; leaf < 3; ++leaf) {
        __cpuid(registers, static_cast<int>(0x80000002U + leaf));
        for (int index = 0; index < 4; ++index) {
            const unsigned int value = static_cast<unsigned int>(registers[index]);
            const std::size_t offset =
                static_cast<std::size_t>(leaf * 16 + index * 4);
            brand[offset] = static_cast<char>(value & 0xFFU);
            brand[offset + 1] = static_cast<char>((value >> 8U) & 0xFFU);
            brand[offset + 2] = static_cast<char>((value >> 16U) & 0xFFU);
            brand[offset + 3] = static_cast<char>((value >> 24U) & 0xFFU);
        }
    }
#elif defined(__i386__) || defined(__x86_64__)
    unsigned int registers[4]{};
    if (__get_cpuid_max(0x80000000U, nullptr) < 0x80000004U) {
        return "unavailable";
    }
    for (unsigned int leaf = 0; leaf < 3; ++leaf) {
        if (__get_cpuid(0x80000002U + leaf, &registers[0], &registers[1],
                        &registers[2], &registers[3]) == 0) {
            return "unavailable";
        }
        for (std::size_t index = 0; index < 4; ++index) {
            const std::size_t offset = static_cast<std::size_t>(leaf) * 16 + index * 4;
            brand[offset] = static_cast<char>(registers[index] & 0xFFU);
            brand[offset + 1] = static_cast<char>((registers[index] >> 8U) & 0xFFU);
            brand[offset + 2] = static_cast<char>((registers[index] >> 16U) & 0xFFU);
            brand[offset + 3] = static_cast<char>((registers[index] >> 24U) & 0xFFU);
        }
    }
#else
    return "unavailable";
#endif

    const std::string result(brand);
    const std::size_t first = result.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "unavailable";
    }
    const std::size_t last = result.find_last_not_of(" \t\r\n");
    return result.substr(first, last - first + 1);
}

std::string operating_system() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
    return "macOS";
#elif defined(__linux__)
    return "Linux";
#else
    return "unavailable";
#endif
}

} // namespace

BenchmarkMetadata collect_metadata() {
    BenchmarkMetadata metadata;
    metadata.timestamp_utc = utc_timestamp();
    metadata.gpuforge_version = GPUFORGE_VERSION;
    metadata.git_commit = GPUFORGE_GIT_COMMIT_HASH;
    if (metadata.git_commit.empty() || metadata.git_commit == "unknown") {
        metadata.git_commit = "unavailable";
    }
    metadata.operating_system = operating_system();
    metadata.cpu_model = cpu_brand();
    metadata.logical_cpu_count = static_cast<std::size_t>(std::thread::hardware_concurrency());
    metadata.compiler = GPUFORGE_COMPILER_ID;
    metadata.compiler_version = GPUFORGE_COMPILER_VERSION;
    metadata.build_configuration = GPUFORGE_BUILD_CONFIGURATION[0] == '\0'
                                      ? "unavailable"
                                      : GPUFORGE_BUILD_CONFIGURATION;
    if (metadata.compiler.empty() || metadata.compiler == "unknown") {
        metadata.compiler = "unavailable";
    }
    if (metadata.compiler_version.empty() || metadata.compiler_version == "unknown") {
        metadata.compiler_version = "unavailable";
    }
    if (metadata.build_configuration == "unknown") {
        metadata.build_configuration = "unavailable";
    }
    return metadata;
}

} // namespace gpuforge::benchmark
