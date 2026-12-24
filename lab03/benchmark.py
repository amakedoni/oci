#!/usr/bin/env python3
"""Run the lab 3 benchmark on an Apple M4 Mac and save a new JSON file.

Usage: python3 lab03/benchmark.py /tmp/lab03-results.json
"""

import argparse
from datetime import datetime
import hashlib
import json
from pathlib import Path
import platform
import random
import re
import shutil
from statistics import mean, stdev
import subprocess
from tempfile import TemporaryDirectory


SIZES = (10_000, 100_000, 1_000_000)
THREADS = range(1, 11)
CLUSTERS = 16
DATA_SEED = 19
ORDER_SEED = 19
REPETITIONS = 7
CFLAGS = "-std=gnu11 -Wall -pthread -O2"
SOURCE_FILES = ("parent.c", "child.c", "Makefile")
CENTER_LINE = re.compile(
    r"^Кластер (\d+): центр \((-?\d+\.\d{2}), (-?\d+\.\d{2})\)$", re.MULTILINE
)
TIME_LINE = re.compile(r"^Время выполнения: (\d+\.\d{9}) секунд$", re.MULTILINE)


def command(*args):
    return subprocess.check_output(args, encoding="utf-8", timeout=60).strip()


def read_environment():
    if (platform.system(), platform.machine()) != ("Darwin", "arm64"):
        raise RuntimeError("The benchmark requires native arm64 macOS")

    profile = command("/usr/sbin/system_profiler", "-json", "-detailLevel", "mini", "SPHardwareDataType")
    hardware = json.loads(profile)["SPHardwareDataType"][0]
    cores = re.fullmatch(r"proc (\d+)(?::\d+)?:(\d+):(\d+)", hardware["number_processors"])
    if hardware["chip_type"] != "Apple M4" or not cores or cores.groups() != ("10", "4", "6"):
        raise RuntimeError("The benchmark requires Apple M4 with 4 performance and 6 efficiency cores")

    return {
        "model": hardware["machine_name"],
        "model_identifier": hardware["machine_model"],
        "chip": hardware["chip_type"],
        "cores": int(cores[1]),
        "performance_cores": int(cores[2]),
        "efficiency_cores": int(cores[3]),
        "memory": hardware["physical_memory"],
        "architecture": platform.machine(),
        "macos_version": command("/usr/bin/sw_vers", "-productVersion"),
        "macos_build": command("/usr/bin/sw_vers", "-buildVersion"),
        "python_version": platform.python_version(),
        "compiler": command("gcc", "--version").splitlines()[0],
    }


def write_dataset(path, size):
    rng = random.Random(DATA_SEED)
    centers = [(100 * (i % 4), 100 * (i // 4)) for i in range(CLUSTERS)]
    with path.open("w", encoding="ascii", newline="\n") as inputs:
        inputs.write(f"{size}\n")
        for x, y in centers:
            inputs.write(f"{x} {y}\n")
        for i in range(size - CLUSTERS):
            x, y = centers[i % CLUSTERS]
            inputs.write(f"{x + rng.randint(-10, 10)} {y + rng.randint(-10, 10)}\n")
        inputs.write(f"{CLUSTERS}\n")


def run_lab(binary, dataset, threads):
    with dataset.open("rb") as inputs:
        result = subprocess.run(
            [str(binary), "-t", str(threads)], stdin=inputs, capture_output=True,
            encoding="utf-8", timeout=60,
        )
    description = f"N={dataset.stem}, p={threads}"
    if result.returncode or result.stderr.strip():
        raise RuntimeError(f"{description}: exit {result.returncode}: {result.stderr.strip()}")
    if f"Количество потоков: {threads}" not in result.stdout.splitlines():
        raise RuntimeError(f"{description}: wrong thread count in stdout")

    centers = CENTER_LINE.findall(result.stdout)
    if [int(number) for number, _, _ in centers] != list(range(1, CLUSTERS + 1)):
        raise RuntimeError(f"{description}: incomplete cluster output")
    times = TIME_LINE.findall(result.stdout)
    if len(times) != 1 or float(times[0]) <= 0:
        raise RuntimeError(f"{description}: invalid CLOCK_MONOTONIC time")
    return times[0], [[x, y] for _, x, y in centers]


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def measure(build_dir, result):
    source_dir = Path(__file__).resolve().with_name("src")
    for name in SOURCE_FILES:
        shutil.copyfile(source_dir / name, build_dir / name)
    build = subprocess.run(
        ["make", f"CFLAGS={CFLAGS}"], cwd=build_dir, check=True,
        capture_output=True, encoding="utf-8", timeout=60,
    )
    binary = build_dir / "lab3"
    binary_format = command("/usr/bin/file", "-b", str(binary))
    if "Mach-O 64-bit executable arm64" not in binary_format:
        raise RuntimeError(f"Expected a native arm64 executable, got {binary_format}")
    result["build"] = {
        "command": build.stdout.strip(),
        "executable_format": binary_format,
        "source_sha256": {name: sha256(build_dir / name) for name in SOURCE_FILES},
    }

    datasets = {size: build_dir / f"{size}.in" for size in SIZES}
    for size, path in datasets.items():
        write_dataset(path, size)
    result["datasets"] = {str(size): {"sha256": sha256(path)} for size, path in datasets.items()}

    configurations = [(size, threads) for size in SIZES for threads in THREADS]
    random.Random(ORDER_SEED).shuffle(configurations)
    result["started_at"] = datetime.now().astimezone().isoformat(timespec="seconds")
    for order, (size, threads) in enumerate(configurations, start=1):
        elapsed_times = []
        dataset_info = result["datasets"][str(size)]
        for _ in range(1 + REPETITIONS):
            elapsed, centers = run_lab(binary, datasets[size], threads)
            if centers != dataset_info.setdefault("centers", centers):
                raise RuntimeError(f"N={size}, p={threads}: cluster centers differ between runs")
            elapsed_times.append(elapsed)

        warmup, *measured = elapsed_times
        timings_ns = [int(value.replace(".", "")) for value in measured]
        result["configurations"].append({
            "order": order,
            "points": size,
            "threads": threads,
            "warmup_seconds": warmup,
            "measurements_seconds": measured,
            "mean_ms": mean(timings_ns) / 1_000_000,
            "min_ms": min(timings_ns) / 1_000_000,
            "max_ms": max(timings_ns) / 1_000_000,
            "sample_stdev_ms": stdev(timings_ns) / 1_000_000,
        })
        print(f"{order:2}/{len(configurations)}: N={size:>7}, p={threads:2}", flush=True)
    result["finished_at"] = datetime.now().astimezone().isoformat(timespec="seconds")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("output", type=Path, help="path to a new JSON file")
    args = parser.parse_args()
    if args.output.exists() or not args.output.parent.is_dir():
        parser.error("The output must be a new file in an existing directory")

    environment = read_environment()
    print(f"{environment['model']}, {environment['chip']}, macOS {environment['macos_version']}", flush=True)
    result = {
        "environment": environment,
        "timer": "CLOCK_MONOTONIC",
        "clusters": CLUSTERS,
        "dataset_seed": DATA_SEED,
        "configuration_order_seed": ORDER_SEED,
        "warmups_per_configuration": 1,
        "measurements_per_configuration": REPETITIONS,
        "configurations": [],
    }
    with TemporaryDirectory(prefix="lab03-benchmark-") as temporary:
        measure(Path(temporary), result)

    baseline = {row["points"]: row["mean_ms"] for row in result["configurations"] if row["threads"] == 1}
    for row in result["configurations"]:
        row["speedup"] = baseline[row["points"]] / row["mean_ms"]
        row["efficiency_percent"] = row["speedup"] / row["threads"] * 100

    with args.output.open("x", encoding="utf-8") as output:
        json.dump(result, output, ensure_ascii=False, indent=2)
        output.write("\n")


if __name__ == "__main__":
    main()
