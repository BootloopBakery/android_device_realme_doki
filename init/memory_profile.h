// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stdint.h>

namespace doki {

struct HeapProfile {
    const char* start_size;
    const char* target_utilization;
    const char* max_free;
};

// Mirrors the heap and USAP settings from frameworks/native/build/
// phone-xhdpi-{4096,6144}-dalvik-heap.mk. sysinfo excludes reserved memory.
// Use midpoints between capacities and leave the 8 GiB build defaults intact.
inline constexpr HeapProfile kFourGiB{"12m", "0.6", "16m"};
inline constexpr HeapProfile kSixGiB{"16m", "0.5", "32m"};

constexpr const HeapProfile* selectHeapProfile(uint64_t bytes) {
    constexpr uint64_t GiB = 1ULL << 30;
    if (bytes < 2 * GiB || bytes >= 7 * GiB) return nullptr;
    return bytes < 5 * GiB ? &kFourGiB : &kSixGiB;
}

}  // namespace doki
