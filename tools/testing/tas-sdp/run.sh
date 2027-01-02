#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Host test of the actual SDP callbacks with simulated charger inputs.
set -eu
cd "$(dirname "$0")"
source_file=../../../drivers/power/supply/qcom/smb-lib.c
tmp=$(mktemp -d)
trap 'rm -f "$tmp"/*.inc "$tmp/test"; rmdir "$tmp"' EXIT
sed -n '/^int smblib_set_prop_sdp_current_max(/,/^}/p' "$source_file" >"$tmp/sdp-current.inc"
sed -n '/^static void tas_check_sdp(/,/^}/p' "$source_file" >"$tmp/sdp-check.inc"
"${HOSTCC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$tmp" test.c -o "$tmp/test"
"$tmp/test"

smb2=../../../drivers/power/supply/qcom/qpnp-smb2.c
sed -n '/^static bool smb2_is_pc_port(/,/^}/p' "$smb2" >"$tmp/route.inc"
extract_online() {
    sed -n "/^static int $1(/,/^}/p" "$smb2" |
        sed -n '/case POWER_SUPPLY_PROP_ONLINE:/,/break;/p' >"$tmp/$2.inc"
    test -s "$tmp/$2.inc"
}
extract_online smb2_usb_get_prop usb
extract_online smb2_usb_port_get_prop pc
for define in -DCONFIG_FIH_TAISHAN -UCONFIG_FIH_TAISHAN; do
    "${HOSTCC:-cc}" -std=c11 -Wall -Wextra -Werror "$define" -I"$tmp" supply.c -o "$tmp/test"
    "$tmp/test"
done
