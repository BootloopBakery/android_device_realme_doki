//
// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
//
// Compatibility shim for doki's stock Android 12 libdip_postproc.so against
// newer Android 16/17 MT6789 libdpframework.so which removed
// DpIspStream::setCmdPriority(int).
//

extern "C" int _ZN11DpIspStream14setCmdPriorityEi(void* /*this*/, int /*priority*/) {
    return 0;
}
