#!/bin/bash

LINUX_PATH=linux-2.6.35.14/drivers/video/logo 
CLUT224=logo_linux_clut224
VGA16=logo_linux_vga16

magick logo.jpg -resize 120x120 -colors 224 ppm:- | pnmtoplainpnm > $LINUX_PATH/$CLUT224.ppm

magick logo.jpg -resize 120x120 -dither FloydSteinberg \
  -remap $LINUX_PATH/clut_vga16.ppm \
  -compress none  ppm:- | pnmtoplainpnm > $LINUX_PATH/$VGA16.ppm

rm $LINUX_PATH/$CLUT224.c $LINUX_PATH/$CLUT224.o
rm $LINUX_PATH/$VGA16.c $LINUX_PATH/$VGA16.o
