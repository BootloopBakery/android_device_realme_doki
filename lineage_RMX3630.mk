#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Inherit from device makefile.
$(call inherit-product, device/realme/RMX3630/device.mk)

# Set device flags before inheriting the common phone configuration.
TARGET_DISABLE_EPPE := true
TARGET_FACE_UNLOCK_SUPPORTED := true

$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

BOARD_VENDOR := realme
PRODUCT_NAME := lineage_RMX3630
PRODUCT_DEVICE := RMX3630
PRODUCT_MANUFACTURER := realme
PRODUCT_BRAND := realme
PRODUCT_MODEL := RMX3630

PRODUCT_GMS_CLIENTID_BASE := android-oppo

PRODUCT_BUILD_PROP_OVERRIDES += \
    DeviceName=RE8DDCL1 \
    DeviceProduct=RMX3630RU \
    BuildDesc="RMX3630RU-user 14 UKQ1.230924.001 S.215cf3d_11fb5 release-keys" \
    BuildFingerprint=realme/RMX3630RU/RE8DDCL1:14/UKQ1.230924.001/S.215cf3d_11fb5:user/release-keys
