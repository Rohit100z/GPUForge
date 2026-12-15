#include "gpuforge/gpu/opencl_backend.hpp"

#include <chrono>
#include <cstring>
#include <limits>
#include <stdexcept>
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
constexpr cl_uint CL_PROFILING_COMMAND_START = 0x1280U;
constexpr cl_uint CL_PROFILING_COMMAND_END = 0x1282U;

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
constexpr cl_uint CL_DEVICE_VENDOR = 0x1029U;
constexpr cl_uint CL_DEVICE_VERSION = 0x102CU;
constexpr cl_uint CL_DRIVER_VERSION = 0x102DU;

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

struct OpenCLRuntime {
    LibraryHandle library;
    cl_platform_id platform = nullptr;
    cl_device_id device = nullptr;
    ContextHandle context;
    QueueHandle queue;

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

    bool initialize() {
#if !defined(GPUFORGE_ENABLE_OPENCL) || GPUFORGE_ENABLE_OPENCL == 0
        return false;
#else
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

        if (get_platform_ids == nullptr || get_platform_info == nullptr ||
            get_device_ids == nullptr || get_device_info == nullptr ||
            create_context == nullptr || create_command_queue == nullptr ||
            create_buffer == nullptr || create_program == nullptr ||
            build_program == nullptr || get_program_build_info == nullptr ||
            create_kernel == nullptr || set_kernel_arg == nullptr ||
            enqueue_write == nullptr || enqueue_read == nullptr ||
            enqueue_kernel == nullptr || finish == nullptr ||
            get_event_profiling_info == nullptr) {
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
            context.handle = nullptr;
            platform = nullptr;
            device = nullptr;
            return false;
        }
        queue.release = release_command_queue;
        return true;
#endif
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
        return value;
    }

    double event_ms(cl_event event) const {
        cl_ulong start = 0;
        cl_ulong finish_ns = 0;
        if (get_event_profiling_info(event, CL_PROFILING_COMMAND_START,
                                     sizeof(start), &start, nullptr) != CL_SUCCESS_VALUE ||
            get_event_profiling_info(event, CL_PROFILING_COMMAND_END,
                                     sizeof(finish_ns), &finish_ns, nullptr) != CL_SUCCESS_VALUE ||
            finish_ns < start) {
            return 0.0;
        }
        return static_cast<double>(finish_ns - start) / 1000000.0;
    }
};

OpenCLRuntime& runtime() {
    static OpenCLRuntime value;
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        value.initialize();
    }
    return value;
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
    const auto kernel_clock_start = std::chrono::steady_clock::now();
    if (backend.enqueue_kernel(backend.queue.handle, kernel.handle, 1, nullptr,
                               &global_size, nullptr, 0, nullptr,
                               &kernel_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL vector-add kernel");
    }
    kernel_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL vector-add kernel");
    }
    const auto kernel_clock_finish = std::chrono::steady_clock::now();
    const double kernel_clock_ms =
        std::chrono::duration<double, std::milli>(
            kernel_clock_finish - kernel_clock_start).count();

    std::vector<float> output(lhs.size(), 0.0F);
    EventHandle read_event;
    if (backend.enqueue_read(backend.queue.handle, result_handle.handle, CL_TRUE,
                             0, size_bytes, output.data(), 0, nullptr,
                             &read_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL vector-add device-to-host transfer");
    }
    read_event.release = backend.release_event;
    backend.finish(backend.queue.handle);

    const double h2d = backend.event_ms(write_lhs.handle) +
                       backend.event_ms(write_rhs.handle);
    OpenCLTiming timing;
    timing.host_to_device_ms = h2d;
    timing.kernel_ms = kernel_clock_ms;
    timing.device_to_host_ms = backend.event_ms(read_event.handle);
    const auto clock_finish = std::chrono::steady_clock::now();
    timing.end_to_end_ms =
        std::chrono::duration<double, std::milli>(clock_finish - clock_start).count();
    return {std::move(output), timing};
}

std::pair<cpu::Matrix, OpenCLTiming> OpenCLBackend::multiply_naive(
    const cpu::Matrix& lhs, const cpu::Matrix& rhs) {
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

    OpenCLRuntime& backend = runtime();
    const size_t lhs_bytes = lhs.size() * sizeof(float);
    const size_t rhs_bytes = rhs.size() * sizeof(float);
    const size_t result_bytes = lhs.rows() * rhs.cols() * sizeof(float);
    if (lhs_bytes == 0 || rhs_bytes == 0 || result_bytes == 0) {
        throw std::invalid_argument("OpenCL matrix multiplication dimensions must be positive");
    }

    const auto clock_start = std::chrono::steady_clock::now();
    cl_int error = CL_SUCCESS_VALUE;
    cl_mem lhs_buffer = backend.create_buffer(
        backend.context.handle, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        lhs_bytes, const_cast<float*>(lhs.data()), &error);
    if (error != CL_SUCCESS_VALUE || lhs_buffer == nullptr) {
        throw std::runtime_error("Unable to create OpenCL matrix left buffer");
    }
    BufferHandle lhs_handle{lhs_buffer, backend.release_mem_object};

    cl_mem rhs_buffer = backend.create_buffer(
        backend.context.handle, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        rhs_bytes, const_cast<float*>(rhs.data()), &error);
    if (error != CL_SUCCESS_VALUE || rhs_buffer == nullptr) {
        throw std::runtime_error("Unable to create OpenCL matrix right buffer");
    }
    BufferHandle rhs_handle{rhs_buffer, backend.release_mem_object};

    cl_mem result_buffer = backend.create_buffer(
        backend.context.handle, CL_MEM_WRITE_ONLY,
        result_bytes, nullptr, &error);
    if (error != CL_SUCCESS_VALUE || result_buffer == nullptr) {
        throw std::runtime_error("Unable to create OpenCL matrix result buffer");
    }
    BufferHandle result_handle{result_buffer, backend.release_mem_object};

    static const char source[] =
        "__kernel void matmul_naive(__global const float* lhs,\n"
        "                            __global const float* rhs,\n"
        "                            __global float* result,\n"
        "                            uint lhs_cols,\n"
        "                            uint result_cols) {\n"
        "    uint row = get_global_id(0);\n"
        "    uint col = get_global_id(1);\n"
        "    uint result_rows = get_global_size(0);\n"
        "    if (row >= result_rows || col >= result_cols) return;\n"
        "    float sum = 0.0f;\n"
        "    for (uint inner = 0; inner < lhs_cols; ++inner) {\n"
        "        sum += lhs[row * lhs_cols + inner] * rhs[inner * result_cols + col];\n"
        "    }\n"
        "    result[row * result_cols + col] = sum;\n"
        "}\n";
    const char* source_ptr = source;
    size_t source_size = sizeof(source) - 1;
    cl_program program_handle = backend.create_program(
        backend.context.handle, 1, &source_ptr, &source_size, &error);
    if (error != CL_SUCCESS_VALUE || program_handle == nullptr) {
        throw std::runtime_error("Unable to create OpenCL matrix program");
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
        throw std::runtime_error("OpenCL matrix build failed:\n" + log);
    }

    cl_kernel kernel_handle = backend.create_kernel(program.handle, "matmul_naive", &error);
    if (error != CL_SUCCESS_VALUE || kernel_handle == nullptr) {
        throw std::runtime_error("Unable to create OpenCL matrix kernel");
    }
    KernelHandle kernel{kernel_handle, backend.release_kernel};

    cl_uint lhs_cols = static_cast<cl_uint>(lhs.cols());
    cl_uint result_cols = static_cast<cl_uint>(rhs.cols());
    if (lhs.cols() > std::numeric_limits<cl_uint>::max() ||
        rhs.cols() > std::numeric_limits<cl_uint>::max() ||
        lhs.rows() > std::numeric_limits<cl_uint>::max()) {
        throw std::length_error("OpenCL matrix dimensions exceed supported kernel uint range");
    }
    if (backend.set_kernel_arg(kernel.handle, 0, sizeof(cl_mem), &lhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(kernel.handle, 1, sizeof(cl_mem), &rhs_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(kernel.handle, 2, sizeof(cl_mem), &result_buffer) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(kernel.handle, 3, sizeof(cl_uint), &lhs_cols) != CL_SUCCESS_VALUE ||
        backend.set_kernel_arg(kernel.handle, 4, sizeof(cl_uint), &result_cols) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to configure OpenCL matrix kernel arguments");
    }

    EventHandle write_lhs;
    if (backend.enqueue_write(backend.queue.handle, lhs_handle.handle, CL_TRUE,
                              0, lhs_bytes, lhs.data(), 0, nullptr,
                              &write_lhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix left transfer");
    }
    write_lhs.release = backend.release_event;

    EventHandle write_rhs;
    if (backend.enqueue_write(backend.queue.handle, rhs_handle.handle, CL_TRUE,
                              0, rhs_bytes, rhs.data(), 0, nullptr,
                              &write_rhs.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix right transfer");
    }
    write_rhs.release = backend.release_event;

    size_t global_size[2] = {lhs.rows(), rhs.cols()};
    EventHandle kernel_event;
    const auto kernel_clock_start = std::chrono::steady_clock::now();
    if (backend.enqueue_kernel(backend.queue.handle, kernel.handle, 2, nullptr,
                               global_size, nullptr, 0, nullptr,
                               &kernel_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix kernel");
    }
    kernel_event.release = backend.release_event;
    if (backend.finish(backend.queue.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to synchronize OpenCL matrix kernel");
    }
    const auto kernel_clock_finish = std::chrono::steady_clock::now();
    const double kernel_clock_ms =
        std::chrono::duration<double, std::milli>(
            kernel_clock_finish - kernel_clock_start).count();

    cpu::Matrix output(lhs.rows(), rhs.cols());
    EventHandle read_event;
    if (backend.enqueue_read(backend.queue.handle, result_handle.handle, CL_TRUE,
                             0, result_bytes, output.data(), 0, nullptr,
                             &read_event.handle) != CL_SUCCESS_VALUE) {
        throw std::runtime_error("Unable to enqueue OpenCL matrix result transfer");
    }
    read_event.release = backend.release_event;
    backend.finish(backend.queue.handle);

    OpenCLTiming timing;
    timing.host_to_device_ms =
        backend.event_ms(write_lhs.handle) + backend.event_ms(write_rhs.handle);
    timing.kernel_ms = kernel_clock_ms;
    timing.device_to_host_ms = backend.event_ms(read_event.handle);
    const auto clock_finish = std::chrono::steady_clock::now();
    timing.end_to_end_ms =
        std::chrono::duration<double, std::milli>(clock_finish - clock_start).count();
    return {std::move(output), timing};
}

} // namespace gpuforge::gpu
