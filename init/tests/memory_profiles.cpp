// SPDX-License-Identifier: Apache-2.0
// Host test for the production hook. Link with -Wl,--wrap=sysinfo.
#include <sys/sysinfo.h>

#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <string>

void vendor_load_properties();

using Properties = std::map<std::string, std::string>;
static Properties writes;
static uint64_t bytes;
static unsigned int unit;
static bool fail;

extern "C" int __wrap_sysinfo(struct sysinfo* info) {
    if (fail) return -1;
    info->mem_unit = unit;
    info->totalram = bytes / unit;
    return 0;
}

namespace android::init {
uint32_t InitPropertySet(const std::string& name, const std::string& value) {
    assert(writes.emplace(name, value).second);
    return 0;
}
}  // namespace android::init

static void check(uint64_t total, const Properties& expected, unsigned int memUnit = 1) {
    writes.clear();
    bytes = total;
    unit = memUnit;
    vendor_load_properties();
    assert(writes == expected);
}

int main() {
    constexpr uint64_t GiB = 1ULL << 30;
    const Properties small = {{"dalvik.vm.heapstartsize", "12m"},
                              {"dalvik.vm.heapmaxfree", "16m"},
                              {"dalvik.vm.heaptargetutilization", "0.6"},
                              {"dalvik.vm.usap_pool_size_max", "2"}};
    const Properties medium = {{"dalvik.vm.heapstartsize", "16m"},
                               {"dalvik.vm.heapmaxfree", "32m"},
                               {"dalvik.vm.heaptargetutilization", "0.5"},
                               {"dalvik.vm.usap_pool_size_max", "2"}};

    check(0, {});
    check(1 * GiB, {});
    check(4 * GiB, small);
    check(5 * GiB - 1, small);
    check(5 * GiB, medium);
    check(6 * GiB, medium);
    check(7 * GiB - 1, medium);
    check(7 * GiB, {});
    check(8 * GiB, {});
    check(7840796ULL * 1024, {});  // 8 GiB RMX3630 with reserved memory
    for (unsigned int memUnit : {1U, 4096U}) {
        check((4 * GiB) - (768ULL << 20), small, memUnit);
        check((6 * GiB) - (768ULL << 20), medium, memUnit);
        check((8 * GiB) - (768ULL << 20), {}, memUnit);
    }
    fail = true;
    check(4 * GiB, {});
    std::cout << "RAM profile checks passed\n";
}
