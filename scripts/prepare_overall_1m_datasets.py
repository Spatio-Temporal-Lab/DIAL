#!/usr/bin/env python3
"""Extract Crush archive datasets, keeping at most 1e6 values each."""

from __future__ import annotations

import argparse
import csv
import io
from pathlib import Path
import shutil
import zipfile

from experiment_spec import DATASETS

PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUTPUT_DIR = PROJECT_ROOT / "data_set"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, default=DEFAULT_OUTPUT_DIR)
    parser.add_argument("--limit", type=int, default=1_000_000)
    return parser.parse_args()


def extract_member(
    archive: zipfile.ZipFile, member: str, destination: Path, limit: int
) -> tuple[int, int]:
    original_values = 0
    written_values = 0
    with archive.open(member) as raw_source, destination.open(
        "w", encoding="utf-8", newline="\n"
    ) as output:
        text_source = io.TextIOWrapper(raw_source, encoding="utf-8-sig", newline=None)
        for line in text_source:
            for token in line.split():
                float(token)
                original_values += 1
                if written_values < limit:
                    output.write(token + "\n")
                    written_values += 1
    return original_values, written_values


def main() -> None:
    args = parse_args()
    if args.limit <= 0:
        raise SystemExit("--limit must be positive")
    archive_path = args.archive.expanduser().resolve()
    output_dir = args.output_dir.expanduser().resolve()
    if (
        output_dir == PROJECT_ROOT
        or output_dir == Path(output_dir.anchor)
        or output_dir in archive_path.parents
    ):
        raise SystemExit(f"refusing unsafe output directory: {output_dir}")
    if output_dir.exists():
        shutil.rmtree(output_dir)
    output_dir.mkdir(parents=True)

    rows = []
    with zipfile.ZipFile(archive_path) as archive:
        for dataset in DATASETS:
            original, written = extract_member(
                archive, dataset, output_dir / dataset, args.limit
            )
            rows.append(
                {
                    "dataset": dataset,
                    "original_values": original,
                    "written_values": written,
                    "truncated": str(original > args.limit).lower(),
                }
            )
            print(f"{dataset}: {written}/{original}")

    with (output_dir / "manifest.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.DictWriter(
            out,
            fieldnames=("dataset", "original_values", "written_values", "truncated"),
            lineterminator="\n",
        )
        writer.writeheader()
        writer.writerows(rows)

    print(f"wrote datasets to {output_dir}")


if __name__ == "__main__":
    main()
