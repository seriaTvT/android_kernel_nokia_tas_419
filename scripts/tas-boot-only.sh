#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Package the direct-B TAS image for a phone already using the 118J layout.
set -euo pipefail
umask 077
tree=$(realpath -e "${1:?device/nokia/TAS/development}")
out=$(realpath -e "${2:?output containing kernel/out}")
export KERNEL_HEADERS=$(realpath -e "$(dirname "$0")/..")
export TAS_FCM7="$out/kernel" TAS_THERMAL=1 TAS_THERMAL_118J=1
export TAS_STAGED="$out/direct/stage"
: "${TAS_PREPARED:?}" "${TAS_ANDROID_PRODUCT:?}" "${TAS_HELPERS:?}" "${TAS_RECOVERY_BOOT:?}"
mkdir "$out/direct"
mkdir "$TAS_STAGED"
(
    cd "$TAS_FCM7"
    cp out/arch/arm64/boot/Image.gz Image-camera.gz
    llvm-strip --strip-debug -o wlan.ko out/drivers/staging/qcacld-3.0/wlan.ko
    python3 "$tree/direct/verify.py"
    sha256sum Image-camera.gz wlan.ko out/.config >kernel.sha256
)
python3 "$tree/prepare/dtbs.py" rom "$TAS_PREPARED/stock-kernel" "$KERNEL_HEADERS" \
    "$TAS_FCM7/Image-camera.gz" "$TAS_STAGED/rom-dtbs"
python3 "$tree/prepare/overlay.py" "$TAS_PREPARED" "$TAS_ANDROID_PRODUCT" \
    "$TAS_HELPERS" "$TAS_FCM7" "$TAS_STAGED"

# The vendor init script loads /vendor/etc/tas-wlan.ko. Use the matching,
# already labelled module in ram0 without replacing the vendor partition.
cd "$TAS_STAGED"
image=tas-probe-policy.ext4
rc=overlay/vndk-init/init.rc
test "$(grep -cx 'on early-init' "$rc")" = 1
sed -i '/^on early-init$/a\    mount none /tmp/vendor-etc/tas-wlan.ko /vendor/etc/tas-wlan.ko bind' "$rc"
debugfs -w -f - "$image" <<CMDS
rm /vndk-init/init.rc
write $rc /vndk-init/init.rc
sif /vndk-init/init.rc mode 0100644
ea_set /vndk-init/init.rc security.selinux u:object_r:system_file:s0
CMDS
debugfs -R 'cat /vndk-init/init.rc' "$image" | cmp - "$rc"
debugfs -R 'ea_get /vndk-init/init.rc security.selinux' "$image" | grep -F 'u:object_r:system_file:s0'
debugfs -R 'cat /vendor-etc/tas-wlan.ko' "$image" | cmp - "$TAS_FCM7/wlan.ko"
e2fsck -fn "$image"
cd "$out/direct"
python3 "$tree/direct/boot.py"
sha256sum boot_b.img >images.sha256
