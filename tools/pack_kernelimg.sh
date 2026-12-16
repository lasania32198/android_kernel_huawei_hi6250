#!/bin/bash
#
# Pack the hi6250 kernel into kernel.img.
# The offsets and cmdline are the working Huawei hi6250 values.
#
# Usage: tools/pack_kernelimg.sh [kernel image] [output file]
# Default kernel image: arch/arm64/boot/Image.gz
# Default output:       kernel.img

set -e

KERNEL_IMAGE="${1:-arch/arm64/boot/Image.gz}"
OUTPUT="${2:-kernel.img}"

python3 tools/mkbootimg \
	--kernel "$KERNEL_IMAGE" \
	--base 0x00478000 \
	--cmdline "loglevel=4 coherent_pool=512K page_tracker=on slub_min_objects=12 unmovable_isolate1=2:192M,3:224M,4:256M printktimer=0xfff0a000,0x534,0x538 androidboot.selinux=enforcing buildvariant=user" \
	--kernel_offset 0x00008000 \
	--ramdisk_offset 0x0ff88000 \
	--second_offset 0x00e88000 \
	--tags_offset 0x07988000 \
	--header_version 0 \
	--output "$OUTPUT"
