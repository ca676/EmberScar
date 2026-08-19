// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// A tiny sorted-vector map. Chosen over std::map/unordered_map because the
// tables it holds are small, built once at start-up and then only read:
// a contiguous array beats node-based containers on cache locality.

#pragma once

#include "core/compiler.h"
#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

template <typename V> struct FlatMap {
  typedef std::pair<std::string, V> Entry;
  std::vector<Entry> items;

  static bool KeyLess(const Entry &e, std::string_view k) {
    return std::string_view(e.first) < k;
  }
  FORCEINLINE const V *Find(std::string_view k) const {
    typename std::vector<Entry>::const_iterator it =
        std::lower_bound(items.begin(), items.end(), k, KeyLess);
    return (it != items.end() && std::string_view(it->first) == k) ? &it->second
                                                                   : nullptr;
  }
  V &operator[](const std::string &k) {
    typename std::vector<Entry>::iterator it =
        std::lower_bound(items.begin(), items.end(), k, KeyLess);
    if (it != items.end() && it->first == k)
      return it->second;
    return items.insert(it, Entry(k, V()))->second;
  }
  size_t size() const { return items.size(); }
};
