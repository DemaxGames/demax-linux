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
  -drive if=none,id=hd0,file=disk.qcow2,format=qcow2 \
  -device virtio-blk-pci,drive=hd0,disable-legacy=off,disable-modern=on \
  -append "console=tty0 vga=791"

