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
