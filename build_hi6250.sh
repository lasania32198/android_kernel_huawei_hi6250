#!/bin/bash
#
# Build the hi6250 kernel on the 4.14 base with Clang and pack kernel.img.
#
# Environment:
#   OUT   object/output dir (default: out)
#   JOBS  make -j value    (default: nproc)
#
# Toolchain needed on PATH: clang, ld.lld and aarch64-linux-gnu- binutils.

set -e

OUT="${OUT:-out}"
JOBS="${JOBS:-$(nproc)}"

MAKE_ARGS="ARCH=arm64 O=$OUT CC=clang LD=ld.lld CLANG_TRIPLE=aarch64-linux-gnu- CROSS_COMPILE=aarch64-linux-gnu-"

make $MAKE_ARGS hi6250_defconfig
make $MAKE_ARGS -j"$JOBS" Image.gz

tools/pack_kernelimg.sh "$OUT/arch/arm64/boot/Image.gz" kernel.img
