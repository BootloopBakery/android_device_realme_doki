/*
 * SPDX-FileCopyrightText: 2026 BootloopBakery
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.lights-service.doki"

#include "Lights.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

#include <algorithm>
#include <string>

namespace aidl::android::hardware::light {
namespace {

constexpr const char* kBrightnessPath = "/sys/class/leds/lcd-backlight/brightness";
constexpr const char* kMaxBrightnessPath = "/sys/class/leds/lcd-backlight/max_brightness";

// Samsung AMS643AG01 exposes 0..4095 via leds-mtk:
//   0         : panel off
//   1         : reserved for AOD ignore in panel_oplus2269c_ams643ag01
//   2..3      : below panel emission threshold (physically black)
//   4..2047   : normal SDR brightness range (normal_max_brightness=2047)
//   2048..3726: clamped to 2047 by panel driver
//   3727..4095: hardware HBM mode (0x53 0xE0)
//
// DisplayDeviceConfig sets highBrightnessMode.transitionPoint to 218/254
// (~0.8582677), which BrightnessSynchronizer maps to luma 219:
//   luma 0        -> DBV 0          (panel off)
//   luma 1..219   -> DBV 4..2047    (normal SDR)
//   luma 220..255 -> DBV 3727..4095 (hardware HBM)
constexpr uint32_t kNormalMinBrightness = 4;
constexpr uint32_t kNormalMaxBrightness = 2047;
constexpr uint32_t kHbmMinBrightness = 3727;
constexpr uint32_t kHbmMaxBrightness = 4095;
constexpr uint32_t kNormalMaxLuma = 219;
constexpr uint32_t kHbmMinLuma = kNormalMaxLuma + 1;
constexpr uint32_t kMaxLuma = 255;
constexpr int32_t kBacklightId = static_cast<int32_t>(LightType::BACKLIGHT);

}  // namespace

Lights::Lights() : max_brightness_(readMaxBrightness()) {
    LOG(INFO) << "Initialized doki backlight HAL (SDR " << kNormalMinBrightness << ".."
              << std::min(max_brightness_, kNormalMaxBrightness) << ", max " << max_brightness_
              << ")";
}

uint32_t Lights::readMaxBrightness() {
    std::string raw;
    if (!::android::base::ReadFileToString(kMaxBrightnessPath, &raw, true)) {
        PLOG(WARNING) << "Unable to read " << kMaxBrightnessPath << "; defaulting to "
                      << kHbmMaxBrightness;
        return kHbmMaxBrightness;
    }

    const std::string trimmed = ::android::base::Trim(raw);
    uint32_t parsed = 0;
    if (!::android::base::ParseUint(trimmed, &parsed)) {
        LOG(WARNING) << "Invalid max_brightness value '" << trimmed << "'; defaulting to "
                     << kHbmMaxBrightness;
        return kHbmMaxBrightness;
    }

    return std::clamp(parsed, kNormalMinBrightness, kHbmMaxBrightness);
}

uint32_t Lights::argbToLuma(uint32_t color) {
    const uint32_t alpha = (color >> 24) & 0xffu;
    if (alpha == 0) {
        return 0;
    }

    const uint32_t r = (((color >> 16) & 0xffu) * alpha) / 0xffu;
    const uint32_t g = (((color >> 8) & 0xffu) * alpha) / 0xffu;
    const uint32_t b = ((color & 0xffu) * alpha) / 0xffu;

    // BT.601 integer luminance: (77*R + 150*G + 29*B) / 256.
    return (77u * r + 150u * g + 29u * b) >> 8;
}

uint32_t Lights::mapBrightness(uint32_t luma) const {
    if (luma == 0) {
        return 0;
    }

    const uint32_t sdr_max = std::min(max_brightness_, kNormalMaxBrightness);
    if (luma <= kNormalMaxLuma) {
        const uint32_t span = sdr_max - kNormalMinBrightness;
        return ((luma - 1u) * span) / (kNormalMaxLuma - 1u) + kNormalMinBrightness;
    }

    if (max_brightness_ < kHbmMinBrightness) {
        return sdr_max;
    }

    const uint32_t hbm_max = std::min(max_brightness_, kHbmMaxBrightness);
    const uint32_t hbm_span = hbm_max - kHbmMinBrightness;
    return ((luma - kHbmMinLuma) * hbm_span) / (kMaxLuma - kHbmMinLuma) + kHbmMinBrightness;
}

ndk::ScopedAStatus Lights::setLightState(int32_t id, const HwLightState& state) {
    if (id != kBacklightId) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }

    const uint32_t luma = argbToLuma(static_cast<uint32_t>(state.color));
    const uint32_t level = mapBrightness(luma);

    std::lock_guard<std::mutex> guard(lock_);
    if (!::android::base::WriteStringToFile(std::to_string(level), kBrightnessPath, true)) {
        PLOG(ERROR) << "Failed to write backlight level " << level << " to " << kBrightnessPath;
        return ndk::ScopedAStatus::fromStatus(STATUS_FAILED_TRANSACTION);
    }

    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus Lights::getLights(std::vector<HwLight>* types) {
    if (types == nullptr) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }

    types->clear();
    HwLight backlight{};
    backlight.id = kBacklightId;
    backlight.ordinal = 0;
    backlight.type = LightType::BACKLIGHT;
    types->push_back(backlight);
    return ndk::ScopedAStatus::ok();
}

}  // namespace aidl::android::hardware::light
