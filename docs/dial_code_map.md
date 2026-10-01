# DIAL Code Map

This note maps the current implementation to the method-section vocabulary.

## Core Pipeline

| Method concept | Code location |
| --- | --- |
| Input batching and dataset traversal | `Perf_file_utils.cc`, `Perf_test.cc` |
| DIAL compression entry point | `DIAL/src/compressor/dial_compressor.cc`, `DIALCompressor::Compress` |
| Configurable internal chunking | `DIAL/src/compressor/dial_compressor.cc`, `DIALCompressorCore` constructor |
| Decimal alignment and scale selection | `DIAL/src/compressor/dial_compressor.cc`, decimal-path logic in `Compress` |
| Exception separation | `DIAL/src/compressor/dial_compressor.cc`, exception sequence construction |
| P-Delta and ZigZag residual coding | `DIAL/src/compressor/dial_compressor.cc`, `EncodeIntegerSequence` |
| Dynamic bit-width bucket rule | `DIAL/src/compressor/dial_compressor.cc`, `DynamicBitWidthRule` and DP helper calls |
| Macro/rule inheritance across chunks | `DIAL/src/compressor/dial_compressor.h`, cache fields; `dial_compressor.cc`, inheritance checks |
| Fallback literal path | `DIAL/src/compressor/dial_compressor.cc`, float64-bit fallback route |
| DIAL decompression entry point | `DIAL/src/decompressor/dial_decompressor.cc`, `DIALDecompressor::Decompress` |
| Float32 codec | `dial_compressor_32.cc`, `dial_decompressor_32.cc` |
| Stream header | `DIAL/src/utils/dial_bits.h`, `kStream*` constants |
| Bit-level IO | `DIAL/src/utils/dial_bits.h` |

## Evaluation Layer

| Concern | Code location |
| --- | --- |
| Enabled method registry | `Perf_method_registry.hpp` |
| Overall/32-bit/batch/alpha/ablation experiment loops | `Perf_test.cc` |
| Per-baseline timing and compressed-size measurement | `Perf_lossless.cc`, `Perf*` wrappers |
| Reported method name for DIAL | `Perf_expr_config.hpp`, `kMethodDIAL` |
| CSV export | `Perf_lossless.cc`, `Gen*Table*` functions |
| One-command experiment execution | `scripts/run_experiments.sh` |
