// SPDX-License-Identifier: Apache-2.0

#include <sys/sysinfo.h>

#include <string>

#include <android-base/logging.h>

#include "memory_profile.h"

// init calls vendor_load_properties before the property service socket exists.
// This branch defines the synchronous setter in system/core/init/property_service.cpp.
namespace android::init {
uint32_t InitPropertySet(const std::string& name, const std::string& value);
}

void vendor_load_properties() {
    struct sysinfo info {};
    if (sysinfo(&info) != 0) {
        PLOG(WARNING) << "doki: cannot determine RAM, keeping build defaults";
        return;
    }
    const uint64_t ram = static_cast<uint64_t>(info.totalram) * info.mem_unit;
    const auto* profile = doki::selectHeapProfile(ram);
    LOG(INFO) << "doki: " << (ram >> 20) << " MiB usable RAM, ART heap start "
              << (profile ? profile->start_size : "from build defaults");
    if (!profile) return;

    // Keep the 256m growth limit and 512m large heap on every variant.
    using android::init::InitPropertySet;
    InitPropertySet("dalvik.vm.heapstartsize", profile->start_size);
    InitPropertySet("dalvik.vm.heaptargetutilization", profile->target_utilization);
    InitPropertySet("dalvik.vm.heapmaxfree", profile->max_free);
    InitPropertySet("dalvik.vm.usap_pool_size_max", "2");
}
