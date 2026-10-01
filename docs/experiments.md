# DIAL Experiment Guide

## Dataset policy

Overall and BatchSize dataset lists are maintained in
`config/overall_datasets.inc` and `config/batch_datasets.inc`. Each line contains
one quoted CSV filename followed by a comma. C++ benchmarks include these files
directly, and Python scripts load them through `scripts/experiment_spec.py`.

- Overall: 28 Crush datasets, each truncated to `min(source_count, 1_000_000)`.
- BatchSize: 24 datasets, truncated to a multiple of 8192, with at least two
  complete blocks (`--min-blocks 2`).
- Manifests written next to the outputs record source/output counts.

```bash
python3 scripts/prepare_overall_1m_datasets.py \
  --archive /path/to/Crush数据集.zip
python3 scripts/prepare_batch_datasets.py
```

Defaults write to `data_set/` and `cut_data_set/`.

## Experiment matrix

| Experiment | Entry point | Coverage | Primary outputs |
| --- | --- | --- | --- |
| Overall | `scripts/run_experiments.sh --filter Perf.Overall` | 28 datasets; DIAL and baselines | `overall_{cr,ct,dt}_table.csv` |
| Overall32 | `scripts/run_experiments.sh --filter Perf.Overall32` | 17 Float32 datasets; DIAL32 and 32-bit baselines | `overall_32_{cr,ct,dt}_table.csv` |
| BatchSize | `scripts/run_experiments.sh --filter Perf.BatchSize` | 24 datasets; batch sizes 128…8192 | `batch_size_{cr,ct,dt}_table.csv` |
| DIAL ablation | `scripts/run_dial_ablation.sh` | DIAL, FixedBW, FullSearch, SampleOnly | `dial_ablation_results.csv`, `dial_ablation_summary.csv` |
| DIAL sample-size | `scripts/run_dial_sample_size.sh` | Fixed 1024-value chunks; sample sizes 32…1024 | `dial_sample_size_{results,summary,dataset_summary}.csv` |
| DIAL32 sample-size | `build/DIAL32SampleSizeProgram` | Float32; fixed 1024-value chunks; sample sizes 32…1024 | `dial32_sample_size_{results,summary,dataset_summary}.csv` |

For DIAL, BatchSize is the compressor/decompressor chunk size. The scale-track
sample size is `max(1, batch_size / 16)` (1024 → 64). The sample-size experiment
fixes the chunk size at 1024 and varies only the sample size.

`Perf.Alpha`, `Perf.Ablation`, and `Perf.OffsetTest` are legacy compile-time
experiments. Enable their switches in `Perf_expr_config.hpp`, rebuild, and run
with `scripts/run_experiments.sh --filter <filter>`.

## Standard runners

```bash
scripts/run_experiments.sh --filter Perf.Overall
scripts/run_experiments.sh --filter Perf.Overall32
scripts/run_experiments.sh --filter Perf.BatchSize
scripts/run_dial_ablation.sh
scripts/run_dial_sample_size.sh
build/DIAL32SampleSizeProgram --data-dir data_set
```

Override data paths with `--data-dir` / `--cut-data-dir`, or
`DIAL_DATASET_DIR` / `DIAL_CUT_DATASET_DIR`.

## Result contract

Default output directories use `results/<experiment>/<YYYYmmdd_HHMMSS>/`.
Successful script-based runs contain CSV outputs, `logs/`, and
`provenance.json`. Direct program runs only write their documented CSV files.
