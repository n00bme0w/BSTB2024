//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// count_min_sketch.h
//
// Identification: src/include/primer/count_min_sketch.h
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "common/util/hash_util.h"

namespace bustub {

template <typename KeyType>
class CountMinSketch {
 public:
  /** @brief Constructs a count-min sketch with specified dimensions
   * @param width Number of buckets
   * @param depth Number of hash functions
   */
  explicit CountMinSketch(uint32_t width, uint32_t depth);

  CountMinSketch() = delete;                                            // Default constructor deleted
  CountMinSketch(const CountMinSketch &) = delete;                      // Copy constructor deleted
  auto operator=(const CountMinSketch &) -> CountMinSketch & = delete;  // Copy assignment deleted

  CountMinSketch(CountMinSketch &&other) noexcept;                      // Move constructor
  auto operator=(CountMinSketch &&other) noexcept -> CountMinSketch &;  // Move assignment

  /**
   * @brief Inserts an item into the count-min sketch
   *
   * @param item The item to increment the count for
   * @note Updates the min-heap at the same time
   */
  void Insert(const KeyType &item);

  /**
   * @brief Gets the estimated count of an item
   *
   * @param item The item to look up
   * @return The estimated count
   */
  auto Count(const KeyType &item) const -> uint32_t;

  /**
   * @brief Resets the sketch to initial empty state
   *
   * @note Clears the sketch matrix, item set, and top-k min-heap
   */
  void Clear();

  /**
   * @brief Merges the current CountMinSketch with another, updating the current sketch
   * with combined data from both sketches.
   *
   * @param other The other CountMinSketch to merge with.
   * @throws std::invalid_argument if the sketches' dimensions are incompatible.
   */
  void Merge(const CountMinSketch<KeyType> &other);

  /**
   * @brief Gets the top k items based on estimated counts from a list of candidates.
   *
   * @param k Number of top items to return (will be capped at initial k)
   * @param candidates List of candidate items to consider for top k
   * @return Vector of (item, count) pairs in descending count order
   */
  auto TopK(uint16_t k, const std::vector<KeyType> &candidates) -> std::vector<std::pair<KeyType, uint32_t>>;

 private:
  /** Dimensions of the count-min sketch matrix */
  uint32_t width_;  // Number of buckets for each hash function
  uint32_t depth_;  // Number of independent hash functions
  /** Pre-computed hash functions for each row */
  std::vector<std::function<size_t(const KeyType &)>> hash_functions_;

  /** @fall2025 PLEASE DO NOT MODIFY THE FOLLOWING */
  constexpr static size_t SEED_BASE = 15445;

  /**
   * @brief Seeded hash function generator
   *
   * @param seed Used for creating independent hash functions
   * @return A function that maps items to column indices
   */
  inline auto HashFunction(size_t seed) -> std::function<size_t(const KeyType &)> {
    return [seed, this](const KeyType &item) -> size_t {
      auto h1 = std::hash<KeyType>{}(item);
      auto h2 = bustub::HashUtil::CombineHashes(seed, SEED_BASE);
      return bustub::HashUtil::CombineHashes(h1, h2) % width_;
    };
  }

  /** @todo (student) can add their data structures that support count-min sketch operations */

  struct alignas(64) AlignedIntAtomic {
    std::atomic<uint32_t> value{0};
    AlignedIntAtomic() : value(0) {}
    AlignedIntAtomic(const AlignedIntAtomic &&other) { value.store(other.value.load()); }
    auto operator=(const AlignedIntAtomic &&other) -> AlignedIntAtomic & {
      if (this != &other) {
        value.store(other.value.load());
      }
      return *this;
    }
    AlignedIntAtomic(const AlignedIntAtomic &other) { value.store(other.value.load()); }
    auto operator=(const AlignedIntAtomic &other) -> AlignedIntAtomic & {
      if (this != &other) {
        value.store(other.value.load());
      }
      return *this;
    }
  };

  class ConcurrencyVector {
    std::vector<AlignedIntAtomic> data_;
    int width_;
    int height_;

   public:
    ConcurrencyVector() {
      width_ = 0;
      height_ = 0;
    }
    ConcurrencyVector(int depth, int width) : data_(depth * width) {
      width_ = width;
      height_ = depth;
    }
    auto Get(int row, int col) -> std::atomic<uint32_t> & {
      if (row < 0 || row >= height_ || col < 0 || col >= width_) {
        throw std::out_of_range("ConcurrencyVector index out of range");
      }

      return data_[row * width_ + col].value;
    }
    auto GetConst(int row, int col) const -> const std::atomic<uint32_t> & {
      if (row < 0 || row >= height_ || col < 0 || col >= width_) {
        throw std::out_of_range("ConcurrencyVector index out of range");
      }

      return data_[row * width_ + col].value;
    }
    ConcurrencyVector(const ConcurrencyVector &&other) {
      data_ = std::move(other.data_);
      width_ = other.width_;
      height_ = other.height_;
    }
    auto operator=(const ConcurrencyVector &&other) -> ConcurrencyVector & {
      if (this != &other) {
        data_ = std::move(other.data_);
        width_ = other.width_;
        height_ = other.height_;
      }
      return *this;
    }
    void clear() {
      for (auto &elem : data_) {
        elem.value.store(0);
      }
    }
    void resize(int depth, int width) {
      data_.resize(depth * width, AlignedIntAtomic());
      width_ = width;
      height_ = depth;
    }
  };
  ConcurrencyVector matrix_;
};

}  // namespace bustub
