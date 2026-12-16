# Additional workloads

Run `gpuforge list-workloads` for identifiers. CPU is the default. For these
eight workloads `--backend opencl` adds a GPU result alongside the CPU
reference. If no GPU is available the command reports unavailable and exits
with code 3. With `--threads N` above one, a second CPU run uses up to N
workers, capped at the number of input items. It includes worker startup.
Matrix-specific algorithm, tile, buffer and tuning switches are rejected.

## Input and operation conventions

All arrays use contiguous row-major FP32 storage. Vectors have one row.
Images use top-to-bottom rows with no padding. Grayscale conversion consumes
packed RGB triples in that order. Blur and Sobel consume single-channel
images. Generated channels are 8-bit levels normalized to [0,1]. All image
outputs are single-channel floats. Sobel magnitudes can exceed 1. There is
no gamma correction, quantization or file decoding. Both filters replicate
the nearest edge pixel, even for one-pixel axes.

| CLI name | Output for N input elements or pixels | Logical floats moved | FLOPs |
|---|---|---:|---:|
| vector-add | Pairwise sums | 3N | N |
| vector-multiply | Pairwise products | 3N | N |
| dot-product | Sum of pairwise products | 2N + 1 | 2N - 1 |
| sum | Sum of one vector | N + 1 | N - 1 |
| transpose | R x C becomes C x R | 2N | N/A |
| grayscale | 0.299R + 0.587G + 0.114B | 4N | 5N |
| box-blur | Mean of a 3 x 3 neighborhood | 2N | 9N |
| sobel | Euclidean magnitude of 3 x 3 Sobel gradients | 2N | N/A |

Reduction inputs are signed multiples of 1/16 in [-1,1]. CPU partials use
double accumulation and a final FP32 conversion. OpenCL uses FP32 tree sums,
padding inactive lanes with zeros. Each power-of-two group has at most 256
lanes. Subsequent passes alternate between scratch buffers until one scalar
remains. Only the first dot-product pass multiplies. Rounding can differ on
less regular inputs. All comparisons use the configured absolute plus
relative tolerance against the serial reference.

## Measurement and export

Schema 4 extends the [benchmark exports](BENCHMARKING.md). Schema 3 remains
the matrix multiplication format. For the new workloads `inner=1` and tile
settings are unused. The thread count is the requested parallel CPU setting.
The serial and parallel rows use `naive` and `parallel`. Rates divide by mean
CPU computation or summed kernel event time. `million_items_per_second`
counts input positions and `effective_gb_per_second` counts the table's
logical floats at four bytes each in decimal GB. Neither repeated stencil
loads nor internal partial sums count as extra payload. GFLOPS is null
(empty CSV field) for data rearrangement and Sobel, whose square-root cost
has no simple FLOP equivalent. CSV adds `end_to_end_median_ms`; JSON stores
the median in the end-to-end statistics.

Device time sums START-to-END events for all passes. The host operation
includes allocation, uploads, dispatch, synchronization and download.
Programs are cached, buffers are freshly allocated. A separate timed call
includes input generation for each backend. Compilation, validation, warmups
and result consumption are outside that total. Historical Phase 4 transfer
events and superseded pre-0c30fc8 Phase 5 profiling measured queue delay.

## Release observations

Windows, MSVC 19.29 x64 /O2, Core Ultra 7 155H, Intel Arc Graphics
32.0.101.8860, commit 605fd27. Seed 5489, one warmup and five repetitions.
Vectors have 1,048,583 elements, grids are 513 x 769. Values are median
milliseconds. CPU and GPU totals include input generation.

| Workload | Serial total | Four-worker total | GPU kernels | GPU total | Max abs error |
|---|---:|---:|---:|---:|---:|
| box-blur | 11.036 | 7.102 | 0.0859 | 8.231 | 5.96e-08 |
| dot-product | 29.767 | 24.895 | 0.3345 | 33.269 | 0 |
| grayscale | 17.233 | 16.625 | 0.1484 | 19.310 | 1.19e-07 |
| sobel | 11.501 | 6.838 | 0.0941 | 7.702 | 2.38e-07 |
| sum | 16.788 | 15.607 | 0.1334 | 14.779 | 0 |
| transpose | 8.095 | 6.802 | 0.1224 | 7.702 | 0 |
| vector-add | 31.777 | 29.144 | 1.4245 | 45.256 | 0 |
| vector-multiply | 33.792 | 30.556 | 1.5188 | 35.890 | 0 |

GPU kernels were faster than four-worker CPU computation in all eight runs.
Only sum also had a lower GPU total. Generation, allocation, transfer and
dispatch costs matter for these workloads. The small difference for sum
needs more runs before drawing a general conclusion. On 512-square matrix
multiplication the fastest CPU total was 33.435 ms (OpenMP, four threads).
Tile 16 achieved 9.133 ms total and 1.151 ms kernel time, a 3.66x total
speedup in that run. Maximum absolute error was 9.54e-6. All 32 rows passed.

![End-to-end latency](../benchmarks/plots/phase6_latency.png)

![Effective bandwidth](../benchmarks/plots/phase6_bandwidth.png)

## Reproduce in PowerShell

Use a Release build. Output goes under the ignored build directory.

```powershell
$exe = './build/msvc-x64-release/gpuforge.exe'
foreach ($name in 'vector-add','vector-multiply','dot-product','sum','transpose','grayscale','box-blur','sobel','matmul') {
    $options = @('--backend','opencl','--size','1048583')
    if ($name -in 'transpose','grayscale','box-blur','sobel') {
        $options = @('--backend','opencl','--rows','513','--cols','769')
    }
    if ($name -eq 'matmul') {
        $options = @('--algorithm','all','--size','512','--tile-size','16')
    }
    & $exe benchmark --workload $name @options --threads 4 --warmups 1 --repetitions 5 --format both --output "build/phase6_$name"
    if ($LASTEXITCODE) { throw "Benchmark failed for $name" }
}
python benchmarks/scripts/plot_results.py (Get-ChildItem build/phase6_*.csv).FullName --output-dir build/plots
```
