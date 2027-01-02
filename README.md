# Nokia X71 (TAS) · Linux 4.19

TAS PVT, WW 118J, LineageOS 24.0. The community history starts from
[nokia-msm8998 staging/lineage-23.2](https://github.com/nokia-msm8998/android_kernel_nokia_sdm660_419/commit/10365ae9e31631b539e14dddb3d7c101207a38d8)
for this port. See [README](README) for general Linux build information.

| Branch | Role |
| --- | --- |
| `tas/upstream-4.19` | Original community commit, kept for comparisons |
| `tas/base-4.19` | Shared PVT changes and `tas_recovery_defconfig` |
| `lineage-24.0-tas` | ROM drivers through v173 and `tas_defconfig` with strict CFI |

## Build from a LineageOS checkout

Sync the [TAS manifest](https://github.com/seriaTvT/local_manifests/tree/lineage-24.0-tas).
The [device tree](https://github.com/seriaTvT/device_nokia_TAS/blob/lineage-24.0/development/prepare/README.md)
owns 118J firmware extraction, device tree overlays and image packaging.

```bash
make -C device/nokia/TAS/development fcm7-kernel OUT="$PWD/out-tas-images"
```

The wrapper builds Image.gz and qcacld-3.0 wlan.ko from this working tree
and verifies symbol versions and CFI. Use a new OUT per build. The release
suffix is preserved for module compatibility. Recovery uses a pinned commit
from the shared branch via git archive. Keep its history available locally.

Commit ROM changes here, including defconfig changes. For shared fixes,
update the base branch, integrate it into the ROM branch, test both builds
and bump the Recovery revision in the device tree. Pin the tested ROM and
device commits in both manifest files. The generated images require the
matching 118J layout and device packaging. Hardware testing of the migrated
build is pending.

## TAS kernel variants

In [GitHub Actions](https://github.com/seriaTvT/android_kernel_nokia_tas_419/actions/workflows/tas-kernel.yml),
select **TAS 4.19 kernel** → **Run workflow** and choose one variant.
The workflow is manual. The standard ROM and recovery defconfigs do not
load BakaSU or require network access.

| Variant | Root manager | Droidspaces additions |
| --- | --- | --- |
| `no-root` (default) | None | None |
| `bakasu` | BakaSU main | None |
| `bakasu-droidspaces` | BakaSU main | IPC, namespaces, cgroups, devtmpfs, networking and cpuset aliases |

Each root build fetches the current [BakaSU main](https://github.com/Baka-SU/BakaSU/tree/main)
with history for version calculation. A fetch failure stops the build.
Upstream changes may affect compatibility. The kernel uses manual hooks
and accepts the BakaSU release manager. See `build.txt` for both commits.
Use independent checkouts for concurrent root builds.

Run locally with the dependencies listed in the workflow and an LLVM
toolchain. Use a fresh output path outside the source tree for each variant.

```bash
out="$HOME/tas-build"
scripts/build-tas.sh no-root "$out/plain/kernel/out"
scripts/build-tas.sh bakasu "$out/root/kernel/out"
scripts/build-tas.sh bakasu-droidspaces "$out/containers/kernel/out"
```

Set `TAS_KERNEL_JOBS` to limit parallelism or `TAS_CHECK_ONLY=1` to
validate configuration only. Each completed build puts `Image.gz`,
`wlan.ko`, `tas.config`, `Module.symvers`, `System.map`, `build.txt` and
`SHA256SUMS` in `dist/` and checks the WLAN symbol versions.
Keep the WLAN module with its kernel. The kernel bundle requires device
packaging before flashing.

### Optional direct B packaging

For a TAS already using the direct B 118J layout, set absolute paths for
`TAS_PREPARED`, `TAS_ANDROID_PRODUCT`, `TAS_HELPERS`, `TAS_RECOVERY_BOOT`
and optionally `TAS_ADB_PUBLIC_KEY` according to the device tree.
After a local build, for example, run

```bash
scripts/tas-boot-only.sh /absolute/path/to/device/nokia/TAS/development "$out/containers"
```

The resulting `direct/boot_b.img` mounts the bundled WLAN module over
the existing vendor module at boot. The system and vendor partitions
stay unchanged.
