# GPUForge v1.0.0

When does a faster GPU kernel actually make a program faster?

I built GPUForge to investigate that question across nine workloads using C++17 and OpenCL. The results that taught me the most came from two very different workloads on the same Intel Arc laptop.

For 512 × 512 matrix multiplication, a tiled GPU implementation finished in 9.13 ms end to end, compared with 33.44 ms for four-thread OpenMP. That was a 3.66× speedup in this run.

For vector addition, the GPU kernel took just 1.42 ms. Once I included input generation and the work of getting data to the device and back, the GPU path took 45.26 ms. Four CPU workers finished in 29.14 ms.

That difference changed how I read a performance chart. I now start by asking where the timer begins, where it ends and whether both implementations produced the same answer.

GPUForge v1.0.0 is available for Windows and Linux. The dashboard lets you inspect the recorded measurements and step through tile loading and parallel reductions.

I’m looking for software engineering internship opportunities involving C++, GPU computing and performance analysis. I’d love to hear how other engineers decide when to keep a workload on the CPU.

[Explore the dashboard](https://gpuforge-dashboard.vercel.app/)

[Read the source and download v1.0.0](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0)

#Cpp #OpenCL #GPUComputing #PerformanceEngineering
