#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from extract_utils.fixups_blob import (
    blob_fixup,
    blob_fixups_user_type,
)
from extract_utils.fixups_lib import (
    lib_fixups,
    lib_fixups_user_type,
)
from extract_utils.main import (
    ExtractUtils,
    ExtractUtilsModule,
)

namespace_imports = [
    'device/realme/doki',
    'hardware/mediatek',
    'hardware/mediatek/libmtkperf_client',
    'hardware/mediatek/libion_mtk',
]


def lib_fixup_vendor_suffix(lib: str, partition: str, *args, **kwargs):
    return f'{lib}_{partition}' if partition == 'vendor' else None


lib_fixups: lib_fixups_user_type = {
    **lib_fixups,
    (
        'libtflite_mtk',
        'libneuron_graph_delegate.mtk',
        'vendor.mediatek.hardware.apuware.apusys@2.0',
        'vendor.mediatek.hardware.apuware.apusys@2.1',
        'vendor.mediatek.hardware.apuware.hmp@1.0',
        'vendor.mediatek.hardware.apuware.utils@2.0',
        'vendor.mediatek.hardware.videotelephony@1.0',
    ): lib_fixup_vendor_suffix,
}

blob_fixups: blob_fixups_user_type = {
    (
        'vendor/bin/hw/android.hardware.gnss-service.mediatek',
        'vendor/lib64/hw/android.hardware.gnss-impl-mediatek.so',
    ): blob_fixup()
        .replace_needed('android.hardware.gnss-V1-ndk_platform.so', 'android.hardware.gnss-V1-ndk.so'),
    'vendor/lib64/hw/mt6789/android.hardware.camera.provider@2.6-impl-mediatek.so': blob_fixup()
        # On doki the GKI test alone truncates four devices to two. Keep
        # the separate GSI check and the original physical/logical mapping.
        .sig_replace('60 07 00 36 A8 00 00 90 08 D5 41 F9 08 01 40 B9 1F 15 00 71',
                     '3B 00 00 14')
        .replace_needed('libhidlbase.so', 'libhidlbase-v32.so')
        .replace_needed('libbinder.so', 'libbinder-v32.so')
        .replace_needed('libutils.so', 'libutils-v32.so')
        .add_needed('libcamera_metadata_shim.so'),
    (
        'vendor/lib64/hw/mt6789/vendor.mediatek.hardware.camera.isphal@1.0-impl.so',
        'vendor/lib64/hw/mt6789/vendor.mediatek.hardware.camera.isphal@1.1-impl.so',
        'vendor/lib64/mt6789/libmtkcam_stdutils.so',
        'vendor/bin/hw/mt6789/camerahalserver',
        'odm/bin/hw/vendor.oplus.hardware.biometrics.fingerprint@2.1-service',
    ): blob_fixup()
        .replace_needed('libhidlbase.so', 'libhidlbase-v32.so')
        .replace_needed('libbinder.so', 'libbinder-v32.so')
        .replace_needed('libutils.so', 'libutils-v32.so'),
    (
        'vendor/lib64/mt6789/libcam.utils.sensorprovider.so',
        'vendor/lib64/liboplus_mtkcam_lightsensorprovider.so',
    ): blob_fixup()
        .replace_needed('libsensorndkbridge.so', 'android.hardware.sensors@1.0-convert-shared.so'),
    'vendor/lib64/hw/audio.primary.mediatek.so': blob_fixup()
        .replace_needed('libalsautils.so', 'libalsautils-v32.so')
        .replace_needed('libtinyxml2.so', 'libtinyxml2-v34.so')
        .binary_regex_replace(b'A2dpsuspendonly', b'A2dpSuspended\x00\x00')
        .binary_regex_replace(b'BTAudiosuspend', b'A2dpSuspended\x00'),
    'vendor/lib64/hw/sensors.mediatek.V2.0.so': blob_fixup()
        .replace_needed('libstagefright_foundation.so', 'libstagefright_foundation-v33.so'),
    'vendor/bin/hw/android.hardware.security.keymint-service.trustonic': blob_fixup()
        .replace_needed('android.hardware.security.keymint-V1-ndk_platform.so', 'android.hardware.security.keymint-V1-ndk.so')
        .replace_needed('android.hardware.security.secureclock-V1-ndk_platform.so', 'android.hardware.security.secureclock-V1-ndk.so')
        .replace_needed('android.hardware.security.sharedsecret-V1-ndk_platform.so', 'android.hardware.security.sharedsecret-V1-ndk.so')
        .add_needed('android.hardware.security.rkp-V3-ndk.so'),
    'vendor/etc/init/android.hardware.neuralnetworks-shim-service-mtk.rc': blob_fixup()
        .regex_replace('start', 'enable'),
    'vendor/etc/vintf/manifest/android.hardware.neuralnetworks-shim-service-mtk.xml': blob_fixup()
        .regex_replace(r'\s*<fqname>IDevice/mtk-gpu_shim</fqname>\n', '\n'),
    (
        'vendor/lib64/libspeech_enh_lib.so',
        'vendor/lib64/libalsautils-v32.so',
        'vendor/lib64/hw/sound_trigger.primary.mt6789.so',
        'vendor/lib64/libnir_neon_driver_ndk.mtk.vndk.so',
    ): blob_fixup()
        .fix_soname(),
    'vendor/lib64/libmnl_mtk.so': blob_fixup()
        .fix_soname()
        .add_needed('libcutils.so'),
    'vendor/bin/mnld': blob_fixup()
        .replace_needed('libmnl.so', 'libmnl_mtk.so')
        .replace_needed('libsensorndkbridge.so', 'android.hardware.sensors@1.0-convert-shared.so'),
    (
        'vendor/lib64/libnvram.so',
        'vendor/lib64/libsysenv.so',
        'vendor/lib64/libtflite_mtk.so',
    ): blob_fixup()
        .add_needed('libbase_shim.so'),
    (
        'vendor/lib64/mt6789/lib3a.flash.so',
        'vendor/lib64/mt6789/lib3a.ae.stat.so',
        'vendor/lib64/mt6789/lib3a.sensors.flicker.so',
        'vendor/lib64/mt6789/lib3a.sensors.color.so',
        'vendor/lib64/mt6789/libaaa_ltm.so',
    ): blob_fixup()
        .add_needed('liblog.so'),
    'vendor/bin/hw/mtkfusionrild': blob_fixup()
        .add_needed('libutils-v32.so'),
    'vendor/lib64/librt_extamp_intf.so': blob_fixup()
        .replace_needed('libtinyxml2.so', 'libtinyxml2-v34.so'),
    'vendor/lib64/libmidasserviceintf_aidl.so': blob_fixup()
        .replace_needed('android.frameworks.stats-V1-ndk_platform.so', 'android.frameworks.stats-V1-ndk.so'),
    'odm/lib64/libOGLManager.so': blob_fixup()
        .clear_symbol_version('AHardwareBuffer_allocate')
        .clear_symbol_version('AHardwareBuffer_describe')
        .clear_symbol_version('AHardwareBuffer_lock')
        .clear_symbol_version('AHardwareBuffer_release')
        .clear_symbol_version('AHardwareBuffer_unlock'),
    'system_ext/lib64/libarmnn_ndk.mtk.so': blob_fixup()
        .add_needed('liblog.so'),
    'vendor/lib64/vendor.mediatek.hardware.mtkradioex@3.0-rmx.so': blob_fixup()
        .fix_soname(),
    'vendor/lib64/librilfusion.so': blob_fixup()
        .replace_needed('vendor.mediatek.hardware.mtkradioex@3.0.so', 'vendor.mediatek.hardware.mtkradioex@3.0-rmx.so'),
    'vendor/lib64/libmtkrilutils.so': blob_fixup()
        # Return 0 from isWifiApnExplicitlyConfigured() so
        # RmcDcCommonReqHandler::adjustBearerBitmask() grants IWLAN
        # (0x7fffffff) to Wi-Fi-capable APN types (IMS/MMS/XCAP/emergency)
        # with bearer_bitmask=0 while keeping default internet WWAN-only.
        .sig_replace(
            'E0 03 1F 2A C0 03 5F D6 20 00 80 52 C0 03 5F D6 20 00 80 52 C0 03 5F D6 20 00 80 52 C0 03 5F D6 E0 03 1F 2A C0 03 5F D6',
            'E0 03 1F 2A C0 03 5F D6 20 00 80 52 C0 03 5F D6 E0 03 1F 2A',
        ),
    'vendor/lib64/libmtk-ril.so': blob_fixup()
        # Modem emits "+EIREG=<reg_state>,...,<rat>,..." with '=' instead of ':'.
        # Call RfxAtLine::atTokEqual() instead of atTokStart() in
        # RmcImsControlUrcHandler::handleImsEiregInfo() so ImsService receives
        # +EIREG rat=1 (IWLAN/Wi-Fi) and reports VoWiFi registration properly.
        .sig_replace(
            '42 4C 03 94 A8 C3 5D B8 08 0E F8 37 A1 93 00 D1',
            'EA 6E 03 94',
        ),
    'vendor/lib64/hw/mt6789/mapper.mediatek.so': blob_fixup()
        # Silence GrallocMapperV5::getMetadata() ANDROID_LOG_ERROR spam
        # ("Failed to get metadata. Mapper error: 7") on every frame when
        # SurfaceFlinger queries unsupported metadata types, while still
        # returning the original AIMapper_Error code.
        .sig_replace(
            '44 72 00 94 BF 1A 00 71 C2 01 00 54 1F 20 03 D5',
            '1F 20 03 D5',
        ),
    'vendor/lib64/libudf.so': blob_fixup()
        # Android 17 QPR2 const-qualified unwindstack::Elf::GetRelPc().
        .add_needed('libunwindstack_shim.so'),
}  # fmt: skip

module = ExtractUtilsModule(
    'doki',
    'realme',
    blob_fixups=blob_fixups,
    lib_fixups=lib_fixups,
    namespace_imports=namespace_imports,
)

if __name__ == '__main__':
    utils = ExtractUtils.device(module)
    utils.run()
