#include "gpuforge/gpu/opencl_backend.hpp"

#include <chrono>
#include <cstring>
#include <limits>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace gpuforge::gpu {
namespace {

using cl_int = int;
using cl_uint = unsigned int;
using cl_ulong = unsigned long long;
using cl_platform_id = void*;
using cl_device_id = void*;
using cl_context = void*;
using cl_command_queue = void*;
using cl_mem = void*;
using cl_program = void*;
using cl_kernel = void*;
using cl_event = void*;
using cl_context_properties = intptr_t;
using cl_device_type = cl_ulong;

constexpr cl_int CL_SUCCESS_VALUE = 0;
constexpr cl_uint CL_TRUE = 1;
constexpr cl_ulong CL_MEM_READ_WRITE = 1ULL << 0U;
constexpr cl_ulong CL_MEM_WRITE_ONLY = 1ULL << 1U;
constexpr cl_ulong CL_MEM_READ_ONLY = 1ULL << 2U;
constexpr cl_ulong CL_MEM_COPY_HOST_PTR = 1ULL << 5U;
constexpr cl_ulong CL_DEVICE_TYPE_GPU = 1ULL << 2U;
constexpr cl_ulong CL_QUEUE_PROFILING_ENABLE = 1ULL << 1U;
constexpr cl_uint CL_CONTEXT_PLATFORM = 0x1084U;
constexpr cl_uint CL_PROGRAM_BUILD_LOG = 0x1183U;
constexpr cl_uint CL_PROFILING_COMMAND_START = 0x1282U;
constexpr cl_uint CL_PROFILING_COMMAND_END = 0x1283U;

constexpr cl_uint CL_PLATFORM_PROFILE = 0x0900U;
constexpr cl_uint CL_PLATFORM_VERSION = 0x0901U;
constexpr cl_uint CL_PLATFORM_NAME = 0x0902U;
constexpr cl_uint CL_PLATFORM_VENDOR = 0x0903U;

constexpr cl_uint CL_DEVICE_MAX_COMPUTE_UNITS = 0x1002U;
constexpr cl_uint CL_DEVICE_MAX_WORK_ITEM_DIMENSIONS = 0x1003U;
constexpr cl_uint CL_DEVICE_MAX_WORK_GROUP_SIZE = 0x1004U;
constexpr cl_uint CL_DEVICE_MAX_WORK_ITEM_SIZES = 0x1005U;
constexpr cl_uint CL_DEVICE_ADDRESS_BITS = 0x1013U;
constexpr cl_uint CL_DEVICE_MAX_MEM_ALLOC_SIZE = 0x1010U;
constexpr cl_uint CL_DEVICE_GLOBAL_MEM_SIZE = 0x101FU;
constexpr cl_uint CL_DEVICE_LOCAL_MEM_SIZE = 0x1023U;
constexpr cl_uint CL_DEVICE_NAME = 0x102BU;
constexpr cl_uint CL_DEVICE_VENDOR = 0x102CU;
constexpr cl_uint CL_DEVICE_VERSION = 0x102FU;
constexpr cl_uint CL_DRIVER_VERSION = 0x102DU;
constexpr cl_uint CL_KERNEL_WORK_GROUP_SIZE = 0x11B0U;
constexpr cl_uint CL_KERNEL_LOCAL_MEM_SIZE = 0x11B2U;
constexpr cl_uint CL_KERNEL_PREFERRED_WORK_GROUP_SIZE_MULTIPLE = 0x11B3U;

using FN_clGetPlatformIDs = cl_int (*)(cl_uint, cl_platform_id*, cl_uint*);
using FN_clGetPlatformInfo = cl_int (*)(cl_platform_id, cl_uint, size_t, void*, size_t*);
using FN_clGetDeviceIDs = cl_int (*)(cl_platform_id, cl_device_type, cl_uint, cl_device_id*, cl_uint*);
using FN_clGetDeviceInfo = cl_int (*)(cl_device_id, cl_uint, size_t, void*, size_t*);
using FN_clCreateContext = cl_context (*)(const cl_context_properties*, cl_uint, const cl_device_id*, void (*)(const char*, const void*, size_t, void*), void*, cl_int*);
using FN_clCreateCommandQueue = cl_command_queue (*)(cl_context, cl_device_id, cl_ulong, cl_int*);
using FN_clCreateBuffer = cl_mem (*)(cl_context, cl_ulong, size_t, void*, cl_int*);
using FN_clCreateProgramWithSource = cl_program (*)(cl_context, cl_uint, const char**, const size_t*, cl_int*);
using FN_clBuildProgram = cl_int (*)(cl_program, cl_uint, const cl_device_id*, const char*, void (*)(cl_program, void*), void*);
using FN_clGetProgramBuildInfo = cl_int (*)(cl_program, cl_device_id, cl_uint, size_t, void*, size_t*);
using FN_clCreateKernel = cl_kernel (*)(cl_program, const char*, cl_int*);
using FN_clReleaseKernel = cl_int (*)(cl_kernel);
using FN_clReleaseProgram = cl_int (*)(cl_program);
using FN_clReleaseMemObject = cl_int (*)(cl_mem);
using FN_clReleaseEvent = cl_int (*)(cl_event);
using FN_clReleaseCommandQueue = cl_int (*)(cl_command_queue);
using FN_clReleaseContext = cl_int (*)(cl_context);
using FN_clSetKernelArg = cl_int (*)(cl_kernel, cl_uint, size_t, const void*);
using FN_clEnqueueWriteBuffer = cl_int (*)(cl_command_queue, cl_mem, cl_uint, size_t, size_t, const void*, cl_uint, const cl_event*, cl_event*);
using FN_clEnqueueReadBuffer = cl_int (*)(cl_command_queue, cl_mem, cl_uint, size_t, size_t, void*, cl_uint, const cl_event*, cl_event*);
using FN_clEnqueueNDRangeKernel = cl_int (*)(cl_command_queue, cl_kernel, cl_uint, const size_t*, const size_t*, const size_t*, cl_uint, const cl_event*, cl_event*);
using FN_clFinish = cl_int (*)(cl_command_queue);
using FN_clGetEventProfilingInfo = cl_int (*)(cl_event, cl_uint, size_t, void*, size_t*);
using FN_clGetKernelWorkGroupInfo = cl_int (*)(cl_kernel, cl_device_id, cl_uint, size_t, void*, size_t*);
using FN_clReleaseObject = cl_int (*)(void*);

class LibraryHandle {
public:
    LibraryHandle() = default;
    explicit LibraryHandle(void* handle) : handle_(handle) {}
    ~LibraryHandle() {
#if defined(_WIN32)
        if (handle_ != nullptr) {
            FreeLibrary(static_cast<HMODULE>(handle_));
        }
#else
        if (handle_ != nullptr) {
            dlclose(handle_);
        }
#endif
    }

    LibraryHandle(const LibraryHandle&) = delete;
    LibraryHandle& operator=(const LibraryHandle&) = delete;
    LibraryHandle(LibraryHandle&& other) noexcept
        : handle_(other.handle_) {
        other.handle_ = nullptr;
    }
    LibraryHandle& operator=(LibraryHandle&& other) noexcept {
        if (this != &other) {
#if defined(_WIN32)
            if (handle_ != nullptr) {
                FreeLibrary(static_cast<HMODULE>(handle_));
            }
#else
            if (handle_ != nullptr) {
                dlclose(handle_);
            }
#endif
            handle_ = other.handle_;
            other.handle_ = nullptr;
        }
        return *this;
    }

    void* handle() const noexcept {
        return handle_;
    }

private:
    void* handle_ = nullptr;
};

template <typename Function>
Function load_function(void* library, const char* name) {
#if defined(_WIN32)
    return reinterpret_cast<Function>(GetProcAddress(static_cast<HMODULE>(library), name));
#else
    return reinterpret_cast<Function>(dlsym(library, name));
#endif
}

void* load_library() {
#if defined(_WIN32)
    return static_cast<void*>(LoadLibraryA("OpenCL.dll"));
#else
    const char* names[] = {"libOpenCL.so.1", "libOpenCL.so"};
    for (const char* name : names) {
        void* library = dlopen(name, RTLD_NOW | RTLD_LOCAL);
        if (library != nullptr) {
            return library;
        }
    }
    return nullptr;
#endif
}

std::string query_string(FN_clGetPlatformInfo query,
                         cl_platform_id platform, cl_uint name) {
    size_t size = 0;
    if (query(platform, name, 0, nullptr, &size) != CL_SUCCESS_VALUE || size == 0) {
        return "unavailable";
    }
    std::string value(size, '\0');
    if (query(platform, name, size, value.data(), nullptr) != CL_SUCCESS_VALUE) {
        return "unavailable";
    }
    if (!value.empty() && value.back() == '\0') {
        value.pop_back();
    }
    return value;
}

std::string query_device_string(FN_clGetDeviceInfo query,
                         cl_device_id device, cl_uint name) {
    size_t size = 0;
    if (query(device, name, 0, nullptr, &size) != CL_SUCCESS_VALUE || size == 0) {
        return "unavailable";
    }
    std::string value(size, '\0');
    if (query(device, name, size, value.data(), nullptr) != CL_SUCCESS_VALUE) {
        return "unavailable";
    }
    if (!value.empty() && value.back() == '\0') {
        value.pop_back();
    }
    return value;
}

template <typename T>
T query_scalar(FN_clGetDeviceInfo query, cl_device_id device, cl_uint name,
               T fallback = T{}) {
    T value{};
    if (query(device, name, sizeof(T), &value, nullptr) != CL_SUCCESS_VALUE) {
        return fallback;
    }
    return value;
}

struct ContextHandle {
    cl_context handle = nullptr;
    FN_clReleaseContext release = nullptr;
    ~ContextHandle() {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
    }
};

struct QueueHandle {
    cl_command_queue handle = nullptr;
    FN_clReleaseCommandQueue release = nullptr;
    ~QueueHandle() {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
    }
};

struct ProgramHandle {
    cl_program handle = nullptr;
    FN_clReleaseProgram release = nullptr;
    ~ProgramHandle() {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
    }
};

struct KernelHandle {
    cl_kernel handle = nullptr;
    FN_clReleaseKernel release = nullptr;
    ~KernelHandle() {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
    }
};

struct BufferHandle {
    cl_mem handle = nullptr;
    FN_clReleaseMemObject release = nullptr;
    ~BufferHandle() {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
    }
};

struct EventHandle {
    cl_event handle = nullptr;
    FN_clReleaseEvent release = nullptr;
    ~EventHandle() {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
    }
};

struct OwnedObject {
    void* handle = nullptr;
    FN_clReleaseObject release = nullptr;

    OwnedObject() = default;
    OwnedObject(void* object, FN_clReleaseObject release_function)
        : handle(object), release(release_function) {}
    ~OwnedObject() {
        reset();
    }

    OwnedObject(const OwnedObject&) = delete;
    OwnedObject& operator=(const OwnedObject&) = delete;
    OwnedObject(OwnedObject&& other) noexcept
        : handle(other.handle), release(other.release) {
        other.handle = nullptr;
        other.release = nullptr;
    }
    OwnedObject& operator=(OwnedObject&& other) noexcept {
        if (this != &other) {
            reset();
            handle = other.handle;
            release = other.release;
            other.handle = nullptr;
            other.release = nullptr;
        }
        return *this;
    }

    void reset(void* object = nullptr, FN_clReleaseObject release_function = nullptr) {
        if (handle != nullptr && release != nullptr) {
            release(handle);
        }
        handle = object;
        release = release_function;
    }
};

struct TiledKernelBundle {
    OwnedObject program;
    OwnedObject kernel;
    OpenCLKernelLimits limits;
    double build_milliseconds = 0.0;
};

struct OpenCLRuntime {
    LibraryHandle library;
    cl_platform_id platform = nullptr;
    cl_device_id device = nullptr;
    ContextHandle context;
    QueueHandle queue;
    OwnedObject naive_program;
    OwnedObject naive_kernel;
    OwnedObject lhs_buffer;
    OwnedObject rhs_buffer;
    OwnedObject result_buffer;
    size_t lhs_buffer_capacity = 0;
    size_t rhs_buffer_capacity = 0;
    size_t result_buffer_capacity = 0;
    std::map<size_t, TiledKernelBundle> tiled_kernels;
    std::mutex execution_mutex;
    double initialization_ms = 0.0;
    double naive_program_build_ms = 0.0;

    FN_clGetPlatformIDs get_platform_ids = nullptr;
    FN_clGetPlatformInfo get_platform_info = nullptr;
    FN_clGetDeviceIDs get_device_ids = nullptr;
    FN_clGetDeviceInfo get_device_info = nullptr;
    FN_clCreateContext create_context = nullptr;
    FN_clCreateCommandQueue create_command_queue = nullptr;
    FN_clCreateBuffer create_buffer = nullptr;
    FN_clCreateProgramWithSource create_program = nullptr;
    FN_clBuildProgram build_program = nullptr;
    FN_clGetProgramBuildInfo get_program_build_info = nullptr;
    FN_clCreateKernel create_kernel = nullptr;
    FN_clReleaseKernel release_kernel = nullptr;
    FN_clReleaseProgram release_program = nullptr;
    FN_clReleaseMemObject release_mem_object = nullptr;
    FN_clReleaseEvent release_event = nullptr;
    FN_clReleaseCommandQueue release_command_queue = nullptr;
    FN_clReleaseContext release_context = nullptr;
    FN_clSetKernelArg set_kernel_arg = nullptr;
    FN_clEnqueueWriteBuffer enqueue_write = nullptr;
    FN_clEnqueueReadBuffer enqueue_read = nullptr;
    FN_clEnqueueNDRangeKernel enqueue_kernel = nullptr;
    FN_clFinish finish = nullptr;
    FN_clGetEventProfilingInfo get_event_profiling_info = nullptr;
    FN_clGetKernelWorkGroupInfo get_kernel_work_group_info = nullptr;

    bool initialize() {
#if !defined(GPUFORGE_ENABLE_OPENCL) || GPUFORGE_ENABLE_OPENCL == 0
        return false;
#else
        const auto initialization_start = std::chrono::steady_clock::now();
        void* handle = load_library();
        if (handle == nullptr) {
            return false;
        }
        library = LibraryHandle(handle);

        get_platform_ids = reinterpret_cast<FN_clGetPlatformIDs>(
            load_function<FN_clGetPlatformIDs>(library.handle(), "clGetPlatformIDs"));
        get_platform_info = reinterpret_cast<FN_clGetPlatformInfo>(
            load_function<FN_clGetPlatformInfo>(library.handle(), "clGetPlatformInfo"));
        get_device_ids = reinterpret_cast<FN_clGetDeviceIDs>(
            load_function<FN_clGetDeviceIDs>(library.handle(), "clGetDeviceIDs"));
        get_device_info = reinterpret_cast<FN_clGetDeviceInfo>(
            load_function<FN_clGetDeviceInfo>(library.handle(), "clGetDeviceInfo"));
        create_context = reinterpret_cast<FN_clCreateContext>(
            load_function<FN_clCreateContext>(library.handle(), "clCreateContext"));
        create_command_queue = reinterpret_cast<FN_clCreateCommandQueue>(
            load_function<FN_clCreateCommandQueue>(library.handle(), "clCreateCommandQueue"));
        create_buffer = reinterpret_cast<FN_clCreateBuffer>(
            load_function<FN_clCreateBuffer>(library.handle(), "clCreateBuffer"));
        create_program = reinterpret_cast<FN_clCreateProgramWithSource>(
            load_function<FN_clCreateProgramWithSource>(library.handle(), "clCreateProgramWithSource"));
        build_program = reinterpret_cast<FN_clBuildProgram>(
            load_function<FN_clBuildProgram>(library.handle(), "clBuildProgram"));
        get_program_build_info = reinterpret_cast<FN_clGetProgramBuildInfo>(
            load_function<FN_clGetProgramBuildInfo>(library.handle(), "clGetProgramBuildInfo"));
        create_kernel = reinterpret_cast<FN_clCreateKernel>(
            load_function<FN_clCreateKernel>(library.handle(), "clCreateKernel"));
        release_kernel = reinterpret_cast<FN_clReleaseKernel>(
            load_function<FN_clReleaseKernel>(library.handle(), "clReleaseKernel"));
        release_program = reinterpret_cast<FN_clReleaseProgram>(
            load_function<FN_clReleaseProgram>(library.handle(), "clReleaseProgram"));
        release_mem_object = reinterpret_cast<FN_clReleaseMemObject>(
            load_function<FN_clReleaseMemObject>(library.handle(), "clReleaseMemObject"));
        release_event = reinterpret_cast<FN_clReleaseEvent>(
            load_function<FN_clReleaseEvent>(library.handle(), "clReleaseEvent"));
        release_command_queue = reinterpret_cast<FN_clReleaseCommandQueue>(
            load_function<FN_clReleaseCommandQueue>(library.handle(), "clReleaseCommandQueue"));
        release_context = reinterpret_cast<FN_clReleaseContext>(
            load_function<FN_clReleaseContext>(library.handle(), "clReleaseContext"));
        set_kernel_arg = reinterpret_cast<FN_clSetKernelArg>(
            load_function<FN_clSetKernelArg>(library.handle(), "clSetKernelArg"));
        enqueue_write = reinterpret_cast<FN_clEnqueueWriteBuffer>(
            load_function<FN_clEnqueueWriteBuffer>(library.handle(), "clEnqueueWriteBuffer"));
        enqueue_read = reinterpret_cast<FN_clEnqueueReadBuffer>(
            load_function<FN_clEnqueueReadBuffer>(library.handle(), "clEnqueueReadBuffer"));
        enqueue_kernel = reinterpret_cast<FN_clEnqueueNDRangeKernel>(
            load_function<FN_clEnqueueNDRangeKernel>(library.handle(), "clEnqueueNDRangeKernel"));
        finish = reinterpret_cast<FN_clFinish>(load_function<FN_clFinish>(library.handle(), "clFinish"));
        get_event_profiling_info = reinterpret_cast<FN_clGetEventProfilingInfo>(
            load_function<FN_clGetEventProfilingInfo>(library.handle(), "clGetEventProfilingInfo"));
        get_kernel_work_group_info = reinterpret_cast<FN_clGetKernelWorkGroupInfo>(
            load_function<FN_clGetKernelWorkGroupInfo>(library.handle(), "clGetKernelWorkGroupInfo"));

        if (get_platform_ids == nullptr || get_platform_info == nullptr ||
            get_device_ids == nullptr || get_device_info == nullptr ||
            create_context == nullptr || create_command_queue == nullptr ||
            create_buffer == nullptr || create_program == nullptr ||
            build_program == nullptr || get_program_build_info == nullptr ||
            create_kernel == nullptr || set_kernel_arg == nullptr ||
            enqueue_write == nullptr || enqueue_read == nullptr ||
            enqueue_kernel == nullptr || finish == nullptr ||
            get_event_profiling_info == nullptr ||
            get_kernel_work_group_info == nullptr ||
            release_kernel == nullptr || release_program == nullptr ||
            release_mem_object == nullptr || release_event == nullptr ||
            release_command_queue == nullptr || release_context == nullptr) {
            return false;
        }

        cl_uint platform_count = 0;
        if (get_platform_ids(0, nullptr, &platform_count) != CL_SUCCESS_VALUE ||
            platform_count == 0) {
            return false;
        }
        std::vector<cl_platform_id> platforms(platform_count);
        if (get_platform_ids(platform_count, platforms.data(), nullptr) != CL_SUCCESS_VALUE) {
            return false;
        }

        for (cl_platform_id candidate_platform : platforms) {
            cl_uint device_count = 0;
            if (get_device_ids(candidate_platform, CL_DEVICE_TYPE_GPU, 0,
                               nullptr, &device_count) != CL_SUCCESS_VALUE ||
                device_count == 0) {
                continue;
            }
            std::vector<cl_device_id> devices(device_count);
            if (get_device_ids(candidate_platform, CL_DEVICE_TYPE_GPU,
                               device_count, devices.data(), nullptr) != CL_SUCCESS_VALUE) {
                continue;
            }
            platform = candidate_platform;
            device = devices.front();
            break;
        }
        if (platform == nullptr || device == nullptr) {
            return false;
        }

        cl_context_properties properties[] = {
            static_cast<cl_context_properties>(CL_CONTEXT_PLATFORM),
            reinterpret_cast<cl_context_properties>(platform),
            0
        };
        cl_int error = CL_SUCCESS_VALUE;
        context.handle = create_context(properties, 1, &device, nullptr, nullptr, &error);
        if (error != CL_SUCCESS_VALUE || context.handle == nullptr) {
            platform = nullptr;
            device = nullptr;
            return false;
        }
        context.release = release_context;

        queue.handle = create_command_queue(context.handle, device,
                                            CL_QUEUE_PROFILING_ENABLE, &error);
        if (error != CL_SUCCESS_VALUE || queue.handle == nullptr) {
            platform = nullptr;
            device = nullptr;
            return false;
        }
        queue.release = release_command_queue;
        initialization_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - initialization_start).count();
        return true;
#endif
    }

    std::string build_log(cl_program program) const {
        size_t log_size = 0;
        if (get_program_build_info(program, device, CL_PROGRAM_BUILD_LOG,
                                   0, nullptr, &log_size) != CL_SUCCESS_VALUE ||
            log_size == 0) {
            return "OpenCL compiler did not provide a build log";
        }
        std::string log(log_size, '\0');
        if (get_program_build_info(program, device, CL_PROGRAM_BUILD_LOG,
                                   log_size, log.data(), nullptr) != CL_SUCCESS_VALUE) {
            return "Unable to retrieve the OpenCL compiler build log";
        }
        if (!log.empty() && log.back() == '\0') {
            log.pop_back();
        }
        return log;
    }

    double ensure_naive_kernel() {
        if (naive_kernel.handle != nullptr) {
            return naive_program_build_ms;
        }

        static const char naive_source[] =
            "__kernel void matmul_naive(__global const float* lhs,\n"
            "                            __global const float* rhs,\n"
            "                            __global float* result,\n"
            "                            uint rows, uint inner, uint cols) {\n"
            "    uint row = get_global_id(1);\n"
            "    uint col = get_global_id(0);\n"
            "    if (row >= rows || col >= cols) return;\n"
            "    float sum = 0.0f;\n"
            "    for (uint k = 0; k < inner; ++k) {\n"
            "        sum += lhs[row * inner + k] * rhs[k * cols + col];\n"
            "    }\n"
            "    result[row * cols + col] = sum;\n"
            "}\n";
        const char* source = naive_source;
        const size_t source_size = sizeof(naive_source) - 1;
        const auto build_start = std::chrono::steady_clock::now();
        cl_int error = CL_SUCCESS_VALUE;
        cl_program program = create_program(
            context.handle, 1, &source, &source_size, &error);
        if (error != CL_SUCCESS_VALUE || program == nullptr) {
            throw std::runtime_error("Unable to create OpenCL naive matrix program");
        }
        naive_program.reset(program, release_program);
        error = build_program(program, 1, &device, nullptr, nullptr, nullptr);
        if (error != CL_SUCCESS_VALUE) {
            throw std::runtime_error(
                "OpenCL naive matrix program build failed:\n" + build_log(program));
        }
        cl_kernel kernel = create_kernel(program, "matmul_naive", &error);
        if (error != CL_SUCCESS_VALUE || kernel == nullptr) {
            throw std::runtime_error("Unable to create OpenCL naive matrix kernel");
        }
        naive_kernel.reset(kernel, release_kernel);
        naive_program_build_ms = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - build_start).count();
        return naive_program_build_ms;
    }

    TiledKernelBundle& tiled_kernel(size_t tile_size) {
        if (tile_size == 0) {
            throw std::invalid_argument("OpenCL tile size must be greater than zero");
        }
        const auto existing = tiled_kernels.find(tile_size);
        if (existing != tiled_kernels.end()) {
            return existing->second;
        }

        static const char tiled_source[] =
            "#ifndef TILE_SIZE\n"
            "#define TILE_SIZE 16\n"
            "#endif\n"
            "__kernel void matmul_tiled(__global const float* lhs,\n"
            "                           __global const float* rhs,\n"
            "                           __global float* result,\n"
            "                           uint rows, uint inner, uint cols,\n"
            "                           __local float* lhs_tile,\n"
            "                           __local float* rhs_tile) {\n"
            "    uint lx = get_local_id(0), ly = get_local_id(1);\n"
            "    uint col = get_global_id(0), row = get_global_id(1);\n"
            "    uint tile_count = inner / TILE_SIZE + (inner % TILE_SIZE != 0);\n"
            "    float sum = 0.0f;\n"
            "    for (uint tile = 0; tile < tile_count; ++tile) {\n"
            "        uint lk = tile * TILE_SIZE + lx;\n"
            "        uint rk = tile * TILE_SIZE + ly;\n"
            "        lhs_tile[ly * TILE_SIZE + lx] =\n"
            "            row < rows && lk < inner ? lhs[row * inner + lk] : 0.0f;\n"
            "        rhs_tile[ly * TILE_SIZE + lx] =\n"
            "            rk < inner && col < cols ? rhs[rk * cols + col] : 0.0f;\n"
            "        barrier(CLK_LOCAL_MEM_FENCE);\n"
            "        for (uint k = 0; k < TILE_SIZE; ++k)\n"
            "            sum += lhs_tile[ly * TILE_SIZE + k] *\n"
            "                   rhs_tile[k * TILE_SIZE + lx];\n"
            "        barrier(CLK_LOCAL_MEM_FENCE);\n"
            "    }\n"
            "    if (row < rows && col < cols)\n"
            "        result[row * cols + col] = sum;\n"
            "}\n";
        const std::string build_options = "-DTILE_SIZE=" + std::to_string(tile_size);
        const char* source = tiled_source;
        const size_t source_size = sizeof(tiled_source) - 1;
        const auto build_start = std::chrono::steady_clock::now();
        cl_int error = CL_SUCCESS_VALUE;
        cl_program program = create_program(
            context.handle, 1, &source, &source_size, &error);
        if (error != CL_SUCCESS_VALUE || program == nullptr) {
            throw std::runtime_error("Unable to create OpenCL tiled matrix program");
        }

        TiledKernelBundle bundle;
        bundle.program.reset(program, release_program);
        error = build_program(program, 1, &device, build_options.c_str(), nullptr, nullptr);
        if (error != CL_SUCCESS_VALUE) {
            throw std::runtime_error(
                "OpenCL tiled matrix program build failed:\n" + build_log(program));
        }
        cl_kernel kernel = create_kernel(program, "matmul_tiled", &error);
        if (error != CL_SUCCESS_VALUE || kernel == nullptr) {
            throw std::runtime_error("Unable to create OpenCL tiled matrix kernel");
        }
        bundle.kernel.reset(kernel, release_kernel);
        bundle.limits = kernel_limits(kernel);
        bundle.build_milliseconds = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - build_start).count();
        const auto inserted = tiled_kernels.emplace(tile_size, std::move(bundle));
        return inserted.first->second;
    }

    OpenCLKernelLimits kernel_limits(cl_kernel kernel) const {
        OpenCLKernelLimits limits;
        if (get_kernel_work_group_info(
                kernel, device, CL_KERNEL_WORK_GROUP_SIZE,
                sizeof(limits.max_work_group_size),
                &limits.max_work_group_size, nullptr) != CL_SUCCESS_VALUE ||
            get_kernel_work_group_info(
                kernel, device, CL_KERNEL_PREFERRED_WORK_GROUP_SIZE_MULTIPLE,
                sizeof(limits.preferred_work_group_size_multiple),
                &limits.preferred_work_group_size_multiple, nullptr) != CL_SUCCESS_VALUE ||
            get_kernel_work_group_info(
                kernel, device, CL_KERNEL_LOCAL_MEM_SIZE,
                sizeof(limits.local_memory_bytes),
                &limits.local_memory_bytes, nullptr) != CL_SUCCESS_VALUE) {
            throw std::runtime_error("Unable to query OpenCL kernel workgroup limits");
        }
        return limits;
    }

    cl_mem ensure_buffer(OwnedObject& buffer, size_t& capacity,
                         cl_ulong flags, size_t size_bytes) {
        if (buffer.handle != nullptr && capacity >= size_bytes) {
            return buffer.handle;
        }
        cl_int error = CL_SUCCESS_VALUE;
        cl_mem created = create_buffer(context.handle, flags, size_bytes, nullptr, &error);
        if (error != CL_SUCCESS_VALUE || created == nullptr) {
            throw std::runtime_error(
                "Unable to allocate OpenCL matrix buffer (error " +
                std::to_string(error) + ")");
        }
        buffer.reset(created, release_mem_object);
        capacity = size_bytes;
        return created;
    }

    OpenCLDeviceInfo info() const {
        OpenCLDeviceInfo value;
        if (platform == nullptr || device == nullptr) {
            return value;
        }
        value.platform_name = query_string(get_platform_info, platform, CL_PLATFORM_NAME);
        value.platform_vendor = query_string(get_platform_info, platform, CL_PLATFORM_VENDOR);
        value.platform_version = query_string(get_platform_info, platform, CL_PLATFORM_VERSION);
        value.device_name = query_device_string(get_device_info, device, CL_DEVICE_NAME);
        value.device_vendor = query_device_string(get_device_info, device, CL_DEVICE_VENDOR);
        value.device_version = query_device_string(get_device_info, device, CL_DEVICE_VERSION);
        value.driver_version = query_device_string(get_device_info, device, CL_DRIVER_VERSION);
        value.compute_units = query_scalar(get_device_info, device,
                                           CL_DEVICE_MAX_COMPUTE_UNITS, cl_uint{0});
        value.global_memory_bytes = query_scalar(get_device_info, device,
                                                 CL_DEVICE_GLOBAL_MEM_SIZE, cl_ulong{0});
        value.max_alloc_bytes = query_scalar(get_device_info, device,
                                             CL_DEVICE_MAX_MEM_ALLOC_SIZE, cl_ulong{0});
        value.local_memory_bytes = query_scalar(get_device_info, device,
                                                CL_DEVICE_LOCAL_MEM_SIZE, cl_ulong{0});
        value.max_work_group_size = query_scalar(get_device_info, device,
                                                 CL_DEVICE_MAX_WORK_GROUP_SIZE, size_t{0});
        const cl_uint dimensions = query_scalar(
            get_device_info, device, CL_DEVICE_MAX_WORK_ITEM_DIMENSIONS, cl_uint{0});
        value.max_work_item_sizes.resize(dimensions);
        if (dimensions != 0 &&
            get_device_info(device, CL_DEVICE_MAX_WORK_ITEM_SIZES,
                            dimensions * sizeof(size_t),
                            value.max_work_item_sizes.data(), nullptr) != CL_SUCCESS_VALUE) {
            value.max_work_item_sizes.clear();
        }
        return value;
    }

    double event_ms(cl_event event) const {
        cl_ulong start = 0;
        cl_ulong finish_ns = 0;
        if (get_event_profiling_info(event, CL_PROFILING_COMMAND_START,
                                     sizeof(start), &start, nullptr) != CL_SUCCESS_VALUE ||
            get_event_profiling_info(event, CL_PROFILING_COMMAND_END,
                                     sizeof(finish_ns), &finish_ns, nullptr) != CL_SUCCESS_VALUE) {
            throw std::runtime_error("Unable to query OpenCL event profiling timestamps");
        }
        if (finish_ns < start) {
            throw std::runtime_error("OpenCL event profiling timestamps are inconsistent");
        }
        return static_cast<double>(finish_ns - start) / 1000000.0;
    }
};

OpenCLRuntime& runtime() {
    static OpenCLRuntime value;
    static const bool initialized = value.initialize();
    (void)initialized;
    return value;
}

OpenCLKernelLimits query_tiled_limits(OpenCLRuntime& backend, size_t tile_size) {
    if (tile_size == 0) {
        throw std::invalid_argument("OpenCL tile size must be greater than zero");
    }
    if (tile_size > std::numeric_limits<size_t>::max() / tile_size) {
        throw std::invalid_argument("OpenCL tile size overflows workgroup dimensions");
    }

    const OpenCLDeviceInfo device = backend.info();
    const size_t work_items = tile_size * tile_size;
    if (device.max_work_item_sizes.size() < 2 ||
        tile_size > device.max_work_item_sizes[0] ||
        tile_size > device.max_work_item_sizes[1]) {
        throw std::invalid_argument(
            "OpenCL tile size exceeds a per-dimension device work-item limit");
    }
    if (work_items > device.max_work_group_size) {
        throw std::invalid_argument(
            "OpenCL tile size exceeds the device workgroup limit");
    }
    const std::uint64_t required_local_bytes =
        static_cast<std::uint64_t>(work_items) * 2U * sizeof(float);
    if (required_local_bytes > device.local_memory_bytes) {
        throw std::invalid_argument(
            "OpenCL tile size exceeds available device local memory");
    }

    TiledKernelBundle& kernel = backend.tiled_kernel(tile_size);
    if (work_items > kernel.limits.max_work_group_size) {
        throw std::invalid_argument(
            "OpenCL tile size exceeds the compiled kernel workgroup limit");
    }
    kernel.limits.required_local_memory_bytes = required_local_bytes;
    kernel.limits.program_build_milliseconds = kernel.build_milliseconds;
    return kernel.limits;
}

} // namespace

struct OpenCLBackend::Implementation {
    bool initialized = false;

    Implementation() {
#if defined(GPUFORGE_ENABLE_OPENCL) && GPUFORGE_ENABLE_OPENCL == 1
        initialized = runtime().queue.handle != nullptr;
#else
        initialized = false;
#endif
    }
};

bool opencl_available() noexcept {
#if defined(GPUFORGE_ENABLE_OPENCL) && GPUFORGE_ENABLE_OPENCL == 1
    return runtime().queue.handle != nullptr;
#else
    return false;
#endif
}

std::vector<OpenCLDeviceInfo> enumerate_opencl_devices() {
    if (!opencl_available()) {
        return {};
    }
    return {runtime().info()};
}

OpenCLBackend::OpenCLBackend()
    : implementation_(new Implementation()) {}

OpenCLBackend::~OpenCLBackend() {
    delete implementation_;
}

OpenCLBackend::OpenCLBackend(OpenCLBackend&& other) noexcept
    : implementation_(other.implementation_) {
    other.implementation_ = nullptr;
}

OpenCLBackend& OpenCLBackend::operator=(OpenCLBackend&& other) noexcept {
    if (this != &other) {
        delete implementation_;
        implementation_ = other.implementation_;
        other.implementation_ = nullptr;
    }
    return *this;
}

bool OpenCLBackend::available() const noexcept {
    return implementation_ != nullptr && opencl_available();
}

OpenCLDeviceInfo OpenCLBackend::device_info() const {
    if (!available()) {
        throw std::runtime_error("OpenCL GPU backend is unavailable");
    }
    return runtime().info();
}

double OpenCLBackend::initialization_milliseconds() const noexcept {
    if (!available()) {
        return 0.0;
    }
    return runtime().initialization_ms;
}

OpenCLKernelLimits OpenCLBackend::tiled_kernel_limits(std::size_t tile_size) {
    if (!available()) {
        throw std::runtime_error("OpenCL GPU backend is unavailable");
    }
    if (tile_size == 0) {
        throw std::invalid_argument("OpenCL tile size must be greater than zero");
    }
    if (tile_size > std::numeric_limits<std::size_t>::max() / tile_size) {
        throw std::invalid_argument("OpenCL tile size overflows workgroup dimensions");
    }

    OpenCLRuntime& backend = runtime();
    std::lock_guard<std::mutex> lock(backend.execution_mutex);
    return query_tiled_limits(backend, tile_size);
}

OpenCLVectorAddResult OpenCLBackend::vector_add(
    const std::vector<float>& lhs, const std::vector<float>& rhs) {
    if (!available()) {
        throw std::runtime_error("OpenCL GPU backend is unavailable");
    }
    if (lhs.size() != rhs.size()) {
        throw std::invalid_argument("OpenCL vector addition requires equal dimensions");
    }
    if (lhs.empty()) {
        return {std::vector<float>{}, OpenCLTiming{}};
    }

    OpenCLRuntime& backend = runtime();
    const size_t size_bytes = lhs.size() * sizeof(float);
    const auto clock_start = std::chrono::steady_clock::now();
    cl_int error = CL_SUCCESS_VALUE;

    cl_mem lhs_buffer = backend.create_buffer(
        backend.context.handle,
        CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        size_bytes, lhs.empty() ? nullptr : const_cast<float*>(lhs.data()), &error);
    if (error != CL_SUCCESS_VALUE || lhs_buffer == nullptr) {
        throw std::runtime_error("Unable to create OpenCL vector-add left buffer");
    }
    BufferHandle lhs_handle{lhs_buffer, backend.release_mem_object};

    cl_mem rhs_buffer = backend.create_buffer(
        backend.context.handle,
        CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        size_bytes, rhs.empty() ? nullptr : const_cast<float*>(rhs.data()), &error);
    if (error != CL_SUCCESS_VALUE || rhs_buffer == nullptr) {
        throw std::runtime_error("Unable to create OpenCL vector-add right buffer");
    }
    BufferHandle rhs_handle{rhs_buffer, backend.release_mem_object};

    cl_mem result_buffer = backend.create_buffer(
        backend.context.handle, CL_MEM_WRITE_ONLY,
        size_bytes, nullptr, &error);
    if (error != CL_SUCCESS_VALUE || result_buffer == nullptr) {
        throw std::runtime_error("Unable to create OpenCL vector-add result buffer");
    }
    BufferHandle result_handle{result_buffer, backend.release_mem_object};

    static const char source[] =
        "__kernel void vector_add(__global const float* lhs,\n"
        "                         __global const float* rhs,\n"
        "                         __global float* result) {\n"
        "    size_t index = get_global_id(0);\n"
        "    if (index >= get_global_size(0)) return;\n"
        "    result[index] = lhs[index] + rhs[index];\n"
        "}\n";
    const char* source_ptr = source;
    size_t source_size = sizeof(source) - 1;
    cl_program program_handle = backend.create_program(
        backend.context.handle, 1, &source_ptr, &source_size, &error);
    if (error != CL_SUCCESS_VALUE || program_handle == nullptr) {
        throw std::runtime_error("Unable to create OpenCL vector-add program");
    }
    ProgramHandle program{program_handle, backend.release_program};

    error = backend.build_program(program.handle, 1, &backend.device, nullptr, nullptr, nullptr);
    if (error != CL_SUCCESS_VALUE) {
        size_t log_size = 0;
        backend.get_program_build_info(program.handle, backend.device,
                                       CL_PROGRAM_BUILD_LOG, 0, nullptr, &log_size);
        std::string log(log_size, '\0');
        backend.get_program_build_info(program.handle, backend.device,
                                       CL_PROGRAM_BUILD_LOG, log_size,
                                       log.data(), nullptr);
        throw std::runtime_error("OpenCL vector-add build failed:\n" + log);
    }

    cl_kernel kernel_handle = backend.create_kernel(program.handle, "vector_add", &error);
    if (error != CL_SUCCESS_VALUE || kernel_handle == nullptr) {
        throw std::runtime_error("Unable to create OpenCL vector-add kernel");
    }
    KernelHandle kernel{kernel_handle, backend.release_kernel};

    if (backend.set_kernel_arg(kernel.handle, 0, sizeof(cl_mem), &lhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(kernel.handle, 1, sizeof(cl_mem), &rhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(kernel.handle, 2, sizeof(cl_mem), &result_buffer) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to configure OpenCL vector-add kernel arguments");
    }

    size_t global_size = lhs.size();
    EventHandle write_lhs;
    if (backend.enqueue_write(backend.queue.handle, lhs_handle.handle, CL_TRUE,
                              0, size_bytes, lhs.data(), 0, nullptr,
                              &write_lhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL vector-add host-to-device transfer");
    }
    write_lhs.release = backend.release_event;

    EventHandle write_rhs;
    if (backend.enqueue_write(backend.queue.handle, rhs_handle.handle, CL_TRUE,
                              0, size_bytes, rhs.data(), 0, nullptr,
                              &write_rhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL vector-add host-to-device transfer");
    }
    write_rhs.release = backend.release_event;

    EventHandle kernel_event;
    if (backend.enqueue_kernel(backend.queue.handle, kernel.handle, 1, nullptr,
                               &global_size, nullptr, 0, nullptr,
                               &kernel_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL vector-add kernel");
    }
    kernel_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL vector-add kernel");
    }

    std::vector<float> output(lhs.size(), 0.0F);
    EventHandle read_event;
    if (backend.enqueue_read(backend.queue.handle, result_handle.handle, CL_TRUE,
                             0, size_bytes, output.data(), 0, nullptr,
                             &read_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL vector-add device-to-host transfer");
    }
    read_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL vector-add result transfer");
    }

    const double h2d = backend.event_ms(write_lhs.handle) +
                       backend.event_ms(write_rhs.handle);
    OpenCLTiming timing;
    timing.host_to_device_ms = h2d;
    timing.kernel_ms = backend.event_ms(kernel_event.handle);
    timing.device_to_host_ms = backend.event_ms(read_event.handle);
    const auto clock_finish = std::chrono::steady_clock::now();
    timing.end_to_end_ms =
        std::chrono::duration<double, std::milli>(clock_finish - clock_start).count();
    return {std::move(output), timing};
}

std::pair<cpu::Matrix, OpenCLTiming> OpenCLBackend::multiply_naive(
    const cpu::Matrix& lhs, const cpu::Matrix& rhs, bool reuse_buffers) {
    if (!available()) {
        throw std::runtime_error("OpenCL GPU backend is unavailable");
    }
    if (lhs.cols() != rhs.rows()) {
        throw std::invalid_argument("OpenCL matrix multiplication requires lhs.cols == rhs.rows");
    }
    if (lhs.rows() == 0) {
        return {cpu::Matrix(0, rhs.cols()), OpenCLTiming{}};
    }
    if (rhs.cols() == 0) {
        return {cpu::Matrix(lhs.rows(), 0), OpenCLTiming{}};
    }
    if (lhs.cols() == 0) {
        return {cpu::Matrix(lhs.rows(), rhs.cols(), 0.0F), OpenCLTiming{}};
    }
    if (lhs.rows() > std::numeric_limits<cl_uint>::max() ||
        lhs.cols() > std::numeric_limits<cl_uint>::max() ||
        rhs.cols() > std::numeric_limits<cl_uint>::max()) {
        throw std::length_error("OpenCL matrix dimensions exceed the kernel uint range");
    }

    OpenCLRuntime& backend = runtime();
    std::lock_guard<std::mutex> lock(backend.execution_mutex);
    const double program_build_ms = backend.ensure_naive_kernel();
    const auto clock_start = std::chrono::steady_clock::now();
    const size_t lhs_bytes = lhs.size() * sizeof(float);
    const size_t rhs_bytes = rhs.size() * sizeof(float);
    cpu::Matrix output(lhs.rows(), rhs.cols());
    const size_t result_bytes = output.size() * sizeof(float);
    if (lhs_bytes == 0 || rhs_bytes == 0 || result_bytes == 0) {
        throw std::invalid_argument("OpenCL matrix multiplication dimensions must be positive");
    }
    const OpenCLDeviceInfo device = backend.info();
    if (lhs_bytes > device.max_alloc_bytes || rhs_bytes > device.max_alloc_bytes ||
        result_bytes > device.max_alloc_bytes) {
        throw std::length_error("OpenCL matrix buffer exceeds the device maximum allocation");
    }

    OwnedObject lhs_temporary;
    OwnedObject rhs_temporary;
    OwnedObject result_temporary;
    size_t lhs_temporary_capacity = 0;
    size_t rhs_temporary_capacity = 0;
    size_t result_temporary_capacity = 0;
    OwnedObject& lhs_storage = reuse_buffers ? backend.lhs_buffer : lhs_temporary;
    OwnedObject& rhs_storage = reuse_buffers ? backend.rhs_buffer : rhs_temporary;
    OwnedObject& result_storage = reuse_buffers ? backend.result_buffer : result_temporary;
    size_t& lhs_capacity = reuse_buffers ? backend.lhs_buffer_capacity : lhs_temporary_capacity;
    size_t& rhs_capacity = reuse_buffers ? backend.rhs_buffer_capacity : rhs_temporary_capacity;
    size_t& result_capacity =
        reuse_buffers ? backend.result_buffer_capacity : result_temporary_capacity;
    const bool buffers_were_reused =
        reuse_buffers && lhs_capacity >= lhs_bytes && rhs_capacity >= rhs_bytes &&
        result_capacity >= result_bytes;
    const cl_mem lhs_buffer =
        backend.ensure_buffer(lhs_storage, lhs_capacity, CL_MEM_READ_ONLY, lhs_bytes);
    const cl_mem rhs_buffer =
        backend.ensure_buffer(rhs_storage, rhs_capacity, CL_MEM_READ_ONLY, rhs_bytes);
    const cl_mem result_buffer =
        backend.ensure_buffer(result_storage, result_capacity, CL_MEM_WRITE_ONLY, result_bytes);

    const cl_uint rows = static_cast<cl_uint>(lhs.rows());
    const cl_uint inner = static_cast<cl_uint>(lhs.cols());
    const cl_uint cols = static_cast<cl_uint>(rhs.cols());
    if (backend.set_kernel_arg(static_cast<cl_kernel>(backend.naive_kernel.handle),
                               0, sizeof(cl_mem), &lhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(backend.naive_kernel.handle),
                               1, sizeof(cl_mem), &rhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(backend.naive_kernel.handle),
                               2, sizeof(cl_mem), &result_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(backend.naive_kernel.handle),
                               3, sizeof(cl_uint), &rows) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(backend.naive_kernel.handle),
                               4, sizeof(cl_uint), &inner) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(backend.naive_kernel.handle),
                               5, sizeof(cl_uint), &cols) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to configure OpenCL matrix kernel arguments");
    }

    EventHandle write_lhs;
    if (backend.enqueue_write(backend.queue.handle, lhs_buffer, CL_TRUE,
                              0, lhs_bytes, lhs.data(), 0, nullptr,
                              &write_lhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix left transfer");
    }
    write_lhs.release = backend.release_event;

    EventHandle write_rhs;
    if (backend.enqueue_write(backend.queue.handle, rhs_buffer, CL_TRUE,
                              0, rhs_bytes, rhs.data(), 0, nullptr,
                              &write_rhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix right transfer");
    }
    write_rhs.release = backend.release_event;

    size_t global_size[2] = {rhs.cols(), lhs.rows()};
    EventHandle kernel_event;
    if (backend.enqueue_kernel(backend.queue.handle,
                               static_cast<cl_kernel>(backend.naive_kernel.handle), 2, nullptr,
                               global_size, nullptr, 0, nullptr,
                               &kernel_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix kernel");
    }
    kernel_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL matrix kernel");
    }

    EventHandle read_event;
    if (backend.enqueue_read(backend.queue.handle, result_buffer, CL_TRUE,
                             0, result_bytes, output.data(), 0, nullptr,
                             &read_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix result transfer");
    }
    read_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL matrix result transfer");
    }

    OpenCLTiming timing;
    timing.host_to_device_ms =
        backend.event_ms(write_lhs.handle) + backend.event_ms(write_rhs.handle);
    timing.kernel_ms = backend.event_ms(kernel_event.handle);
    timing.device_to_host_ms = backend.event_ms(read_event.handle);
    timing.program_build_ms = program_build_ms;
    timing.global_work_rows = global_size[1];
    timing.global_work_cols = global_size[0];
    timing.buffers_reused = buffers_were_reused;
    const auto clock_finish = std::chrono::steady_clock::now();
    timing.end_to_end_ms =
        std::chrono::duration<double, std::milli>(clock_finish - clock_start).count();
    return {std::move(output), timing};
}

std::pair<cpu::Matrix, OpenCLTiming> OpenCLBackend::multiply_tiled(
    const cpu::Matrix& lhs, const cpu::Matrix& rhs,
    std::size_t tile_size, bool reuse_buffers) {
    if (!available()) {
        throw std::runtime_error("OpenCL GPU backend is unavailable");
    }
    if (lhs.cols() != rhs.rows()) {
        throw std::invalid_argument(
            "OpenCL matrix multiplication requires lhs.cols == rhs.rows");
    }
    if (lhs.rows() == 0 || rhs.cols() == 0) {
        return {cpu::Matrix(lhs.rows(), rhs.cols()), OpenCLTiming{}};
    }
    if (lhs.cols() == 0) {
        return {cpu::Matrix(lhs.rows(), rhs.cols(), 0.0F), OpenCLTiming{}};
    }
    if (lhs.rows() > std::numeric_limits<cl_uint>::max() ||
        lhs.cols() > std::numeric_limits<cl_uint>::max() ||
        rhs.cols() > std::numeric_limits<cl_uint>::max()) {
        throw std::length_error("OpenCL matrix dimensions exceed the kernel uint range");
    }
    if (tile_size == 0 ||
        tile_size > std::numeric_limits<size_t>::max() / tile_size) {
        throw std::invalid_argument("OpenCL tile size must be a positive supported value");
    }

    OpenCLRuntime& backend = runtime();
    std::lock_guard<std::mutex> lock(backend.execution_mutex);
    const OpenCLKernelLimits limits = query_tiled_limits(backend, tile_size);
    TiledKernelBundle& tiled = backend.tiled_kernels.at(tile_size);
    const auto clock_start = std::chrono::steady_clock::now();
    const size_t lhs_bytes = lhs.size() * sizeof(float);
    const size_t rhs_bytes = rhs.size() * sizeof(float);
    cpu::Matrix output(lhs.rows(), rhs.cols());
    const size_t result_bytes = output.size() * sizeof(float);
    const OpenCLDeviceInfo device = backend.info();
    if (lhs_bytes > device.max_alloc_bytes || rhs_bytes > device.max_alloc_bytes ||
        result_bytes > device.max_alloc_bytes) {
        throw std::length_error("OpenCL matrix buffer exceeds the device maximum allocation");
    }

    OwnedObject lhs_temporary;
    OwnedObject rhs_temporary;
    OwnedObject result_temporary;
    size_t lhs_temporary_capacity = 0;
    size_t rhs_temporary_capacity = 0;
    size_t result_temporary_capacity = 0;
    OwnedObject& lhs_storage = reuse_buffers ? backend.lhs_buffer : lhs_temporary;
    OwnedObject& rhs_storage = reuse_buffers ? backend.rhs_buffer : rhs_temporary;
    OwnedObject& result_storage = reuse_buffers ? backend.result_buffer : result_temporary;
    size_t& lhs_capacity = reuse_buffers ? backend.lhs_buffer_capacity : lhs_temporary_capacity;
    size_t& rhs_capacity = reuse_buffers ? backend.rhs_buffer_capacity : rhs_temporary_capacity;
    size_t& result_capacity =
        reuse_buffers ? backend.result_buffer_capacity : result_temporary_capacity;
    const bool buffers_were_reused =
        reuse_buffers && lhs_capacity >= lhs_bytes && rhs_capacity >= rhs_bytes &&
        result_capacity >= result_bytes;
    const cl_mem lhs_buffer =
        backend.ensure_buffer(lhs_storage, lhs_capacity, CL_MEM_READ_ONLY, lhs_bytes);
    const cl_mem rhs_buffer =
        backend.ensure_buffer(rhs_storage, rhs_capacity, CL_MEM_READ_ONLY, rhs_bytes);
    const cl_mem result_buffer =
        backend.ensure_buffer(result_storage, result_capacity, CL_MEM_WRITE_ONLY, result_bytes);

    const cl_uint rows = static_cast<cl_uint>(lhs.rows());
    const cl_uint inner = static_cast<cl_uint>(lhs.cols());
    const cl_uint cols = static_cast<cl_uint>(rhs.cols());
    const size_t tile_elements = tile_size * tile_size;
    if (backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               0, sizeof(cl_mem), &lhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               1, sizeof(cl_mem), &rhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               2, sizeof(cl_mem), &result_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               3, sizeof(cl_uint), &rows) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               4, sizeof(cl_uint), &inner) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               5, sizeof(cl_uint), &cols) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               6, tile_elements * sizeof(float), nullptr) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(static_cast<cl_kernel>(tiled.kernel.handle),
                               7, tile_elements * sizeof(float), nullptr) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to configure OpenCL tiled matrix kernel arguments");
    }
    tiled.limits = backend.kernel_limits(static_cast<cl_kernel>(tiled.kernel.handle));
    tiled.limits.required_local_memory_bytes =
        static_cast<std::uint64_t>(tile_elements) * 2U * sizeof(float);
    tiled.limits.program_build_milliseconds = tiled.build_milliseconds;

    EventHandle write_lhs;
    if (backend.enqueue_write(backend.queue.handle, lhs_buffer, CL_TRUE,
                              0, lhs_bytes, lhs.data(), 0, nullptr,
                              &write_lhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL tiled matrix left transfer");
    }
    write_lhs.release = backend.release_event;

    EventHandle write_rhs;
    if (backend.enqueue_write(backend.queue.handle, rhs_buffer, CL_TRUE,
                              0, rhs_bytes, rhs.data(), 0, nullptr,
                              &write_rhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL tiled matrix right transfer");
    }
    write_rhs.release = backend.release_event;

    const size_t global_size[2] = {
        ((rhs.cols() + tile_size - 1) / tile_size) * tile_size,
        ((lhs.rows() + tile_size - 1) / tile_size) * tile_size};
    const size_t local_size[2] = {tile_size, tile_size};
    EventHandle kernel_event;
    if (backend.enqueue_kernel(backend.queue.handle,
                               static_cast<cl_kernel>(tiled.kernel.handle), 2, nullptr,
                               global_size, local_size, 0, nullptr,
                               &kernel_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL tiled matrix kernel");
    }
    kernel_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL tiled matrix kernel");
    }

    EventHandle read_event;
    if (backend.enqueue_read(backend.queue.handle, result_buffer, CL_TRUE,
                             0, result_bytes, output.data(), 0, nullptr,
                             &read_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL tiled matrix result transfer");
    }
    read_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL tiled matrix result transfer");
    }

    OpenCLTiming timing;
    timing.host_to_device_ms =
        backend.event_ms(write_lhs.handle) + backend.event_ms(write_rhs.handle);
    timing.kernel_ms = backend.event_ms(kernel_event.handle);
    timing.device_to_host_ms = backend.event_ms(read_event.handle);
    timing.program_build_ms = tiled.build_milliseconds;
    timing.tile_size = tile_size;
    timing.global_work_rows = global_size[1];
    timing.global_work_cols = global_size[0];
    timing.local_work_rows = local_size[1];
    timing.local_work_cols = local_size[0];
    timing.kernel_limits = limits;
    timing.kernel_limits.local_memory_bytes = tiled.limits.local_memory_bytes;
    timing.buffers_reused = buffers_were_reused;
    const auto clock_finish = std::chrono::steady_clock::now();
    timing.end_to_end_ms =
        std::chrono::duration<double, std::milli>(clock_finish - clock_start).count();
    return {std::move(output), timing};
}

} // namespace gpuforge::gpu
