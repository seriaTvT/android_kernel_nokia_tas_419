#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
set -euo pipefail
cd "$(dirname "$(realpath "$0")")/.."
variant=${1:-no-root}
out=$(realpath -m "${2:?specify a separate output directory}")
case "$variant" in
    no-root|bakasu|bakasu-droidspaces) ;;
    *) echo 'Expected no-root, bakasu or bakasu-droidspaces' >&2; exit 2 ;;
esac
mkdir -p "$out"
args=(O="$out" ARCH=arm64 LOCALVERSION= LLVM=1 LLVM_IAS=1
    CROSS_COMPILE=aarch64-linux-gnu- CROSS_COMPILE_COMPAT=arm-linux-gnueabi-
    CLANG_TRIPLE=aarch64-linux-gnu- CC=clang LD=ld.lld HOSTCC=clang HOSTCXX=clang++
    DTC_FLAGS=-@)
if [[ -f /usr/include/openssl-3/openssl/ssl.h ]]; then
    args+=(HOSTCFLAGS=-I/usr/include/openssl-3 CRYPTO_CFLAGS=-I/usr/include/openssl-3
           CRYPTO_LIBS=/usr/lib/libcrypto.so.3)
fi
kbuild() { make -j"${TAS_KERNEL_JOBS:-$(nproc)}" "${args[@]}" "$@"; }
fragments=()
revision=none
if [[ $variant != no-root ]]; then
    url=https://github.com/Baka-SU/BakaSU.git
    src=.tas-bakasu
    if [[ ! -e $src ]]; then
        git clone --branch main --single-branch "$url" "$src"
    else
        [[ -d $src/.git && $(git -C "$src" remote get-url origin) == "$url" ]]
        [[ -z $(git -C "$src" status --porcelain) ]] || {
            echo "Refusing to update modified $src" >&2; exit 1;
        }
        git -C "$src" fetch --tags origin +refs/heads/main:refs/remotes/origin/main
    fi
    [[ $(git -C "$src" rev-parse --is-shallow-repository) == false ]]
    git -C "$src" checkout --detach origin/main
    revision=$(git -C "$src" rev-parse HEAD)
    echo "BakaSU main: $revision"
    if [[ ! -L drivers/kernelsu ]]; then ln -sT "../$src/kernel" drivers/kernelsu; fi
    [[ $(readlink drivers/kernelsu) == "../$src/kernel" ]]
    # mainmenu must remain the first statement of the top-level Kconfig.
    cat Kconfig drivers/Kconfig.tas-root >"$out/Kconfig.tas-root"
    fragments+=(arch/arm64/configs/tas_bakasu.config)
    if [[ $variant == bakasu-droidspaces ]]; then
        fragments+=(arch/arm64/configs/tas_droidspaces.config)
    fi
fi
kbuild tas_defconfig
if (( ${#fragments[@]} )); then
    args+=(KBUILD_KCONFIG="$out/Kconfig.tas-root")
    bash scripts/kconfig/merge_config.sh -m -O "$out" "$out/.config" "${fragments[@]}"
    kbuild olddefconfig
    for fragment in "${fragments[@]}"; do
        while read -r setting; do
            grep -Fxq "$setting" "$out/.config" || { echo "Missing: $setting" >&2; exit 1; }
        done < "$fragment"
    done
elif grep -Eq '^CONFIG_KSU(=|_)' "$out/.config"; then
    echo 'Unexpected KSU setting in no-root build' >&2; exit 1
fi
if [[ $variant != bakasu-droidspaces ]] && grep -Eq '^CONFIG_(TAS_DROIDSPACES|PID_NS|SYSVIPC)=y' "$out/.config"; then
    echo 'Unexpected container configuration' >&2; exit 1
fi
grep -Fxq CONFIG_CFI_CLANG=y "$out/.config"
grep -Fxq '# CONFIG_CFI_PERMISSIVE is not set' "$out/.config"
[[ ${TAS_CHECK_ONLY:-0} != 1 ]] || exit 0
kbuild Image.gz
if grep -Eq " [Tt] kernelsu_init(_early)?$" "$out/System.map"; then
    [[ $variant != no-root ]] || { echo "Unexpected BakaSU in no-root image" >&2; exit 1; }
elif [[ $variant != no-root ]]; then
    echo "Missing BakaSU init symbol" >&2; exit 1
fi
kbuild CONFIG_QCA_CLD_WLAN=m drivers/staging/qcacld-3.0/wlan.ko
dist="$out/dist"
mkdir -p "$dist"
cp "$out/arch/arm64/boot/Image.gz" "$out/Module.symvers" "$out/System.map" "$dist/"
cp "$out/.config" "$dist/tas.config"
llvm-strip --strip-debug -o "$dist/wlan.ko" "$out/drivers/staging/qcacld-3.0/wlan.ko"
[[ $(modinfo -F vermagic "$dist/wlan.ko" | cut -d' ' -f1) == "$(cat "$out/include/config/kernel.release")" ]]
modprobe --dump-modversions "$dist/wlan.ko" >"$out/wlan.versions"
awk 'NR==FNR {crc[$2]=$1; next} {n++; if (crc[$2]!=$1) {print "CRC mismatch:",$2; bad=1}}
    END {print n,"WLAN symbols"; exit (!n || bad)}' "$dist/Module.symvers" "$out/wlan.versions"
{
    echo "variant=$variant"
    echo "kernel=$(git rev-parse HEAD)"
    echo "bakasu=$revision"
    clang --version
} >"$dist/build.txt"
(cd "$dist"; sha256sum Image.gz wlan.ko tas.config Module.symvers System.map build.txt >SHA256SUMS)
