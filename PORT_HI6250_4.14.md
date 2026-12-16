# hi6250 on Linux 4.14 with 5.10 eBPF

Checked on 2026-12-14 by shallow clones in `/tmp`.

## Result

A 4.14 base with the full 5.10-era eBPF exists:

| Tree | Branch | Version | eBPF |
| --- | --- | --- | --- |
| hisi-oss/android_kernel_huawei_kirin970 | `staging/emui12/ack-4.14.357` | 4.14.357-openela | BTF, ringbuf, BPF LSM, bpf_iter, trampoline, dispatcher, 48 prog types |
| hisi-oss/android_kernel_huawei_kirin970 | `lineage-22.2` | 4.14.116 | old (4.14) BPF only |
| ViP3R-KERNELs/kernel_huawei_kirin710 | `main` | 4.14.116 | old (4.14) BPF only |
| openharmony/kernel_linux_4.19 | `master` | 4.19.155 | 4.19 BPF |

Use the first one as the base.

Proof, in that tree:

- `kernel/bpf/` contains `btf.c`, `ringbuf.c`, `bpf_lsm.c`, `bpf_iter.c`,
  `trampoline.c`, `dispatcher.c`, `bpf_struct_ops.c`, `bpf_local_storage.c`.
- `kernel/bpf/verifier.c` = 12769 lines (4.9 tree: 3695).
- `include/uapi/linux/bpf.h` = 5057 lines, 48 `BPF_PROG_TYPE_*`.
- `arch/arm64/net/bpf_jit_comp.c` and `bpf_jit.h` present.
- `init/Kconfig` has `config BPF_LSM`.

Huawei did the backport. We do not need to port BPF ourselves.

## Config to add in the new defconfig

The k970 defconfig has `CONFIG_BPF=y`, `CONFIG_BPF_SYSCALL=y`,
`CONFIG_BPF_JIT=y`, `CONFIG_BPF_EVENTS=y`. It also needs:

```
CONFIG_DEBUG_INFO_BTF=y
CONFIG_BPF_LSM=y
CONFIG_BPF_UNPRIV_DEFAULT_OFF=y
CONFIG_BPF_PRELOAD=y
```

`CONFIG_DEBUG_INFO_BTF` needs `pahole` in the build image.

## What hi6250 must get from this 4.9 tree

Files and folders that this 4.9 tree has and the k970 base does not:

- `drivers/hisi/`: `hi64xx/`, `hi64xx_dsp/`, `hi6xxx/`, `hisi_drg`,
  `hisi_syscounter`, `hispfd`, `ocbc`, `hmpthresholds`, `axi`,
  `engineer_mode`, `fake_hi6xxx_test`, `hisi_page_ext`, `hisi_dummy_ko`,
  `test_spinlock`
- `drivers/huawei_platform/`: `chr`, `dev_selfcheck`, `dome_key`, `emcom`,
  `hwaa`, `lcd`, `mm_tuner`, `uid_iostats`, `voltage_detection`
- `drivers/power/hisi/`: `hisi_battery_data.c`, `hisi_bci_battery.c`
- `drivers/mmc/host/`: `dw_mmc_hisi.h`, `mmc_trace.c`
- `drivers/hwnet/mptcp`
- `arch/arm64/boot/dts/auto-generate/` — 217 config files and 169 overlay
  files for hi6250. The k970 base has no DTS at all for our chip.

Everything else (dw_mmc, sdhci_hisi, pinctrl-hi6402, hi6421, hi655x,
huawei_platform core, hisi/modem) is already in the k970 base.

## Steps, in order

1. Branch from `staging/emui12/ack-4.14.357` in a new workspace.
2. Add the config switches above on top of `merge_kirin970_defconfig`.
   Build first with the k970 hardware to prove the eBPF code builds.
3. Copy `arch/arm64/boot/dts/auto-generate/` from this tree. Fix the
   `arch/arm64/Makefile` dts targets if they differ.
4. Copy the driver folders in the list above. Fix API changes between
   4.9 and 4.14: `timer` setup, `copy_to_user`/`get_user` prototypes,
   `mmc` host ops, `fbdev` ops, `proc_create` data argument.
5. Write a `phenix_defconfig` for hi6250 based on the 4.9 one.
6. Build, boot, then debug with a serial or pstore log.

## Limits

This tree still reports 4.14. Android 16 wants a 5.10 or newer kernel for
a GKI device. The kernel version alone does not make Android 16 boot.
The vendor HALs, sepolicy and Treble VNDK also need work.

## First build attempt (2026-12-14)

Branch `hi6250-4.14`, based on `k970/staging/emui12/ack-4.14.357`.

Build: Linaro GCC 7.5 (`prebuilts_gcc_linux-x86_aarch64_aarch64-linaro-7`),
`make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- O=/tmp/kb -j3 -k
KCFLAGS="-std=gnu99 -Wno-strict-prototypes" Image`.

The config steps pass. `merge_kirin970_defconfig` writes `.config` with
`CONFIG_BPF_LSM=y`, `CONFIG_BPF_UNPRIV_DEFAULT_OFF=y` and
`CONFIG_DEBUG_INFO_BTF=y`. All eBPF objects compile for arm64:
`kernel/bpf/btf.o`, `ringbuf.o`, `bpf_lsm.o`, `trampoline.o`,
`arch/arm64/net/bpf_jit_comp.o`.

4450 objects built. No `Image` yet. 201 errors, all in vendor code.

### Fixed already

- `include/linux/compiler_types.h`: `__has_attribute` is not defined for
  assembler input, so the fallthrough check broke `vdso.lds` and the vdso
  objects. Added a `defined(__has_attribute)` guard.
- `sound/usb/hifi/usbaudio_ctrl.c`, `drivers/hisi_sim_adapt`, lcdkit,
  `hisi_fb_attrs.c`, `ufshcd`: C99 loops, missing prototypes, variable
  array size, `inline` function with no body.
- Needed headers copied from the 4.9 tree: `include/huawei_platform/*`,
  `include/hwnet`, `include/chipset_common`, `include/linux/power/hisi`.

### Still failing (first round, all fixed in the second round)

- `drivers/power/hisi/hisi_bci_battery.c`: 4.9 power supply API. Missing
  `strict_strtol`, `hisi_get_charger_type`, custom
  `POWER_SUPPLY_PROP_*` values, `power_supply_unregister` type.
- `include/huawei_platform/power/charger_protocol/charger_protocol_scp.h`:
  clashes with the base tree's version (redefined enums and ops struct).
- `drivers/huawei_platform/hwaa`: `fscrypt_key`, `FS_*` constants,
  `get_task_mm`. Includes were added; needs one more build to confirm.
- `drivers/i2c/busses/i2c_v300_designware.c` and
  `drivers/media/huawei/camera/hjpeg/hjpegenc/smmu_cfg.c`: missing return
  types in vendor code.
- DTS: still not copied. `arch/arm64/boot/dts/auto-generate` must come
  from the 4.9 tree before any boot test.

## Second build round (2026-12-15)

### What changed

- Power stack: the 4.14 base already has `drivers/power/hisi/bci_battery.c`
  with the same `Battery`/`USB`/`Mains`/`Wireless` supplies. The 4.9
  `hisi_bci_battery.c`, `hisi_battery_data.c` and their headers were
  duplicates, so they were removed. Also removed the 4.9 duplicates of
  `include/linux/power/hisi/{hisi_bci_battery.h,hisi_battery_data.h}`,
  `coul/hisi_coul_drv.h`, `charger/hisi_charger.h`,
  `include/huawei_platform/power/direct_charger.h` and the old
  `charger_protocol/` folder. `drivers/power/hisi/Makefile` is back to
  the base version.
- `hwaa`: `hwaa_user_key.h` now maps the old `FS_*` names to
  `FSCRYPT_*`. `include/linux/fscrypt_common.h` gets
  `FS_KEY_DESCRIPTOR_SIZE` for kernel builds (the uapi header defines it
  for userspace only). Copied `security/hwaa` from the 4.9 tree and
  wired it in `security/Makefile` and `security/Kconfig`.
- `i2c_v300_designware.c`, `smmu_cfg.c`: added the missing `int`
  return types.
- DTS: copied `arch/arm64/boot/dts/auto-generate` (700 files) from the
  4.9 tree. Added the auto-generate dtb builds to `arch/arm64/Makefile`.
  Raised `MAX_SRCFILE_DEPTH` in `scripts/dtc/srcpos.c` from 100 to 200
  (same as the 4.9 tree) because the hi6250 dts include chain is deeper.

### Build result

- `Image` builds: 0 compile errors, 0 link errors, 42 MB Image.
- All 8 hi6250 dtbs build under `arch/arm64/boot/dts/auto-generate`.
- Only 28 section mismatch warnings from modpost remain.

### Still open

- `CONFIG_DEBUG_INFO_BTF=y` needs host tools that this VM does not have:
  `pahole` and `libelf-dev` (to build `tools/bpf/resolve_btfids`).
  With BTF on, the build stops at `BTFIDS vmlinux` with
  `resolve_btfids: No such file or directory`. The Image above was built
  with BTF turned off in `/tmp/kb/.config` only. The defconfig still has
  `CONFIG_DEBUG_INFO_BTF=y`.
- No boot test done yet.

## Clang and kernel.img (2026-12-15)

### Kernel image pack script

- Added `tools/pack_kernelimg.sh`. It uses the working Huawei hi6250
  boot image values:
  - base `0x00478000`
  - kernel_offset `0x00008000`
  - ramdisk_offset `0x0ff88000`
  - second_offset `0x00e88000`
  - tags_offset `0x07988000`
  - header_version `0`
  - same Huawei cmdline (`page_tracker=on`, `printktimer=...`, ...)
- Checked with a packed image: `kernel_addr = 0x480000`,
  `ramdisk_addr = 0x10400000`, `second_addr = 0x1300000`,
  `tags_addr = 0x07e00000`, `header_version = 0`.

### Clang

- `build.config.aarch64`: added `CLANG_TRIPLE=aarch64-linux-gnu-` and
  `LLVM_IAS=1` (the tree already picks `CC=clang` and `LD=ld.lld` from
  `build.config.common`).
- Added `build_hi6250.sh`: builds the defconfig, `Image.gz` and
  `kernel.img` with Clang.
- Built with Android clang r416183b (clang 12.0.5) and LLD 12.0.5:
  `Image` and `Image.gz` build with 0 errors (1072 warnings).
  `vmlinux` reports the clang 12.0.5 / LLD 12.0.5 tool string.
- Build still uses `KCFLAGS="-std=gnu99 -Wno-strict-prototypes"` for the
  vendor code.
- BTF was off in this test build (no `pahole` / `resolve_btfids` on the
  build host).

### Note on the build flags

The vendor tree does not build with the kernel's `-std=gnu89`. The two
`KCFLAGS` above are a workaround. The real fix is to patch the vendor
files, or to add `ccflags-y` to the few Makefiles that need C99.

## hi6250 defconfig, build fixes and commit (2026-12-15)

### New config

- Added `arch/arm64/configs/hi6250_defconfig`. It is based on
  `merge_kirin970_defconfig` and turns on the hi6250 drivers that compile:
  HI6402 codec is off for now (see below).
- Added `CONFIG_BSP_SYSCOUNTER=y` (the 4.14 base already has
  `drivers/hisi/syscounter`; the copied 4.9 `hisi_syscounter` was a
  duplicate and was removed).
- `build_hi6250.sh` now builds `hi6250_defconfig` and does not pass
  `KCFLAGS` any more: the tree builds with the default kernel flags.

### BTF fallback

- `CONFIG_DEBUG_INFO_BTF=y` stays in the defconfig. The tree has no
  `tools/bpf` source and the host has no `pahole`.
- `scripts/link-vmlinux.sh` now skips BTF ID resolution when
  `resolve_btfids` is not present. `gen_btf()` already skips when
  `pahole` is missing. The build then continues and logs both skips.

### Build fixes from the hi6250 switch-on

- Removed copied 4.9 stub folders that have only a Makefile/Kconfig and
  no C source in the 4.9 tree: `engineer_mode`, `fake_hi6xxx_test`,
  `hi6xxx`, `hisi_drg`, `hisi_page_ext`, `hispfd`, `hmpthresholds`,
  `ocbc`, `test_spinlock`. Their Kconfig/Makefile lines were removed.
- The 4.14 base already has `drivers/hwnet/chr` and `drivers/emcom`.
  Their Kconfig/Makefile wiring was disabled so the hi6250 copies in
  `drivers/huawei_platform/` are the only ones built. No duplicate
  symbols.
- Added `first_data_flag` and `data_net_flag` to `struct tcp_sock`
  (`include/linux/tcp.h`, off unless `CONFIG_CHR_NETLINK_MODULE`).
- Fixed `mm_tuner` `pr_fmt` redefinition with an undefined name.
- Added missing 4.9 headers:
  `include/linux/hisi/hisi_log.h`, `include/linux/hisi/hi64xx/*`,
  `include/linux/hisi/hi64xx_hifi_misc.h`,
  `include/net/mptcp_heartbeat.h`,
  `drivers/hisi/mntn/blackbox/platform_hifi/*.h` and
  `drivers/hisi/tzdriver/libhwsecurec/*.h`.
- Added `MMC_HISI_TRACE` to `drivers/mmc/host/Kconfig`.

### Still not enabled in hi6250_defconfig

These need 4.9 core changes that are not in the 4.14 base yet:

- `HUAWEI_UID_IO_STATS`: needs 4.14 scheduler/profiling changes.
- `MPTCP`: needs the 4.9 MPTCP fields and TCP core hooks.
- `HUAWEI_EMCOM`, `HUAWEI_XENGINE`, `HUAWEI_NWEVAL`, `TCP_ARGO`:
  need more 4.9 `struct sock` fields and TCP hooks.
- Enabled `COUL_PMIC6X55V100` (the 4.14 name for the 4.9
  `HISI_COUL_HI6555V100` driver) in `hi6250_defconfig`; fixed its
  build (added missing `PMIC_OTP2_*` macros to the kirin970
  `pmic_interface.h`, `strict_strtol` -> `kstrtol`, fifo parameter
  types).
- Still missing platform drivers: `HISI_PARTITION_HI6250`
  (needs PART_* macro adaptation and a ufs table), `HISI_HI6250_CLK`
  (needs the hi6250 clk platform / `clk-hi3xxx.c` port),
  `REGULATOR_HI6250` (ported `hisi_kirin950_regulator.c`; added
  `soc_usb3otg_bc_interface.h` and `soc_asp_cfg_interface.h` to the
  kirin970 platform dir; adapted `hisi_freq_autodown_clk_set` to
  `freq_autodown_clk_set`; enabled in hi6250_defconfig).

### Ported and enabled: SND_SOC_HI6402 sound stack

- Ported `sound/soc/codecs/hisi/hi6402.c` + `hi6402_debug.h` and the
  `hi6250_hi6402.c` machine driver from 4.9.
- Wired `SND_SOC_HI6402`, `SND_HI6250_HI6402` and their Makefiles.
- Adapted `hi6402.c` to the 4.14 slimbus API (`slimbus_activate_track`,
  `slimbus_deactivate_track`, `struct slimbus_track_param`) and the
  component-based `hicodec_debug_*` API. Added dedicated
  `SLIMBUS_DEVICE_HI6402` and `SLIMBUS_DEVICE_HI6403` entries to
  `enum slimbus_device`.
- Enabled `HI6402_CODEC` and `HI6402_HIFI_MISC`; adapted
  `hi64xx_mbhc.c` to the 4.14 `ana_hs_common` enum and `startup_fsm`.
- Disabled `DA_COMBINE_V3_CODEC`, `SND_SOC_DA_COMBINE_V3`,
  `SND_DA_COMBINE_MACHINE` and `CODEC_DSP_MISC` in `hi6250_defconfig`
  (they define the same symbols as the hi6402 stack).
- Removed the 4.9 soundtrigger init/close calls and disabled
  `CONFIG_SOUND_TRIGGER` (4.14 soundtrigger is da_combine only).
  Guarded the remaining soundtrigger calls in `hi64xx_vad.c` and
  `hifi_dsp/dsp_msg.c` with `CONFIG_SOUND_TRIGGER`.
- Pointed the hi64xx_dsp RDR calls at the 4.14 `platform_audio`
  helpers (`parse_dsp_trace`, `parse_dsp_cpuview`,
  `rdr_codec_dsp_watchdog_process`).

### Verified

- Clang 12.0.5 / LLD 12.0.5, no `KCFLAGS`: `Image.gz` built with 0
  errors (15 MB). `vmlinux` reports clang 12.0.5 / LLD 12.0.5.
- 8 hi6250 dtbs build with `make dtbs`.
- `tools/pack_kernelimg.sh` packs `kernel.img` with the Huawei boot
  offsets: base `0x00478000`, kernel `0x00008000`, ramdisk
  `0x0ff88000`, second `0x00e88000`, tags `0x07988000`, header
  version 0.
- `kernel.img` holds `Image.gz` only. As in the 4.9 phenix config,
  `CONFIG_BUILD_ARM64_APPENDED_DTB_IMAGE` is off. The dtbs are built
  separately (config and overlay).
- No boot test done.
