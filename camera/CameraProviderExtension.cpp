/*
 * Copyright (C) 2026 The LibreMobileOS Foundation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "CameraProviderExtension.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <unistd.h>

static constexpr char kTorchBrightnessPath[] =
        "/sys/devices/platform/soc/11017000.i2c/i2c-5/5-0063/leds/flashlight/brightness";

constexpr int32_t kTorchDefaultStrengthLevel = 3;
constexpr int32_t kTorchMaxStrengthLevel = 6;
constexpr int32_t kMaxBrightness = 255;

template <typename T>
static bool writeValue(const char* path, const T& value) {
    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }

    file << value << '\n';
    file.close();
    return file.good();
}

template <typename T>
static bool readValue(const char* path, T* out) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    T value;
    file >> value;
    if (file.fail()) {
        return false;
    }

    *out = value;
    return true;
}

bool supportsTorchStrengthControlExt() {
    return access(kTorchBrightnessPath, R_OK | W_OK) == 0;
}

int32_t getTorchDefaultStrengthLevelExt() {
    return supportsTorchStrengthControlExt() ? kTorchDefaultStrengthLevel : 1;
}

int32_t getTorchMaxStrengthLevelExt() {
    return supportsTorchStrengthControlExt() ? kTorchMaxStrengthLevel : 1;
}

int32_t getTorchStrengthLevelExt() {
    int32_t brightness;
    if (!readValue(kTorchBrightnessPath, &brightness) || brightness <= 0 ||
        brightness > kMaxBrightness) {
        return getTorchDefaultStrengthLevelExt();
    }

    // Mirror aw36518_led_set() for nonzero LED class brightness values.
    return std::max<int32_t>(1, brightness * kTorchMaxStrengthLevel / kMaxBrightness);
}

void setTorchStrengthLevelExt(int32_t torchStrength, bool enabled) {
    if (!supportsTorchStrengthControlExt() ||
        (enabled && (torchStrength < 1 || torchStrength > kTorchMaxStrengthLevel))) {
        return;
    }

    // Round up to undo the driver's integer division. Zero turns the LED off.
    const int32_t hardwareStrength = enabled
            ? (torchStrength * kMaxBrightness + kTorchMaxStrengthLevel - 1) / kTorchMaxStrengthLevel
            : 0;
    if (!writeValue(kTorchBrightnessPath, hardwareStrength)) {
        fprintf(stderr, "Failed to write AW36518 torch brightness\n");
    }
}

std::vector<std::pair<std::string, uint8_t>> getCaptureRequestU8OverridesExt(
        const std::string&, const std::string&) {
    return {};
}
