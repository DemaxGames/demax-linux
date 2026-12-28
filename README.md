
# Demax Linux

Legacy BIOS Linux system built around Linux 2.6.35.14, targeting my old ASUS F50G laptop.

# Status

## Working today:
• Boots Linux 2.6.35.14 (x86_64) via Legacy BIOS + Syslinux
• Custom 224-color CLUT224 boot logo
• Custom PID 1 initproc
• Custom shell dsh
• Dynamically linked GNU coreutils-8.7
## Planned:
• Persistent ext2/ext4 root filesystem on the internal HDD
• Package manager depack
• maybe graphics library

# Repository Layout

```
.
├── configs/
│   ├── kernel-2.6.35.14.config   # Saved kernel .config
│   └── logo_linux_clut224.ppm    # Plain ASCII PPM (P3) boot logo
├── dsh/                          # Custom shell source
├── initproc/                     # Custom PID 1 source
├── build.sh                      # Builds userland and packs initramfs
├── logo.sh                       # Converts logo.jpg to CLUT224 ASCII PPM
├── test.sh                       # run in QEMU
├── syslinux.cfg                  # Legacy Syslinux boot configuration
├── logo.jpg                      # Source image for the boot logo
└── LICENSE
```

Upstream source trees (linux-2.6.35.14/, coreutils-8.7/) and generated build artifacts (initramfs/, initramfs.cpio*) are excluded via .gitignore.

# Building from Scratch

Both linux-2.6.35.14 and coreutils-8.7 are built using gcc-4.9.

## 1. Kernel (linux-2.6.35.14)


Extract linux-2.6.35.14 into the repository root, copy the saved config and boot logo, and compile bzImage:
``` bash
cp configs/kernel-2.6.35.14.config linux-2.6.35.14/.config
cp configs/logo_linux_clut224.ppm linux-2.6.35.14/drivers/video/logo/logo_linux_clut224.ppm
rm -f linux-2.6.35.14/drivers/video/logo/logo_linux_clut224.{c,o}

make -C linux-2.6.35.14 -j"$(nproc)" bzImage
```
To regenerate logo_linux_clut224.ppm from another image (plain ASCII P3, max 224 colors):
``` bash
./logo.sh
```

## 2. Coreutils (coreutils-8.7)

Extract coreutils-8.7 into the repository root and configure a dynamic build with gcc-4.9:
``` bash
cd coreutils-8.7
CC="gcc-4.9" ./configure \
  --prefix=/usr \
  --bindir=/bin \
  --disable-nls \
  --without-selinux \
  --without-gmp
```
Apply the compatibility fixes for building coreutils-8.7 against newer host headers and linkers:
```bash
sed -i -e '/gets is a security/d' lib/stdio.in.h lib/stdio.h
sed -i 's/_IO_ftrylockfile/_IO_EOF_SEEN/g' lib/*.c
grep -q '_IO_IN_BACKUP' lib/stdio-impl.h || echo "#define _IO_IN_BACKUP 0x100" >> lib/stdio-impl.h
sed -i 's/libstdbuf\.so\$(EXEEXT)//g; s/\bsu\$(EXEEXT)//g' src/Makefile

make -j"$(nproc)"
make DESTDIR="$PWD/_install" install
```
When staging dynamic binaries into initramfs/, copy the required .so libraries (including ld-linux-x86-64.so.2, libc.so.6, and libcap.so.2 if linked) into initramfs/lib/ and symlink lib64 -> lib and usr/lib -> ../lib so ld-linux finds them without /etc/ld.so.cache.

## 3. Utils (util-linux-ng-2.18)
Extract util-linux-ng-2.18 into the repository root and configure a dynamic build with gcc-4.9:

```bash
export ROOTFS=/tmp/demax-rootfs
rm -rf "$ROOTFS"
mkdir -p "$ROOTFS"

make distclean 2>/dev/null || true

./configure \
  CC=gcc-4.9 \
  --prefix=/usr \
  --bindir=/bin \
  --sbindir=/sbin \
  --libdir=/lib \
  --disable-nls \
  --without-ncurses \
  CPPFLAGS="-include sys/sysmacros.h" \
  CFLAGS="-Os -pipe" \
  LDFLAGS="-Wl,--as-needed"
```

compile and install insto staging ROOTFS using fakeroot


```bash
make -j"$(nproc)"
fakeroot make DESTDIR="$ROOTFS" install
```

then  you can copy all the binaries and libraries into initramfs

```bash
mkdir -p /mnt/demax/bin /mnt/demax/lib

cp -a \
  "$ROOTFS"/bin/* \
  "$ROOTFS"/sbin/* \
  "$ROOTFS"/usr/bin/* \
  "$ROOTFS"/usr/sbin/* \
  /mnt/demax/bin/

cp -a "$ROOTFS"/lib/*.so* /mnt/demax/lib/
cp -a "$ROOTFS"/usr/lib/*.so* /mnt/demax/lib/ 2>/dev/null || true
```

you can strip files

```bash
find /mnt/demax/bin -maxdepth 1 -type f -exec strip --strip-unneeded {} + 2>/dev/null || true
find /mnt/demax/lib -maxdepth 1 -type f -name '*.so*' -exec strip --strip-unneeded {} + 2>/dev/null || true
```

## 4. Build initramfs

```bash
./build.sh
```

## QEMU (Legacy SeaBIOS)

```bash
./test.sh
```

## USB Flash Drive (MBR + FAT32 + Syslinux)

commands are in usb_part.cat, replace sdX with corresponding device

# License

See [LICENSE](LICENSE).
