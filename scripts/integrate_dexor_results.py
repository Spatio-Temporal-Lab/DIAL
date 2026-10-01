#!/usr/bin/env python3

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
from pathlib import Path
import subprocess
import sys
from typing import Iterable

from experiment_spec import DATASETS


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEXOR_RUNNER = PROJECT_ROOT / "scripts/run_dexor_jar.py"
DEXOR_METHOD = "DeXOR"
NORMALIZED_VALUE_COUNT = 1000
VALUE_WIDTH_BITS = 64


@dataclass(frozen=True)
class DexorResult:
    compression_ratio: float | None
    compression_time: float | None
    decompression_time: float | None
    value_count: int
    average_bits: float | None
    compression_speed: float | None
    decompression_speed: float | None
    status: str

    @property
    def valid(self) -> bool:
        return self.status == "ok"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--result-dir", type=Path, required=True)
    parser.add_argument("--java")
    parser.add_argument("--javac")
    parser.add_argument("--jar", type=Path, required=True)
    parser.add_argument(
        "--overall-data-dir",
        type=Path,
        default=PROJECT_ROOT / "data_set",
    )
    return parser.parse_args()


def invalid_result(status: str) -> DexorResult:
    return DexorResult(None, None, None, 0, None, None, None, status)


def parse_dexor_table(path: Path) -> dict[str, DexorResult]:
    results: dict[str, DexorResult] = {}
    with path.open(encoding="utf-8", newline="") as source:
        rows = csv.reader(source)
        next(rows)
        for row in rows:
            dataset = row[0] + ".csv"
            value_count = int(float(row[1]))
            compression_speed = float(row[2])
            average_bits = float(row[3])
            if len(row) < 5 or not row[4]:
                results[dataset] = DexorResult(
                    None,
                    None,
                    None,
                    value_count,
                    average_bits,
                    compression_speed,
                    None,
                    "validation_failed",
                )
                continue
            decompression_speed = float(row[4])
            results[dataset] = DexorResult(
                average_bits / VALUE_WIDTH_BITS,
                8_000_000.0 / compression_speed,
                8_000_000.0 / decompression_speed,
                value_count,
                average_bits,
                compression_speed,
                decompression_speed,
                "ok",
            )
    return results


def run_dexor(
    data_dir: Path,
    output: Path,
    java: str | None,
    javac: str | None,
    jar: Path,
) -> dict[str, DexorResult]:
    command = [
        sys.executable,
        str(DEXOR_RUNNER),
        "--data-dir",
        str(data_dir),
        "--output",
        str(output),
        "--jar",
        str(jar),
    ]
    if java:
        command.extend(("--java", java))
    if javac:
        command.extend(("--javac", javac))
    subprocess.run(command, cwd=PROJECT_ROOT, check=True)
    return parse_dexor_table(output)


def format_metric(value: float | None) -> str:
    return "N/A" if value is None else f"{value:.6f}"


def read_csv(path: Path) -> list[list[str]]:
    with path.open(encoding="utf-8", newline="") as source:
        return list(csv.reader(source))


def write_csv(path: Path, rows: Iterable[Iterable[str]]) -> None:
    with path.open("w", encoding="utf-8", newline="") as destination:
        csv.writer(destination, lineterminator="\n").writerows(rows)


def merge_wide_cr(
    path: Path,
    datasets: tuple[str, ...],
    results: dict[str, DexorResult],
) -> None:
    rows = read_csv(path)
    retained: list[list[str]] = []
    index = 0
    while index < len(rows):
        if rows[index] and rows[index][0] == DEXOR_METHOD:
            index += 2
            continue
        retained.append(rows[index])
        if index + 1 < len(rows):
            retained.append(rows[index + 1])
        index += 2
    retained.append([DEXOR_METHOD, *datasets, ""])
    retained.append([
        " ",
        *[
            format_metric(
                results.get(dataset, invalid_result("missing_output")).compression_ratio
            )
            for dataset in datasets
        ],
        "",
    ])
    write_csv(path, retained)


def merge_wide_time(
    path: Path,
    datasets: tuple[str, ...],
    results: dict[str, DexorResult],
    field: str,
) -> None:
    rows = [row for row in read_csv(path) if not row or row[0] != DEXOR_METHOD]
    rows.append([
        DEXOR_METHOD,
        *[
            format_metric(
                getattr(results.get(dataset, invalid_result("missing_output")), field)
            )
            for dataset in datasets
        ],
        "",
    ])
    write_csv(path, rows)


def write_detail_table(
    path: Path,
    datasets: tuple[str, ...],
    results: dict[str, DexorResult],
) -> None:
    rows: list[list[str]] = [[
        "Dataset",
        "ValueCount",
        "AverageBitsPerValue",
        "CompressionRatio",
        "CompressionSpeed",
        "DecompressionSpeed",
        "CompressionTimePer1000Values",
        "DecompressionTimePer1000Values",
        "Status",
    ]]
    for dataset in datasets:
        result = results.get(dataset, invalid_result("missing_output"))
        rows.append([
            dataset,
            str(result.value_count),
            format_metric(result.average_bits),
            format_metric(result.compression_ratio),
            format_metric(result.compression_speed),
            format_metric(result.decompression_speed),
            format_metric(result.compression_time),
            format_metric(result.decompression_time),
            result.status,
        ])
    write_csv(path, rows)


def main() -> None:
    args = parse_args()
    result_dir = args.result_dir.expanduser().resolve()
    data_dir = args.overall_data_dir.expanduser().resolve()
    dexor_dir = result_dir / "dexor"
    dexor_dir.mkdir(parents=True, exist_ok=True)
    raw_output = dexor_dir / "DeXOR.csv"
    results = run_dexor(
        data_dir,
        raw_output,
        args.java,
        args.javac,
        args.jar.expanduser().resolve(),
    )

    merge_wide_cr(result_dir / "overall_cr_table.csv", DATASETS, results)
    merge_wide_time(
        result_dir / "overall_ct_table.csv",
        DATASETS,
        results,
        "compression_time",
    )
    merge_wide_time(
        result_dir / "overall_dt_table.csv",
        DATASETS,
        results,
        "decompression_time",
    )
    write_detail_table(
        result_dir / "dexor_overall_detail_table.csv", DATASETS, results
    )

    valid = sum(
        results.get(dataset, invalid_result("missing_output")).valid
        for dataset in DATASETS
    )
    print(
        f"Integrated DeXOR into overall: {valid}/{len(DATASETS)} "
        "valid result rows; the remainder are N/A"
    )


if __name__ == "__main__":
    main()
