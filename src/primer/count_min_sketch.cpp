//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// count_min_sketch.cpp
//
// Identification: src/primer/count_min_sketch.cpp
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#include "primer/count_min_sketch.h"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace bustub {

/**
 * Constructor for the count-min sketch.
 *
 * @param width The width of the sketch matrix.
 * @param depth The depth of the sketch matrix.
 * @throws std::invalid_argument if width or depth are zero.
 */
template <typename KeyType>
CountMinSketch<KeyType>::CountMinSketch(uint32_t width, uint32_t depth) : width_(width), depth_(depth) {
  /** @TODO(student) Implement this function! */

  /** @fall2025 PLEASE DO NOT MODIFY THE FOLLOWING */
  // Initialize seeded hash functions
  if (depth == 0 || width == 0) {
    throw std::invalid_argument("Width and Depth must be greater than 0");
  }
  depth_ = depth;
  width_ = width;
  hash_functions_.reserve(depth_);
  for (size_t i = 0; i < depth_; i++) {
    hash_functions_.push_back(this->HashFunction(i));
  }
  matrix_.resize(depth_, width_);
}

template <typename KeyType>
CountMinSketch<KeyType>::CountMinSketch(CountMinSketch &&other) noexcept : width_(other.width_), depth_(other.depth_) {
  /** @TODO(student) Implement this function! */
  matrix_ = std::move(other.matrix_);
  hash_functions_ = std::move(other.hash_functions_);
  width_ = other.width_;
  depth_ = other.depth_;
}

template <typename KeyType>
auto CountMinSketch<KeyType>::operator=(CountMinSketch &&other) noexcept -> CountMinSketch & {
  /** @TODO(student) Implement this function! */
  if (this != &other) {
    width_ = other.width_;
    depth_ = other.depth_;
    matrix_ = std::move(other.matrix_);
    hash_functions_ = std::move(other.hash_functions_);
  }

  return *this;
}

template <typename KeyType>
void CountMinSketch<KeyType>::Insert(const KeyType &item) {
  /** @TODO(student) Implement this function! */

  for (unsigned i = 0; i < depth_; i++) {
    auto hash = hash_functions_[i](item);
    auto index = hash % width_;
    matrix_.Get(i, index).fetch_add(1);
  }
}

template <typename KeyType>
auto CountMinSketch<KeyType>::Merge(const CountMinSketch<KeyType> &other) -> void {
  if (width_ != other.width_ || depth_ != other.depth_) {
    throw std::invalid_argument("Incompatible CountMinSketch dimensions for merge.");
  }
  /** @TODO(student) Implement this function! */
  for (unsigned i = 0; i < depth_; i++) {
    for (unsigned j = 0; j < width_; j++) {
      matrix_.Get(i, j).fetch_add(other.matrix_.GetConst(i, j).load());
    }
  }
}

template <typename KeyType>
auto CountMinSketch<KeyType>::Count(const KeyType &item) const -> uint32_t {
  auto min_val = UINT32_MAX;

  for (unsigned i = 0; i < depth_; i++) {
    auto hash = hash_functions_[i](item);
    auto index = hash % width_;
    auto val = matrix_.GetConst(i, index).load();
    min_val = std::min(min_val, val);
  }

  return min_val;
}

template <typename KeyType>
void CountMinSketch<KeyType>::Clear() {
  /** @TODO(student) Implement this function! */
  matrix_.clear();
  matrix_.resize(depth_, width_);
}

template <typename KeyType>
auto CountMinSketch<KeyType>::TopK(uint16_t k, const std::vector<KeyType> &candidates)
    -> std::vector<std::pair<KeyType, uint32_t>> {
  /** @TODO(student) Implement this function! */

  std::vector<std::pair<KeyType, uint32_t>> freqs;
  for (unsigned i = 0; i < candidates.size(); i++) {
    freqs.push_back({candidates[i], Count(candidates[i])});
  }
  sort(freqs.begin(), freqs.end(), [](const auto &a, const auto &b) { return a.second > b.second; });
  std::vector<std::pair<KeyType, uint32_t>> top_k_freqs;
  for (unsigned i = 0; i < std::min(freqs.size(), static_cast<unsigned long>(k)); i++) {
    top_k_freqs.push_back(freqs[i]);
  }
  return top_k_freqs;
}

// Explicit instantiations for all types used in tests
template class CountMinSketch<std::string>;
template class CountMinSketch<int64_t>;  // For int64_t tests
template class CountMinSketch<int>;      // This covers both int and int32_t
}  // namespace bustub
