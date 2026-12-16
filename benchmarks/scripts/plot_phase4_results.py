#!/usr/bin/env python3
"""Plot Phase 4 CPU versus OpenCL benchmark exports."""

import argparse
import csv
import glob
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt


def load_rows(pattern: str) -> list[dict[str, str]]:
    rows = []
    for name in sorted(glob.glob(pattern)):
        with open(name, "r", newline="", encoding="utf-8") as source:
            rows.extend(csv.DictReader(source))
    return rows


def phase4_data(data_directory: Path) -> tuple[list[int], dict[str, list[float]], dict[str, list[float]]]:
    opencl_rows = load_rows(str(data_directory / "phase4_opencl_size_*.csv"))
    simd_rows = load_rows(str(data_directory / "phase4_simd_size_*.csv"))

    sizes = sorted({int(row["rows"]) for row in opencl_rows})
    naive = []
    simd = []
    opencl = []
    opencl_end_to_end = []
    opencl_h2d = []
    opencl_d2h = []
    for size in sizes:
        opencl_size = [row for row in opencl_rows if int(row["rows"]) == size]
        simd_size = [row for row in simd_rows if int(row["rows"]) == size]
        naive_row = next(row for row in opencl_size if row["algorithm"] == "naive")
        opencl_row = next(row for row in opencl_size if row["algorithm"] == "opencl")
        simd_row = next(row for row in simd_size if row["algorithm"] == "simd")
        naive.append(float(naive_row["computation_mean_ms"]))
        simd.append(float(simd_row["computation_mean_ms"]))
        opencl.append(float(opencl_row["opencl_kernel_mean_ms"]))
        opencl_end_to_end.append(float(opencl_row["end_to_end_mean_ms"]))
        opencl_h2d.append(float(opencl_row["opencl_host_to_device_mean_ms"]))
        opencl_d2h.append(float(opencl_row["opencl_device_to_host_mean_ms"]))

    kernels = {
        "Naive CPU": naive,
        "SSE2 SIMD CPU": simd,
        "OpenCL kernel": opencl,
    }
    timings = {
        "OpenCL end-to-end": opencl_end_to_end,
        "OpenCL host-to-device": opencl_h2d,
        "OpenCL kernel": opencl,
        "OpenCL device-to-host": opencl_d2h,
    }
    return sizes, kernels, timings


def save_line_plot(
    sizes: list[int],
    series: dict[str, list[float]],
    ylabel: str,
    title: str,
    output_path: Path,
) -> None:
    figure, axis = plt.subplots(figsize=(9, 5.5), constrained_layout=True)
    for name, values in series.items():
        axis.plot(sizes, values, marker="o", label=name)
    axis.set_xlabel("Square matrix dimension (N)")
    axis.set_ylabel(ylabel)
    axis.set_title(title)
    axis.set_yscale("log")
    axis.grid(alpha=0.25)
    axis.legend(frameon=False)
    figure.savefig(output_path, dpi=160)
    plt.close(figure)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--data-dir", type=Path, default=Path("benchmarks/data"))
    parser.add_argument("--output-dir", type=Path, default=Path("benchmarks/plots"))
    arguments = parser.parse_args()
    arguments.output_dir.mkdir(parents=True, exist_ok=True)

    sizes, kernels, timings = phase4_data(arguments.data_dir)
    save_line_plot(
        sizes,
        kernels,
        "Mean or steady-clock computation time (ms)",
        "CPU versus OpenCL execution time",
        arguments.output_dir / "phase4_cpu_vs_opencl_time.png",
    )
    save_line_plot(
        sizes,
        timings,
        "Measured mean time (ms)",
        "OpenCL timing boundaries",
        arguments.output_dir / "phase4_opencl_timing_boundaries.png",
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
