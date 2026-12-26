#!/bin/bash
# This script originally auto-updated the out-of-tree wireguard-linux-
# compat module from build.wireguard.com/git.zx2c4.com on every build.
# That service is unreliable/unreachable from CI now (fetches return
# non-tarball content and the script used to `rm -rf net/wireguard`
# before discovering that, deleting the committed stub and permanently
# breaking `make *_defconfig` with "can't open file net/wireguard/
# Kconfig" - the kernel doesn't even need network access to build).
#
# net/wireguard/ is now a static, committed stub (CONFIG_WIREGUARD is
# off in-tree; Android doesn't need the kernel module - WireGuard apps
# implement it in userspace). This script is now a strict no-op kept
# only so its callers don't need to change; it never touches the
# network and never deletes anything.
exit 0
