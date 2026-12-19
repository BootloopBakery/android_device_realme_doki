#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -r "$tmp"' EXIT
mkdir "$tmp/android-base"
# Replace only the Android logging macros for a Linux host build.
cat > "$tmp/android-base/logging.h" <<'HEADER'
#include <iostream>
#define LOG(level) std::cerr << "\n"
#define PLOG(level) LOG(level)
HEADER
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$tmp" \
    ../init_doki.cpp memory_profiles.cpp -Wl,--wrap=sysinfo -o "$tmp/profiles"
"$tmp/profiles"
