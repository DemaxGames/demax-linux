#!/bin/bash

#let's make initproc

cd initproc
make -j8
chmod +x initproc
cd ..

#let's make dsh (my shell)
cd dsh
make -j8
chmod +x dsh
cd ..

#let's make shutdown & reboot

cd shutdown
make
chmod +x shutdown
cd ..

cd reboot
make
chmod +x reboot
cd ..

#let's make initramfs

mkdir -p initramfs/bin
cp initproc/initproc initramfs/init
cp dsh/dsh initramfs/bin/dsh
cp shutdown/shutdown initramfs/bin/shutdown
cp reboot/reboot initramfs/bin/reboot
cp -av --update=none coreutils-8.7/_install/bin/* initramfs/bin/
strip initramfs/bin/* 2>/dev/null || true
cd initramfs
(find . -print0 | cpio --null --quiet -o --format=newc | pigz -9 > ../initramfs.cpio.gz)
du -h ../initramfs.cpio.gz
cd ..

#let's copy everything to the usb drive

echo "insert the DEMAX usb drive"
while [[ ! -e /dev/disk/by-label/DEMAX ]]; do
	sleep 0.5
done
sleep 0.5

sudo mkdir -p /mnt/demax
sudo mount -o "uid=$(id -u),gid=$(id -g),fmask=0133,dmask=0022" "/dev/disk/by-label/DEMAX" "/mnt/demax"

echo "copying bzImage..."
cp linux-2.6.35.14/arch/x86/boot/bzImage /mnt/demax/bzImage
echo "copying initramfs.cpio.gz..."
cp initramfs.cpio.gz /mnt/demax/initramfs.cpio.gz 
echo "copying syslinux.cfg..."
cp syslinux.cfg /mnt/demax/syslinux.cfg

echo "syncing..."
sync
ls /mnt/demax
sudo umount /mnt/demax
