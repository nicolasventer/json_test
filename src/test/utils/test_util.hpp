#pragma once

#include <gtest/gtest.h>

#include <bitset>
#include <cmath>
#include <cstdint>
#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>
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

// Integer CAN word. Prints as decimal and binary: 9 - 1001.
struct CanWord {
  uint64_t value{};

  constexpr operator uint64_t() const { return value; }

  friend CanWord operator-(CanWord a, CanWord b) { return CanWord{a.value - b.value}; }

  friend std::ostream& operator<<(std::ostream& os, CanWord w) {
    os << w.value << " - ";
    if (w.value == 0) {
      os << '0';
      return os;
    }
    char bits[64];
    int n = 0;
    for (uint64_t v = w.value; v != 0; v >>= 1) bits[n++] = static_cast<char>('0' + (v & 1));
    while (n > 0) os << bits[--n];
    return os;
  }
};

// (raw - offset) / resolution. The same formula for a bit string and a number.
inline double can_scale(double raw, double resolution, double offset) {
  return (raw - offset) / resolution;
}

// Bit string. The leftmost character is the high bit.
// Defaults 1 and 0 leave the integer unchanged. Any other scale rounds into the word.
inline CanWord from_can(std::string_view bits, size_t start_bit, double resolution = 1, double offset = 0) {
  const uint64_t raw = std::bitset<64>(std::string(bits)).to_ullong();
  if (resolution == 1 && offset == 0) return CanWord{raw << start_bit};
  return CanWord{static_cast<uint64_t>(std::llround(can_scale(static_cast<double>(raw), resolution, offset))) << start_bit};
}

// Unscaled integer. The start bit stays an integer, so from_can(11, 4) does not pick the double overload.
template <class Int, class Start, std::enable_if_t<std::is_integral_v<Int> && std::is_integral_v<Start>, int> = 0>
CanWord from_can(Int value, Start start_bit) {
  return CanWord{static_cast<uint64_t>(value) << static_cast<size_t>(start_bit)};
}

// Number. No cast and no shift: the caller knows whether the result is stored or compared.
inline double from_can(double value, double resolution, double offset = 0) {
  return can_scale(value, resolution, offset);
}

// Reads bit_count bits at start_bit and shifts them back. No scale.
inline CanWord masked_from_can(uint64_t word, size_t start_bit, size_t bit_count) {
  const uint64_t mask = bit_count >= 64 ? ~uint64_t{0} : (uint64_t{1} << bit_count) - 1;
  return CanWord{((word >> start_bit) & mask) << start_bit};
}

// Same window, for a bit string that carries a scale. Rounds into the word.
inline CanWord masked_from_can(uint64_t word, size_t start_bit, size_t bit_count, double resolution, double offset = 0) {
  const uint64_t mask = bit_count >= 64 ? ~uint64_t{0} : (uint64_t{1} << bit_count) - 1;
  const uint64_t raw = (word >> start_bit) & mask;
  if (resolution == 1 && offset == 0) return CanWord{raw << start_bit};
  return CanWord{static_cast<uint64_t>(std::llround(can_scale(static_cast<double>(raw), resolution, offset))) << start_bit};
}

// Same window, for a number. The result stays floating and is not shifted.
template <class T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
T masked_from_can(uint64_t word, size_t start_bit, size_t bit_count, double resolution, double offset = 0) {
  const uint64_t mask = bit_count >= 64 ? ~uint64_t{0} : (uint64_t{1} << bit_count) - 1;
  const double raw = static_cast<double>((word >> start_bit) & mask);
  return static_cast<T>(can_scale(raw, resolution, offset));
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
