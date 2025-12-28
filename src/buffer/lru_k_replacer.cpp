//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// lru_k_replacer.cpp
//
// Identification: src/buffer/lru_k_replacer.cpp
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#include "buffer/lru_k_replacer.h"
#include <exception>
#include <limits>
#include <mutex>
#include <queue>
#include "buffer/arc_replacer.h"
#include "common/config.h"

namespace bustub {

/**
 *
 * TODO(P1): Add implementation
 *
 * @brief a new LRUKReplacer.
 * @param num_frames the maximum number of frames the LRUReplacer will be required to store
 */
LRUKReplacer::LRUKReplacer(size_t num_frames, size_t k) : replacer_size_(num_frames), k_(k) {}

/**
 * TODO(P1): Add implementation
 *
 * @brief Find the frame with largest backward k-distance and evict that frame. Only frames
 * that are marked as 'evictable' are candidates for eviction.
 *
 * A frame with less than k historical references is given +inf as its backward k-distance.
 * If multiple frames have inf backward k-distance, then evict frame whose oldest timestamp
 * is furthest in the past.
 *
 * Successful eviction of a frame should decrement the size of replacer and remove the frame's
 * access history.
 *
 * @return the frame ID if a frame is successfully evicted, or `std::nullopt` if no frames can be evicted.
 */
auto LRUKReplacer::Evict() -> std::optional<frame_id_t> {
  auto cmp = [](const std::tuple<frame_id_t, size_t, size_t> &i, const std::tuple<frame_id_t, size_t, size_t> &j) {
    if (std::get<2>(i) == std::numeric_limits<size_t>::max() && std::get<2>(j) == std::numeric_limits<size_t>::max()) {
      if (std::get<1>(i) >= std::get<1>(j)) {
        return false;
      }
      return true;
    }
    if (std::get<2>(i) != std::numeric_limits<size_t>::max() && std::get<2>(j) == std::numeric_limits<size_t>::max()) {
      return false;
    }
    if (std::get<2>(i) == std::numeric_limits<size_t>::max() && std::get<2>(j) != std::numeric_limits<size_t>::max()) {
      return true;
    }
    if (std::get<2>(i) != std::numeric_limits<size_t>::max() && std::get<2>(j) != std::numeric_limits<size_t>::max()) {
      if (std::get<2>(i) >= std::get<2>(j)) {
        return true;
      }
      return false;
    }
    return false;
  };
  std::priority_queue<std::tuple<frame_id_t, size_t, size_t>, std::vector<std::tuple<frame_id_t, size_t, size_t>>,
                      decltype(cmp)>
      pq(cmp);
  std::lock_guard<std::mutex> lock(latch_);
  for (auto &item : node_store_) {
    if (item.second.is_evictable_) {
      if (item.second.k_ < k_) {
        size_t num = 0;
        if (item.second.history_.begin() != item.second.history_.end()) {
          num = *item.second.history_.begin();
        }
        pq.push({item.first, std::numeric_limits<size_t>::max(), num});
      } else {
        auto begin = item.second.history_.begin();
        auto tmp = item.second.history_.begin();
        for (size_t i = 1; i < k_; i++) {
          tmp++;
        }
        auto num = *begin - *tmp;
        pq.push({item.first, num, std::numeric_limits<size_t>::max()});
      }
    }
  }

  if (!pq.empty()) {
    auto target = std::get<0>(pq.top());
    node_store_.erase(target);
    curr_size_--;
    return target;
  }
  return std::nullopt;
}

/**
 * TODO(P1): Add implementation
 *
 * @brief Record the event that the given frame id is accessed at current timestamp.
 * Create a new entry for access history if frame id has not been seen before.
 *
 * If frame id is invalid (ie. larger than replacer_size_), throw an exception. You can
 * also use BUSTUB_ASSERT to abort the process if frame id is invalid.
 *
 * @param frame_id id of frame that received a new access.
 * @param access_type type of access that was received. This parameter is only needed for
 * leaderboard tests.
 */
void LRUKReplacer::RecordAccess(frame_id_t frame_id, AccessType access_type) {
  std::lock_guard<std::mutex> lock(latch_);
  switch (access_type) {
    case AccessType::Index:
      break;
    case AccessType::Lookup:
      break;
    case AccessType::Scan:
      break;
    case AccessType::Unknown:
      break;
  }
  if (node_store_.find(frame_id) == node_store_.end()) {
    auto node = LRUKNode();
    node.fid_ = frame_id;
    node.history_.push_front(current_timestamp_);
    node.is_evictable_ = true;
    node.k_ = 1;
    node_store_.insert({frame_id, node});
    curr_size_++;
  } else {
    node_store_[frame_id].k_++;
    node_store_[frame_id].history_.push_front(current_timestamp_);
  }
  current_timestamp_++;
}

/**
 * TODO(P1): Add implementation
 *
 * @brief Toggle whether a frame is evictable or non-evictable. This function also
 * controls replacer's size. Note that size is equal to number of evictable entries.
 *
 * If a frame was previously evictable and is to be set to non-evictable, then size should
 * decrement. If a frame was previously non-evictable and is to be set to evictable,
 * then size should increment.
 *
 * If frame id is invalid, throw an exception or abort the process.
 *
 * For other scenarios, this function should terminate without modifying anything.
 *
 * @param frame_id id of frame whose 'evictable' status will be modified
 * @param set_evictable whether the given frame is evictable or not
 */
void LRUKReplacer::SetEvictable(frame_id_t frame_id, bool set_evictable) {
  if (node_store_[frame_id].is_evictable_ == set_evictable) {
    return;
  }
  std::lock_guard<std::mutex> lock(latch_);
  if (node_store_[frame_id].is_evictable_ == false) {
    curr_size_++;
    node_store_[frame_id].is_evictable_ = set_evictable;
  } else {
    curr_size_--;
    node_store_[frame_id].is_evictable_ = set_evictable;
  }
}

/**
 * TODO(P1): Add implementation
 *
 * @brief Remove an evictable frame from replacer, along with its access history.
 * This function should also decrement replacer's size if removal is successful.
 *
 * Note that this is different from evicting a frame, which always remove the frame
 * with largest backward k-distance. This function removes specified frame id,
 * no matter what its backward k-distance is.
 *
 * If Remove is called on a non-evictable frame, throw an exception or abort the
 * process.
 *
 * If specified frame is not found, directly return from this function.
 *
 * @param frame_id id of frame to be removed
 */
void LRUKReplacer::Remove(frame_id_t frame_id) {
  std::lock_guard<std::mutex> lock(latch_);
  if (node_store_.find(frame_id) == node_store_.end()) {
    return;
  }
  if (!node_store_[frame_id].is_evictable_) {
    throw std::exception();
  }
  node_store_.erase(frame_id);
  curr_size_--;
}

/**
 * TODO(P1): Add implementation
 *
 * @brief Return replacer's size, which tracks the number of evictable frames.
 *
 * @return size_t
 */
auto LRUKReplacer::Size() -> size_t { return curr_size_; }

}  // namespace bustub
