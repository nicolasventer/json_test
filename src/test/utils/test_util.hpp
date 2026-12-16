#pragma once

#include <gtest/gtest.h>

#include <bitset>
#include <string>
#include <vector>

template <class Container, class... Preds>
bool VectorContains(size_t& out_index, const Container& actual, Preds... preds) {
  std::vector<char> used(actual.size(), 0);
  size_t index = 0;
  bool ok = true;
  auto take = [&](auto pred) {
    if (!ok) return;
    for (size_t i = 0; i < actual.size(); ++i) {
      if (used[i] == 0 && pred(actual[i])) {
        used[i] = 1;
        ++index;
        return;
      }
    }
    out_index = index;
    ok = false;
  };
  (take(preds), ...);
  return ok;
}

template <class Container, class... Preds>
bool VectorContainsNone(const Container& actual, Preds... preds) {
  bool found = false;
  auto matches = [&](auto pred) {
    for (const auto& item : actual) {
      if (pred(item)) {
        return true;
      }
    }
    return false;
  };
  ((found = found || matches(preds)), ...);
  return !found;
}

template <class Container, class... Preds>
bool VectorEquals(const Container& actual, Preds... preds) {
  if (actual.size() != sizeof...(preds)) return false;
  bool ok = true;
  size_t index = 0;
  auto check = [&](auto pred) {
    if (!pred(actual[index])) ok = false;
    ++index;
  };
  (check(preds), ...);
  return ok;
}

namespace utils::test {

// data is an integer or a bit string. The leftmost character is the high bit.
template <class Data>
uint64_t from_can(const Data& data, size_t start_bit, double resolution = 1, double offset = 0) {
  const auto raw = std::bitset<64>(data).to_ullong();
  const auto scaled = static_cast<uint64_t>(static_cast<double>(raw) * resolution + offset);
  return scaled << start_bit;
}

// Reads bit_count bits at start_bit, applies the same scale, and shifts them back.
inline uint64_t masked_from_can(uint64_t word, size_t start_bit, size_t bit_count, double resolution = 1, double offset = 0) {
  const uint64_t mask = bit_count >= 64 ? ~uint64_t{0} : (uint64_t{1} << bit_count) - 1;
  const uint64_t raw = (word >> start_bit) & mask;
  const auto scaled = static_cast<uint64_t>(static_cast<double>(raw) * resolution + offset);
  return scaled << start_bit;
}

}  // namespace utils::test

#define EXPECT_CONTAINS(...)                                                                 \
  do {                                                                                       \
    size_t missing_index = 0;                                                                \
    EXPECT_TRUE(VectorContains(missing_index, __VA_ARGS__))                                  \
        << "l'élément d'index " << missing_index << " n'est pas contenu";                    \
  } while (0)
#define EXPECT_NOT_CONTAINS(...) EXPECT_TRUE(VectorContainsNone(__VA_ARGS__))
#define EXPECT_LIST_NE(...) EXPECT_FALSE(VectorEquals(__VA_ARGS__))
