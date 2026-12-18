#pragma once

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

class SoundWakeDetector {
 public:
  void configure(bool enabled, float threshold_dbfs) {
    const float amplitude = 32768.0f * std::pow(10.0f, threshold_dbfs / 20.0f);
    this->threshold_squared_.store(static_cast<uint32_t>(amplitude * amplitude), std::memory_order_relaxed);
    this->enabled_.store(enabled, std::memory_order_relaxed);
  }

  void process(const uint8_t *data, size_t size) {
    if (!this->enabled_.load(std::memory_order_relaxed) || size < 2)
      return;

    uint64_t sum = 0;
    const size_t count = size / 2;
    for (size_t i = 0; i < count; ++i) {
      const uint16_t raw = static_cast<uint16_t>(data[2 * i]) |
                           (static_cast<uint16_t>(data[2 * i + 1]) << 8);
      const int32_t sample = raw < 0x8000 ? raw : static_cast<int32_t>(raw) - 0x10000;
      sum += static_cast<uint32_t>(sample * sample);
    }
    if (sum / count >= this->threshold_squared_.load(std::memory_order_relaxed))
      this->detected_.store(true, std::memory_order_relaxed);
  }

  bool take_detection() { return this->detected_.exchange(false, std::memory_order_relaxed); }

 private:
  std::atomic<bool> enabled_{false};
  std::atomic<bool> detected_{false};
  std::atomic<uint32_t> threshold_squared_{0};
};

inline SoundWakeDetector sound_wake_detector;
