#pragma once
#include "C_SensorContract.h"

namespace focuslink {

// Single writer, any number of cursors. Caller synchronizes access.
template<size_t N>
class EcgHistory {
  static_assert(N && (N & (N - 1)) == 0, "Use a power of two for sequence wrap");
  EcgSample ring_[N];
  uint32_t latest_ = 0;
  size_t count_ = 0;
 public:
  void append(EcgSample point) {
    point.sequence = ++latest_;
    ring_[latest_ % N] = point;
    if (count_ < N) ++count_;
  }
  size_t read(uint32_t &cursor, EcgSample *out, size_t capacity) const {
    if (!out || !capacity || !count_) return 0;
    uint32_t pending = latest_ - cursor;
    const bool lost = pending > count_;
    if (lost) pending = count_;
    cursor = latest_ - pending;
    const size_t n = pending > capacity ? capacity : pending;
    for (size_t i = 0; i < n; ++i) out[i] = ring_[(++cursor) % N];
    if (lost && n) out[0].gap = true;
    return n;
  }
};
}  // namespace focuslink
