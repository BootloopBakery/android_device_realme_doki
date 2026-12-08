/*
 * SPDX-FileCopyrightText: 2026 BootloopBakery
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/light/BnLights.h>

#include <cstdint>
#include <mutex>
#include <vector>

namespace aidl::android::hardware::light {

class Lights final : public BnLights {
  public:
    Lights();

    ndk::ScopedAStatus setLightState(int32_t id, const HwLightState& state) override;
    ndk::ScopedAStatus getLights(std::vector<HwLight>* types) override;

  private:
    static uint32_t readMaxBrightness();
    static uint32_t argbToLuma(uint32_t color);
    uint32_t mapBrightness(uint32_t luma) const;

    const uint32_t max_brightness_;
    std::mutex lock_;
};

}  // namespace aidl::android::hardware::light
