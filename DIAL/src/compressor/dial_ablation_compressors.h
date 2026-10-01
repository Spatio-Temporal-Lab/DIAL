#ifndef DIAL_ABLATION_COMPRESSORS_H_
#define DIAL_ABLATION_COMPRESSORS_H_

#include <cstddef>
#include <memory>
#include <vector>

#include "compressor/dial_compressor.h"
#include "utils/array.h"

class DIALFixedBWCompressor final {
 public:
  explicit DIALFixedBWCompressor(size_t capacity_hint = 0);
  ~DIALFixedBWCompressor();
  DIALFixedBWCompressor(DIALFixedBWCompressor&&) noexcept;
  DIALFixedBWCompressor& operator=(DIALFixedBWCompressor&&) noexcept;
  DIALFixedBWCompressor(const DIALFixedBWCompressor&) = delete;
  DIALFixedBWCompressor& operator=(const DIALFixedBWCompressor&) = delete;

  void Compress(const std::vector<double>& data);
  Array<uint8_t> GetCompressedBytes() const;
  int GetCompressedSizeBits() const;
  const std::vector<DIALCompressor::ChunkDiagnostics>&
  GetChunkDiagnostics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

class DIALFullSearchCompressor final {
 public:
  explicit DIALFullSearchCompressor(size_t capacity_hint = 0);
  ~DIALFullSearchCompressor();
  DIALFullSearchCompressor(DIALFullSearchCompressor&&) noexcept;
  DIALFullSearchCompressor& operator=(DIALFullSearchCompressor&&) noexcept;
  DIALFullSearchCompressor(const DIALFullSearchCompressor&) = delete;
  DIALFullSearchCompressor& operator=(const DIALFullSearchCompressor&) =
      delete;

  void Compress(const std::vector<double>& data);
  Array<uint8_t> GetCompressedBytes() const;
  int GetCompressedSizeBits() const;
  const std::vector<DIALCompressor::ChunkDiagnostics>&
  GetChunkDiagnostics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

class DIALSampleOnlyCompressor final {
 public:
  explicit DIALSampleOnlyCompressor(size_t capacity_hint = 0);
  ~DIALSampleOnlyCompressor();
  DIALSampleOnlyCompressor(DIALSampleOnlyCompressor&&) noexcept;
  DIALSampleOnlyCompressor& operator=(DIALSampleOnlyCompressor&&) noexcept;
  DIALSampleOnlyCompressor(const DIALSampleOnlyCompressor&) = delete;
  DIALSampleOnlyCompressor& operator=(const DIALSampleOnlyCompressor&) =
      delete;

  void Compress(const std::vector<double>& data);
  Array<uint8_t> GetCompressedBytes() const;
  int GetCompressedSizeBits() const;
  const std::vector<DIALCompressor::ChunkDiagnostics>&
  GetChunkDiagnostics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

#endif  // DIAL_ABLATION_COMPRESSORS_H_
