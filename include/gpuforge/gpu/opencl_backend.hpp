#pragma once

#include "gpuforge/core/workload.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace gpuforge::gpu {

struct OpenCLDeviceInfo {
    std::string platform_name;
    std::string platform_vendor;
    std::string platform_version;
    std::string device_name;
    std::string device_vendor;
    std::string device_version;
    std::string driver_version;
    std::uint32_t compute_units = 0;
    std::uint64_t global_memory_bytes = 0;
    std::uint64_t max_alloc_bytes = 0;
    std::uint64_t local_memory_bytes = 0;
    std::uint64_t max_work_group_size = 0;
    std::vector<std::size_t> max_work_item_sizes;
};

struct OpenCLKernelLimits {
    std::size_t max_work_group_size = 0;
    std::size_t preferred_work_group_size_multiple = 0;
    std::uint64_t local_memory_bytes = 0;
    std::uint64_t required_local_memory_bytes = 0;
    double program_build_milliseconds = 0.0;
};

struct OpenCLTiming {
    double host_to_device_ms = 0.0;
    double kernel_ms = 0.0;
    double device_to_host_ms = 0.0;
    double end_to_end_ms = 0.0;
    double program_build_ms = 0.0;
    std::size_t tile_size = 0;
    std::size_t global_work_rows = 0;
    std::size_t global_work_cols = 0;
    std::size_t local_work_rows = 0;
    std::size_t local_work_cols = 0;
    OpenCLKernelLimits kernel_limits;
    bool buffers_reused = false;
};

struct OpenCLVectorAddResult {
    std::vector<float> values;
    OpenCLTiming timing;
};

bool opencl_available() noexcept;
std::vector<OpenCLDeviceInfo> enumerate_opencl_devices();

class OpenCLBackend {
  public:
    OpenCLBackend();
    ~OpenCLBackend();

    OpenCLBackend(const OpenCLBackend&) = delete;
    OpenCLBackend& operator=(const OpenCLBackend&) = delete;
    OpenCLBackend(OpenCLBackend&&) noexcept;
    OpenCLBackend& operator=(OpenCLBackend&&) noexcept;

    bool available() const noexcept;
    OpenCLDeviceInfo device_info() const;
    double initialization_milliseconds() const noexcept;
    OpenCLKernelLimits tiled_kernel_limits(std::size_t tile_size);

    std::pair<cpu::Matrix, OpenCLTiming> execute(Shape shape, const std::vector<float>& a,
                                                 const std::vector<float>& b = {});
    OpenCLVectorAddResult vector_add(const std::vector<float>& lhs, const std::vector<float>& rhs);
    std::pair<cpu::Matrix, OpenCLTiming>
    multiply_naive(const cpu::Matrix& lhs, const cpu::Matrix& rhs, bool reuse_buffers = true);
    std::pair<cpu::Matrix, OpenCLTiming> multiply_tiled(const cpu::Matrix& lhs,
                                                        const cpu::Matrix& rhs,
                                                        std::size_t tile_size,
                                                        bool reuse_buffers = true);

  private:
    struct Implementation;
    Implementation* implementation_ = nullptr;
};

} // namespace gpuforge::gpu
