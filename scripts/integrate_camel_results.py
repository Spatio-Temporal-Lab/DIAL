#!/usr/bin/env python3
"""Run Camel and merge its external-Java results into DIAL experiment tables."""

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
import math
from pathlib import Path
import subprocess
import sys
from typing import Iterable


from experiment_spec import DATASETS

PROJECT_ROOT = Path(__file__).resolve().parents[1]
CAMEL_RUNNER = PROJECT_ROOT / "scripts/run_camel_jar.py"
CAMEL_METHOD = "Camel"
BLOCK_SIZE_OVERALL = 1000

@dataclass(frozen=True)
class CamelResult:
    compression_ratio: float | None
    compression_time: float | None
    decompression_time: float | None
    status: str

    @property
    def valid(self) -> bool:
        return (
            self.compression_ratio is not None
            and self.compression_time is not None
            and self.decompression_time is not None
            and self.status == "ok"
        )


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Run Camel and merge it into a DIAL result directory."
    )
    parser.add_argument(
        "--mode", choices=("overall", "ablation"), required=True
    )
    parser.add_argument("--result-dir", type=Path, required=True)
    parser.add_argument("--java", type=Path)
    parser.add_argument("--javac", type=Path)
    parser.add_argument("--jar", type=Path)
    parser.add_argument(
        "--overall-data-dir",
        type=Path,
        default=PROJECT_ROOT / "data_set",
    )
    return parser.parse_args()


def format_metric(value: float | None) -> str:
    return "N/A" if value is None else f"{value:.6f}"


def invalid_result(status: str = "lossless_mismatch_or_failed") -> CamelResult:
    return CamelResult(None, None, None, status)


def parse_camel_table(path: Path) -> dict[str, CamelResult]:
    results: dict[str, CamelResult] = {}
    with path.open(encoding="utf-8", newline="") as source:
        reader = csv.DictReader(source, delimiter="\t")
        required = {
            "FileName",
            "CompressorRatio",
            "CompressionTime",
            "DecompressionTime",
            "Status",
        }
        if reader.fieldnames is None or not required.issubset(reader.fieldnames):
            raise ValueError(
                f"{path}: unexpected Camel header {reader.fieldnames!r}"
            )

        for line_number, row in enumerate(reader, start=2):
            dataset = (row.get("FileName") or "").lstrip("/")
            if not dataset:
                raise ValueError(f"{path}:{line_number}: missing FileName")
            status = row.get("Status") or "missing_status"
            if status != "ok":
                results[dataset] = invalid_result(status)
                continue
            try:
                ratio = float(row["CompressorRatio"] or "")
                compression_time = float(row["CompressionTime"] or "")
                decompression_time = float(row["DecompressionTime"] or "")
            except ValueError:
                results[dataset] = invalid_result("invalid_numeric_output")
                continue

            values = (ratio, compression_time, decompression_time)
            if (
                not all(math.isfinite(value) for value in values)
                or ratio <= 0.0
                or compression_time <= 0.0
                or decompression_time <= 0.0
            ):
                results[dataset] = invalid_result()
            else:
                results[dataset] = CamelResult(
                    ratio,
                    compression_time,
                    decompression_time,
                    "ok",
                )
    return results


def run_camel(
    data_dir: Path,
    output: Path,
    java: Path | None,
    javac: Path | None,
    jar: Path | None,
) -> dict[str, CamelResult]:
    command = [
        sys.executable,
        str(CAMEL_RUNNER),
        "--data-dir",
        str(data_dir),
        "--output",
        str(output),
    ]
    if java is not None:
        command.extend(("--java", str(java)))
    if javac is not None:
        command.extend(("--javac", str(javac)))
    if jar is not None:
        command.extend(("--jar", str(jar)))
    subprocess.run(command, cwd=PROJECT_ROOT, check=True)
    return parse_camel_table(output)


def read_csv(path: Path) -> list[list[str]]:
    if not path.is_file():
        raise FileNotFoundError(f"missing C++ result table: {path}")
    with path.open(encoding="utf-8", newline="") as source:
        return list(csv.reader(source))


def write_csv(path: Path, rows: Iterable[Iterable[str]]) -> None:
    with path.open("w", encoding="utf-8", newline="") as destination:
        writer = csv.writer(destination, lineterminator="\n")
        writer.writerows(rows)


def merge_wide_cr(
    path: Path,
    datasets: tuple[str, ...],
    results: dict[str, CamelResult],
) -> None:
    rows = read_csv(path)
    retained: list[list[str]] = []
    index = 0
    while index < len(rows):
        row = rows[index]
        if row and row[0] == CAMEL_METHOD:
            index += 2
            continue
        retained.append(row)
        if index + 1 < len(rows):
            retained.append(rows[index + 1])
        index += 2

    retained.append([CAMEL_METHOD, *datasets, ""])
    retained.append(
        [
            " ",
            *[
                format_metric(
                    results.get(dataset, invalid_result("missing_output"))
                    .compression_ratio
                )
                for dataset in datasets
            ],
            "",
        ]
    )
    write_csv(path, retained)


def merge_wide_time(
    path: Path,
    datasets: tuple[str, ...],
    results: dict[str, CamelResult],
    field: str,
) -> None:
    rows = [
        row for row in read_csv(path) if not row or row[0] != CAMEL_METHOD
    ]
    rows.append(
        [
            CAMEL_METHOD,
            *[
                format_metric(
                    getattr(
                        results.get(
                            dataset, invalid_result("missing_output")
                        ),
                        field,
                    )
                )
                for dataset in datasets
            ],
            "",
        ]
    )
    write_csv(path, rows)


def write_detail_table(
    path: Path,
    datasets: tuple[str, ...],
    block_results: dict[int, dict[str, CamelResult]],
) -> None:
    rows: list[list[str]] = [
        [
            "Dataset",
            "BlockSize",
            "CompressionRatio",
            "CompressionTimePerBlock",
            "DecompressionTimePerBlock",
            "Status",
        ]
    ]
    for block_size, results in block_results.items():
        for dataset in datasets:
            result = results.get(dataset, invalid_result("missing_output"))
            rows.append(
                [
                    dataset,
                    str(block_size),
                    format_metric(result.compression_ratio),
                    format_metric(result.compression_time),
                    format_metric(result.decompression_time),
                    result.status,
                ]
            )
    write_csv(path, rows)


def integrate_wide_mode(
    mode: str,
    result_dir: Path,
    overall_data_dir: Path,
    java: Path | None,
    javac: Path | None,
    jar: Path | None,
) -> None:
    camel_dir = result_dir / "camel"
    camel_dir.mkdir(parents=True, exist_ok=True)
    raw_output = camel_dir / f"{mode}_raw.tsv"
    results = run_camel(
        overall_data_dir, raw_output, java, javac, jar
    )

    suffix = "" if mode == "overall" else "_ab"
    merge_wide_cr(
        result_dir / f"overall_cr{suffix}_table.csv",
        DATASETS,
        results,
    )
    merge_wide_time(
        result_dir / f"overall_ct{suffix}_table.csv",
        DATASETS,
        results,
        "compression_time",
    )
    merge_wide_time(
        result_dir / f"overall_dt{suffix}_table.csv",
        DATASETS,
        results,
        "decompression_time",
    )
    write_detail_table(
        result_dir / f"camel_{mode}_detail_table.csv",
        DATASETS,
        {BLOCK_SIZE_OVERALL: results},
    )

    valid = sum(
        results.get(dataset, invalid_result("missing_output")).valid
        for dataset in DATASETS
    )
    print(
        f"Integrated Camel into {mode}: "
        f"{valid}/{len(DATASETS)} valid result rows; "
        "the remainder are N/A"
    )


def main() -> None:
    args = parse_args()
    result_dir = args.result_dir.expanduser().resolve()
    overall_data_dir = args.overall_data_dir.expanduser().resolve()
    java = args.java.expanduser().resolve() if args.java else None
    javac = args.javac.expanduser().resolve() if args.javac else None
    jar = args.jar.expanduser().resolve() if args.jar else None

    if not result_dir.is_dir():
        raise FileNotFoundError(f"result directory does not exist: {result_dir}")
    if not overall_data_dir.is_dir():
        raise FileNotFoundError(
            f"Overall dataset directory does not exist: {overall_data_dir}"
        )

    integrate_wide_mode(
        args.mode, result_dir, overall_data_dir, java, javac, jar
    )


if __name__ == "__main__":
    main()
