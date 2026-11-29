PYTHON ?= python3
CC ?= cc
ZIG ?= zig
.PHONY: check preview build-core fetch-runtime build-runtime-tools prepare-rootfs pack-ramdisk clean
check:
	$(PYTHON) scripts/check.py
preview:
	$(PYTHON) scripts/preview.py
build-core:
	ZIG=$(ZIG) sh scripts/build-core.sh
fetch-runtime:
	$(PYTHON) scripts/fetch-runtime.py
build-runtime-tools:
	ZIG=$(ZIG) sh scripts/build-runtime-tools.sh
prepare-rootfs:
	$(PYTHON) scripts/prepare-rootfs.py
pack-ramdisk:
	$(PYTHON) tools/pack_tree.py build/rootfs build/initramfs.cpio.gz
clean:
	$(PYTHON) -c 'import shutil; shutil.rmtree("build", ignore_errors=True)'
