# DIAL

DIAL is a lossless compressor for floating-point time-series data.

This repository contains:

- Float64 and Float32 DIAL compressors and decompressors
- Baseline codecs used for comparison
- Unit tests and benchmark programs
- Dataset preparation and experiment scripts

## Requirements

Ubuntu 22.04, a C++17 compiler, CMake, and the packages used by the baseline
implementations.

```bash
sudo apt-get update
sudo apt-get install -y build-essential clang cmake pkg-config liblzma-dev python3 git
```

## Build

```bash
./build.sh
```

The enabled codecs and benchmark targets are configured in `CMakeLists.txt`
and `Perf_expr_config.hpp`.

## Tests

```bash
./build/dial_test
./build/dial32_test
```

## Experiments

Run the commands below from the repository root. Prepare the datasets before
running the benchmark scripts. See
[`docs/experiments.md`](docs/experiments.md) for the experiment matrix and
output files.

The `data_set/` directory is reserved for experiment inputs and currently
contains only a placeholder. The 28 dataset CSV files are pending and must be
added before running the experiments.

The dataset archive is not included. It must contain the 28 CSV files listed in
[`config/overall_datasets.inc`](config/overall_datasets.inc), directly at the
ZIP root. C++ benchmarks and Python scripts share this list; BatchSize uses
[`config/batch_datasets.inc`](config/batch_datasets.inc).

The preparation scripts write to `data_set/` and `cut_data_set/` by default.
The Overall script keeps up to 1,000,000 values per dataset; the BatchSize script
keeps complete 8192-value blocks, with at least two blocks per dataset.

```bash
python3 scripts/prepare_overall_1m_datasets.py --archive /path/to/data.zip
python3 scripts/prepare_batch_datasets.py
```

Both scripts write a `manifest.csv` alongside their outputs.

```bash
mkdir -p dataset_metadata
mv data_set/manifest.csv dataset_metadata/overall_manifest.csv

./scripts/run_experiments.sh --filter Perf.Overall
./scripts/run_experiments.sh --filter Perf.Overall32
./scripts/run_dial_ablation.sh
```

For custom preparation paths, use `--output-dir` with either Python script and
`--input-dir` with `prepare_batch_datasets.py`.

For `run_experiments.sh`, set input paths with `--data-dir` and `--cut-data-dir`,
or `DIAL_DATASET_DIR` and `DIAL_CUT_DATASET_DIR`. Use `--result-dir` to set the
output directory for the shell runners; otherwise, results go to
`results/<experiment>/<timestamp>/`. `run_experiments.sh` overwrites a preset
`DIAL_EXPORT_DIR`; use that variable when invoking `PerformanceProgram` directly.

```bash
./scripts/run_experiments.sh --filter Perf.Overall --result-dir results/overall
```

The Float32 sample-size experiment needs a separate build step after `./build.sh`:

```bash
cmake --build build --target DIAL32SampleSizeProgram -j2
./build/DIAL32SampleSizeProgram --data-dir data_set
```

### Camel and DeXOR

Camel and DeXOR are optional Java baselines for `Perf.Overall`. Their jars are
not stored in this repository. Build Camel from the
[Camel repository](https://github.com/yoyo185644/camel) and DeXOR from the
[DeXOR repository](https://github.com/SuDIS-ZJU/DeXOR).

The Camel jar must include its runtime dependencies. Pass the JDK and jar paths
to the runner. The `--require-camel` and `--require-dexor` flags make missing
Java tools or jars an error; without them, unavailable baselines are skipped.

```bash
./scripts/run_experiments.sh --filter Perf.Overall \
  --require-camel --require-dexor \
  --camel-java /path/to/java \
  --camel-javac /path/to/javac \
  --camel-jar /path/to/camel.jar \
  --dexor-java /path/to/java \
  --dexor-javac /path/to/javac \
  --dexor-jar /path/to/OL-TSC-1.0-jar-with-dependencies.jar
```

Both baselines use the same Overall input directory as the C++ benchmarks
(`data_set/` by default, or `--data-dir`).

Camel follows its official Double test: each stream is split into complete
1000-value blocks, a shorter tail is ignored, and decoded values are checked
with Java numeric inequality (`original != decoded`). Compression ratio is the
compressed bit count divided by the 64-bit input size. Compression and
decompression times are average microseconds per 1000-value block. The current
Camel wrapper includes the value comparison loop in its decompression time.

DeXOR runs the official `TestBuilder` with `DOUBLE`, `DeXOR`, an empty
configuration, and one continuous stream per dataset. The input adapter only
adds the `timestamp,value` layout required by `TableStreamer`; the value text is
unchanged. Its official decoder check obtains `place` from `Double.toString`,
uses `10^-place` as the tolerance, and reports a mismatch when the absolute
difference reaches that tolerance while `place < 13`. Results that fail this
check are written as `N/A`. Compression ratio is the official average bits per
value divided by 64. The official compression and decompression speeds are
converted to microseconds per 1000 values for the Overall time tables.

The merged time tables retain the Java entries per 1000 values and the C++
entries per 1024 values with the default configuration. To express the C++
entries per 1000 values, multiply them by `1000 / 1024`. This only converts the
units; it does not align block sizes or remove Camel's validation time.

OpenJDK 17 is tested. On another machine, install a JDK and pass that machine's
`java`, `javac`, Camel jar, and DeXOR jar paths.

## Clean generated files

```bash
./scripts/clean_generated.sh
```

Use `--build` to remove local CMake build directories as well.

## Layout

- `DIAL/src/`: DIAL compression and decompression code
- `Perf_*.cc` and `Perf_*.hpp`: benchmark harness
- `baselines/`: comparison codecs
- `data_set/`: reserved input dataset directory (data pending)
- `scripts/`: dataset and experiment scripts
- `tools/`: benchmark and diagnostic programs
- `unit_test/`: unit tests
- `docs/`: experiment notes and code map
