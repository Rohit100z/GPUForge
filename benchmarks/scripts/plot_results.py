#!/usr/bin/env python3
"""Generate comparison plots from GPUForge schema-version-1 CSV or JSON results."""

import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd


ALGORITHMS = ("naive", "ikj", "tiled", "parallel", "openmp", "simd", "opencl")


def load_json(path: Path) -> pd.DataFrame:
    report = json.loads(path.read_text(encoding="utf-8"))
    if report.get("schema_version") not in (1, 2):
        raise ValueError(f"{path}: unsupported result schema version")
    metadata = report.get("metadata", {})
    configuration = report.get("configuration", {})
    rows = []
    for result in report.get("results", []):
        timing = result.get("timing") or {}
        computation = timing.get("computation") or {}
        validation = result.get("validation") or {}
        rows.append(
            {
                **metadata,
                **configuration,
                "algorithm": result.get("algorithm"),
                "execution_mode": result.get("execution_mode"),
                "available": result.get("available", False),
                "validation_status": validation.get("status", "not_run"),
                "computation_mean_ms": computation.get("mean_ms"),
                "computation_median_ms": computation.get("median_ms"),
                "computation_minimum_ms": computation.get("minimum_ms"),
                "computation_maximum_ms": computation.get("maximum_ms"),
                "computation_standard_deviation_ms": computation.get(
                    "standard_deviation_ms"
                ),
                "opencl_host_to_device_mean_ms": (
                    (timing.get("opencl_host_to_device") or {}).get("mean_ms")
                ),
                "opencl_kernel_mean_ms": (
                    (timing.get("opencl_kernel") or {}).get("mean_ms")
                ),
                "opencl_device_to_host_mean_ms": (
                    (timing.get("opencl_device_to_host") or {}).get("mean_ms")
                ),
                "end_to_end_mean_ms": (timing.get("end_to_end") or {}).get(
                    "mean_ms"
                ),
                "gflops": result.get("gflops"),
                "speedup": result.get("speedup"),
                "maximum_absolute_error": validation.get(
                    "maximum_absolute_error"
                ),
            }
        )
    return pd.DataFrame(rows)


def load_results(paths: list[Path]) -> pd.DataFrame:
    frames = []
    for path in paths:
        if path.suffix.lower() == ".csv":
            frame = pd.read_csv(path)
        elif path.suffix.lower() == ".json":
            frame = load_json(path)
        else:
            raise ValueError(f"{path}: expected a CSV or JSON result file")
        frame["source_file"] = path.name
        frames.append(frame)

    if not frames:
        raise ValueError("Provide at least one benchmark result file")

    results = pd.concat(frames, ignore_index=True)
    required = {
        "schema_version",
        "algorithm",
        "available",
        "validation_status",
        "rows",
        "thread_count",
        "tile_size",
        "computation_mean_ms",
        "computation_standard_deviation_ms",
        "gflops",
        "speedup",
        "maximum_absolute_error",
    }
    missing = required.difference(results.columns)
    if missing:
        raise ValueError("Missing required result columns: " + ", ".join(sorted(missing)))
    schema_versions = pd.to_numeric(results["schema_version"], errors="coerce").dropna()
    if schema_versions.empty or not schema_versions.isin([1, 2]).all():
        raise ValueError("Only benchmark result schema versions 1 and 2 are supported")

    results["available"] = results["available"].astype(str).str.lower().eq("true")
    for column in (
        "rows",
        "inner",
        "cols",
        "thread_count",
        "tile_size",
        "computation_mean_ms",
        "gflops",
        "speedup",
        "maximum_absolute_error",
    ):
        results[column] = pd.to_numeric(results[column], errors="coerce")

    results = results[
        results["available"]
        & results["validation_status"].eq("passed")
        & results["computation_mean_ms"].notna()
    ].copy()
    if results.empty:
        raise ValueError("No available, numerically validated timing results found")
    results["matrix_size"] = np.where(
        (results["rows"] == results["inner"])
        & (results["inner"] == results["cols"]),
        results["rows"],
        np.nan,
    )
    results["plot_label"] = results["matrix_size"].map(
        lambda value: str(int(value)) if pd.notna(value) else "rectangular"
    )
    return results


def save_grouped_plot(
    results: pd.DataFrame,
    value_column: str,
    ylabel: str,
    title: str,
    output_path: Path,
) -> None:
    dimensions = sorted(
        results["plot_label"].unique(),
        key=lambda value: (
            0 if str(value).isdigit() else 1,
            int(value) if str(value).isdigit() else str(value),
        ),
    )
    algorithms = [
        algorithm
        for algorithm in ALGORITHMS
        if algorithm in set(results["algorithm"])
    ]
    x = np.arange(len(dimensions), dtype=float)
    width = 0.82 / max(len(algorithms), 1)

    figure, axis = plt.subplots(figsize=(10, 5.5), constrained_layout=True)
    for index, algorithm in enumerate(algorithms):
        values = []
        errors = []
        for dimension in dimensions:
            selected = results.loc[
                (results["algorithm"] == algorithm)
                & (results["plot_label"] == dimension)
            ]
            samples = selected[value_column].dropna()
            values.append(float(samples.median()) if not samples.empty else np.nan)
            if value_column == "computation_mean_ms":
                deviations = selected["computation_standard_deviation_ms"].dropna()
                errors.append(float(deviations.median()) if not deviations.empty else 0.0)
            else:
                errors.append(0.0)
        positions = x + (index - (len(algorithms) - 1) / 2.0) * width
        axis.bar(
            positions,
            np.asarray(values),
            width,
            yerr=np.asarray(errors),
            capsize=2,
            label=algorithm,
        )

    axis.set_xticks(x, dimensions)
    axis.set_xlabel("Square matrix size (N x N)")
    axis.set_ylabel(ylabel)
    axis.set_title(title)
    if value_column == "maximum_absolute_error":
        axis.set_ylim(bottom=0)
        maximum_error = results[value_column].max()
        if pd.notna(maximum_error) and maximum_error == 0.0:
            axis.text(
                0.5,
                0.5,
                "All validated outputs exactly matched the naive reference.",
                transform=axis.transAxes,
                ha="center",
                va="center",
            )
    axis.grid(axis="y", alpha=0.25)
    axis.legend(ncol=3, frameon=False)
    figure.savefig(output_path, dpi=160)
    plt.close(figure)


def save_scaling_plot(
    results: pd.DataFrame,
    x_column: str,
    algorithm: str,
    xlabel: str,
    title: str,
    output_path: Path,
    matrix_size: int = 512,
) -> None:
    selected = results.loc[
        (results["algorithm"] == algorithm)
        & (results["rows"] == matrix_size)
        & (results["inner"] == matrix_size)
        & (results["cols"] == matrix_size)
    ].copy()
    if selected.empty:
        raise ValueError(f"No validated '{algorithm}' data available for {xlabel}")
    grouped = (
        selected.groupby(x_column, dropna=True)["computation_mean_ms"]
        .median()
        .reset_index()
        .sort_values(x_column)
    )
    if len(grouped) < 2:
        raise ValueError(f"At least two {xlabel} settings are required for its plot")

    deviations = (
        selected.groupby(x_column, dropna=True)["computation_standard_deviation_ms"]
        .median()
        .reindex(grouped[x_column])
        .fillna(0.0)
        .to_numpy(dtype=float)
    )
    figure, axis = plt.subplots(figsize=(8, 5), constrained_layout=True)
    axis.errorbar(
        grouped[x_column].to_numpy(dtype=float),
        grouped["computation_mean_ms"].to_numpy(dtype=float),
        yerr=deviations,
        marker="o",
        capsize=3,
    )
    axis.set_xlabel(xlabel)
    axis.set_ylabel("Median computation time (ms)")
    axis.set_title(title)
    axis.grid(alpha=0.25)
    figure.savefig(output_path, dpi=160)
    plt.close(figure)


def generate_plots(results: pd.DataFrame, output_directory: Path) -> list[Path]:
    output_directory.mkdir(parents=True, exist_ok=True)
    outputs = []
    size_sweep = results.loc[results["source_file"].str.startswith("phase3_size_")]
    if size_sweep.empty:
        size_sweep = results.loc[
            (results["thread_count"] == 1) & (results["tile_size"] == 32)
        ]
    thread_sweep = results.loc[results["source_file"].str.startswith("phase3_threads_")]
    if thread_sweep.empty:
        thread_sweep = results
    tile_sweep = results.loc[results["source_file"].str.startswith("phase3_tile_")]
    if tile_sweep.empty:
        tile_sweep = results
    grouped_plots = (
        ("execution_time", "computation_mean_ms", "Mean computation time (ms)",
         "Execution time by algorithm"),
        ("speedup", "speedup", "Speedup relative to naive",
         "Validated CPU algorithm speedup"),
        ("gflops", "gflops", "GFLOPS", "Validated CPU throughput"),
        ("numerical_error", "maximum_absolute_error", "Maximum absolute error",
         "Maximum absolute numerical error"),
    )
    for name, column, ylabel, title in grouped_plots:
        path = output_directory / f"{name}.png"
        save_grouped_plot(
            size_sweep,
            column,
            ylabel,
            title,
            path,
        )
        outputs.append(path)

    size_results = size_sweep.dropna(subset=["matrix_size"])
    if size_results["matrix_size"].nunique() < 2:
        raise ValueError("At least two square sizes are required for matrix scaling")
    size_path = output_directory / "matrix_size_scaling.png"
    figure, axis = plt.subplots(figsize=(9, 5.5), constrained_layout=True)
    for algorithm in ALGORITHMS:
        selected = size_results.loc[size_results["algorithm"] == algorithm]
        if selected.empty:
            continue
        grouped = (
            selected.groupby("matrix_size")["computation_mean_ms"]
            .median()
            .sort_index()
        )
        axis.plot(
            grouped.index.to_numpy(dtype=float),
            grouped.to_numpy(dtype=float),
            marker="o",
            label=algorithm,
        )
    axis.set_xlabel("Square matrix dimension (N)")
    axis.set_ylabel("Median computation time (ms)")
    axis.set_title("Matrix size scaling")
    axis.grid(alpha=0.25)
    axis.legend(ncol=3, frameon=False)
    figure.savefig(size_path, dpi=160)
    plt.close(figure)
    outputs.append(size_path)

    thread_path = output_directory / "thread_count_scaling.png"
    save_scaling_plot(
        thread_sweep,
        "thread_count",
        "parallel",
        "Standard-thread worker count",
        "Multithreaded matrix multiplication scaling",
        thread_path,
    )
    outputs.append(thread_path)

    tile_path = output_directory / "tile_size_comparison.png"
    save_scaling_plot(
        tile_sweep,
        "tile_size",
        "tiled",
        "Tile size",
        "Tiled matrix multiplication comparison",
        tile_path,
    )
    outputs.append(tile_path)
    return outputs


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", nargs="+", type=Path, help="CSV or JSON result files")
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path("benchmarks/plots"),
        help="Directory for generated PNG plots",
    )
    arguments = parser.parse_args()

    results = load_results(arguments.inputs)
    for path in generate_plots(results, arguments.output_dir):
        print(path)
    print(f"Used {len(results)} numerically validated algorithm/run records.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
