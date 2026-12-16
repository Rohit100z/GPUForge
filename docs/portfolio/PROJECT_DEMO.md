# Demonstrating GPUForge

## Prepare once

Download [v1.0.0](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0), [check the checksum](../USAGE.md) and extract the entire archive. In PowerShell, start in its root and run the following. On Linux use `./bin/gpuforge` in place of `& $exe`.

```powershell
$exe = './bin/gpuforge.exe'
& $exe --version
& $exe info
& $exe list-workloads
& $exe benchmark --workload matmul --size 64 --algorithm parallel --threads 4 --warmups 1 --repetitions 3 --format both --output demo
```

Use a writable directory and a fresh output name. Check that `demo.json` and `demo.csv` exist. Keep [Overview](https://gpuforge-dashboard.vercel.app/), [Benchmark Explorer](https://gpuforge-dashboard.vercel.app/#/benchmarks?dataset=6), [Kernel Analysis](https://gpuforge-dashboard.vercel.app/#/kernels) and [GPU tiling](https://gpuforge-dashboard.vercel.app/#/lab?model=tiling) open. Separate live output from archived measurements. Close private tabs before screen sharing.

**Save two shortcuts.** The [matrix view](https://gpuforge-dashboard.vercel.app/#/benchmarks?dataset=6&job=matmul&metric=total&stat=median_ms) and [vector-add view](https://gpuforge-dashboard.vercel.app/#/benchmarks?dataset=6&job=vector-add&metric=total&stat=median_ms) open at the correct statistic. The Explorer's **Speedup vs serial** column uses the serial baseline. To demonstrate 3.66×, divide the OpenMP and tiled GPU total medians. Using the serial column would give an entirely different comparison.

## Two minutes

| Clock | Action and spoken explanation |
| --- | --- |
| 0:00–0:20 | Show Overview. “My question was whether moving the math to a GPU also reduces the time a caller waits. I built a native benchmark and a viewer for the results.” |
| 0:20–0:45 | Show the 64-square command and the validation result. “This is a small CPU sanity check. Both versions see seeded inputs and I compare the answers before timing.” |
| 0:45–1:15 | In Phase 6 filter to matrix multiplication and total median. “Here are the recorded 512-square results on Intel Arc. Four-thread OpenMP took 33.44 ms. Tiled OpenCL took 9.13 ms. That’s 3.66× in this comparison.” |
| 1:15–1:40 | Select vector addition. “Here the GPU total is 45.26 ms versus 29.14 ms on four workers. One add per pair offers little work to cover movement and setup.” |
| 1:40–2:00 | Step through the tiling lab. “These cells show what a group shares before it computes. The animation is illustrative. I would next test resident inputs to isolate repeated transfer costs.” |

## Five minutes

**0:00–0:40 · Set the contract.** Show `--version`, `info` and the release. “The CLI owns execution. This browser reads files. The archived runs used a Core Ultra 7 155H and Intel Arc integrated graphics.” Explain that the release came after the measurements.

**0:40–1:30 · Prove the path.** Run the CPU command. Open `demo.json` and point to `configuration`, `results`, `validation.status` and `timing.end_to_end.median_ms`. Use Import file to load the JSON in the browser. Remove the local dataset before showing the archived numbers.

**1:30–2:20 · Explain a measurement.** Return to Phase 6, matrix multiplication, end-to-end median. Divide 33.4352 by 9.1333. Switch to kernel timing and point out that 1.150833 ms excludes host preparation. “Dividing the CPU total by this kernel number would answer the wrong question.”

**2:20–3:15 · Walk a tile.** In Simulation Lab select GPU tiling, matrix side 5 and tile 2. Step through loads, the barrier and partial products. Scrub to a boundary group. “Invalid loads contribute zero. The inactive output lanes still participate in synchronization.” Show the two barriers in [matmul_tiled.cl](../../kernels/opencl/matmul_tiled.cl).

**3:15–4:05 · Defend the optimization.** In Kernel Analysis choose 1024 and tile 32 for the size series. “The median kernel went from 23.220 to 11.889 ms, about 1.95×. Total speedup was only 1.20×. Tile 16 won the separate kernel sweeps. Larger groups can face resource limits.”

**4:05–4:40 · Show a loss.** Open the Phase 6 vector-add rows. Compare totals and then computation. Explain that the CPU and integrated GPU share physical memory, yet OpenCL still issues writes, dispatch and a read. Avoid attributing the full gap to one cause.

**4:40–5:00 · Close.** “The most important bug was timing queue delay instead of command execution. I can show the event selectors, the corrected reports and the excluded historical data.” Offer to walk through [event_ms](../../src/gpu/opencl_backend.cpp) or the [validation tests](../../tests/unit/numerical_validation_test.cpp).

## If something fails

- No OpenCL device. Show `list-backends`, run the CPU demo and label GPU results as archived. An explicit unavailable request can exit with code 3.
- No network. Open the saved [overview](../screenshots/overview-1440.png), [explorer](../screenshots/benchmarks-1280.png) and [raw JSON](../../benchmarks/data/phase6_matmul.json) from your checkout.
- Different live result. Preserve it. Check size, build, driver, workers, temperature and timing boundary. Do not keep rerunning until the number looks familiar.
- Asked about authorship. Describe your actual contribution, assistance used and a concrete verification you performed. Offer to trace or modify a small example on paper.
