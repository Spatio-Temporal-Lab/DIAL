#!/usr/bin/env python3
"""Generate BatchSize inputs truncated to a multiple of block_size."""

from __future__ import annotations

import argparse
import csv
from pathlib import Path
import shutil

from experiment_spec import BATCH_DATASETS

PROJECT_ROOT = Path(__file__).resolve().parents[1]


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--input-dir",
        type=Path,
        default=PROJECT_ROOT / "data_set",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=PROJECT_ROOT / "cut_data_set",
    )
    parser.add_argument("--block-size", type=int, default=8192)
    parser.add_argument(
        "--min-blocks",
        type=int,
        default=2,
        help="Fail if a dataset has fewer complete blocks after truncation.",
    )
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    if args.block_size <= 0:
        raise SystemExit("--block-size must be positive")
    if args.min_blocks <= 0:
        raise SystemExit("--min-blocks must be positive")
    input_dir = args.input_dir.expanduser().resolve()
    output_dir = args.output_dir.expanduser().resolve()
    if (
        output_dir == PROJECT_ROOT
        or output_dir == Path(output_dir.anchor)
        or output_dir == input_dir
        or output_dir in input_dir.parents
    ):
        raise SystemExit(f"refusing unsafe output directory: {output_dir}")
    if output_dir.exists():
        shutil.rmtree(output_dir)
    output_dir.mkdir(parents=True)

    rows = []
    for name in BATCH_DATASETS:
        source_path = input_dir / name
        values = []
        with source_path.open(encoding="utf-8") as source:
            for line in source:
                token = line.strip()
                if not token:
                    continue
                float(token)
                values.append(token)
        retained = len(values) // args.block_size * args.block_size
        blocks = retained // args.block_size
        if blocks < args.min_blocks:
            raise SystemExit(
                f"{name}: need at least {args.min_blocks} blocks of "
                f"{args.block_size}, got {blocks} after truncation "
                f"({len(values)} source values)"
            )
        with (output_dir / name).open("w", encoding="utf-8", newline="\n") as output:
            for token in values[:retained]:
                output.write(token + "\n")
        rows.append(
            {
                "dataset": name,
                "original_values": len(values),
                "retained_values": retained,
                "dropped_values": len(values) - retained,
                "blocks": blocks,
            }
        )
        print(f"{name}: {retained}/{len(values)}")

    with (output_dir / "manifest.csv").open("w", encoding="utf-8", newline="") as out:
        writer = csv.DictWriter(
            out,
            fieldnames=(
                "dataset",
                "original_values",
                "retained_values",
                "dropped_values",
                "blocks",
            ),
            lineterminator="\n",
        )
        writer.writeheader()
        writer.writerows(rows)

    print(f"wrote {len(BATCH_DATASETS)} datasets to {output_dir}")


if __name__ == "__main__":
    main()
