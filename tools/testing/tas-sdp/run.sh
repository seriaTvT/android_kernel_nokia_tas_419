#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Host test of the actual SDP callbacks with simulated charger inputs.
set -eu
cd "$(dirname "$0")"
source_file=../../../drivers/power/supply/qcom/smb-lib.c
tmp=$(mktemp -d)
trap 'rm -f "$tmp/sdp-current.inc" "$tmp/sdp-check.inc" "$tmp/test"; rmdir "$tmp"' EXIT
sed -n '/^int smblib_set_prop_sdp_current_max(/,/^}/p' "$source_file" >"$tmp/sdp-current.inc"
sed -n '/^static void tas_check_sdp(/,/^}/p' "$source_file" >"$tmp/sdp-check.inc"
"${HOSTCC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$tmp" test.c -o "$tmp/test"
"$tmp/test"
