# Running the GPUForge archive

Download the archive and matching checksum from the
[official release](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0).
Check the SHA256 sidecar against the archive before extracting. On Windows
use `Get-FileHash <archive> -Algorithm SHA256`. On Linux run
`sha256sum -c <archive>.sha256` in the download directory.

Extract the entire archive. Run these commands from its root. In PowerShell
use `./bin/gpuforge.exe`. To run elsewhere use an absolute executable path.

```sh
./bin/gpuforge --version
./bin/gpuforge list-workloads
./bin/gpuforge benchmark --workload matmul --size 64 --algorithm parallel --threads 4
./bin/gpuforge benchmark --workload sum --size 100003 --threads 4 --format both --output sum
./bin/gpuforge list-backends
```

The Windows x64 build uses the MSVC runtime, including OpenMP when enabled.
Keep the runtime DLLs beside the executable. Linux x86-64 builds target
Ubuntu 24.04 with compatible glibc, libstdc++ and libgomp. CPU commands
need no OpenCL SDK or driver. For GPU execution install a vendor GPU driver
with an OpenCL loader and run `./bin/gpuforge info`. Kernels are embedded.
The .cl files are reference sources. Editing them does not change the binary.

See docs/WORKLOADS.md for layouts and metrics and docs/OPENCL.md for timing.
README links to screenshots and data refer to the [source repository](https://github.com/Rohit100z/GPUForge).
