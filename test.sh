#!/bin/bash

#let's make initproc

cd initproc
make -j8
chmod +x initproc
cd ..


qemu-system-x86_64 \
  -m 512M \
  -kernel linux-2.6.35.14/arch/x86/boot/bzImage \
  -initrd initramfs.cpio.gz \
  -append "console=tty0 vga=791"

