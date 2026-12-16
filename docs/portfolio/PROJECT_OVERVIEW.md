# GPUForge in one conversation

[Live dashboard](https://gpuforge-dashboard.vercel.app/) · [Release](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0) · [Source](https://github.com/Rohit100z/GPUForge)

## Ten seconds

I built GPUForge to answer a question. If the GPU does the arithmetic faster, will the program finish sooner? I ran the same problems on CPU and GPU, checked the answers and timed the whole operation.

## Thirty seconds

GPUForge is a C++17 benchmark suite for nine numerical and image workloads. On my Intel Core Ultra 7 155H laptop, tiled OpenCL matrix multiplication at 512 × 512 finished in 9.13 ms versus 33.44 ms for four-thread OpenMP. Vector addition went the other way. The GPU kernel was fast, yet the CPU finished first once I included input generation and data movement. I built a dashboard so someone else can inspect the comparisons and their limits.

## Technical explanation

The CLI generates seeded FP32 inputs, builds a serial CPU reference and validates each available implementation before timing it. Matrix variants explore loop ordering, cache blocking, row partitioning, OpenMP, SSE2 and two OpenCL kernels. The remaining workloads are vector addition, element-wise multiplication, dot product, sum reduction, transpose, RGB grayscale conversion, box blur and Sobel filtering.

The OpenCL backend loads the driver dynamically. It caches compiled programs and profiles queue commands with device events. A host clock measures a separate run that regenerates inputs. The suite exports versioned JSON and CSV. A static React application reads those reports. The simulations explain execution using small deterministic examples.

## What I would show an AMD interviewer

1. Draw the two barriers in [the tiled kernel](../../kernels/opencl/matmul_tiled.cl). Ask what happens to a work-item outside the output on a partial tile.
2. Show the [timing comparison](../interview/PERFORMANCE_ANALYSIS.md). Explain why a tile selected for kernel time might lose on total time.
3. Open [the release](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0). Explain how CLI version, archive name and tag are checked independently.

The transferable skills are C++ resource ownership, performance measurement, thread safety and GPU memory access. Measurements cover Intel Arc integrated graphics. AMD concepts and a possible HIP port are [interview discussion topics](../interview/AMD_RELEVANCE.md).

## Preparation materials

- [Résumé choices](RESUME_BULLETS.md) and [LinkedIn announcement](LINKEDIN_POST.md)
- [Timed demo](PROJECT_DEMO.md) and [engineering decisions](TECHNICAL_HIGHLIGHTS.md)
- [Code walkthrough](../interview/CODEBASE_GUIDE.md), [question bank](../interview/INTERVIEW_QUESTIONS.md) and [seven-day practice plan](../interview/STUDY_PLAN.md)

Before presenting, identify which decisions you made, what tools or assistants contributed and what you verified yourself. Pick one function you can explain line by line without notes.
