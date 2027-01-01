# Image-BMP

BMP image and thumbnail provider for InfiltratorOS Image v1. The module reads bitmap data directly and returns straight ARGB pixels at the requested size. The host supplies the input and output buffers. No codec, toolkit or C runtime library is loaded by this module.

## Formats

The decoder accepts Windows bitmap files and common OS/2 core bitmaps, 1, 2, 4 and 8-bit indexed pixels, 16-bit RGB and bitfields, 24-bit BGR and 32-bit RGB and bitfields. It handles explicit alpha masks, padded rows, top-down and bottom-up images, RLE4 and RLE8. It treats the unused high byte of unmasked 32-bit RGB as padding. Embedded JPEG and PNG, OS/2 Huffman compression and colour management are outside this release.

## Saving

Writes 32-bit BGRA bitmaps with a bottom-up BITMAPV4HEADER and explicit alpha masks. The existing Image v1 `write` function accepts straight ARGB pixels and a caller-owned sink. A new encoding contains pixels only. File metadata is not copied. A caller must discard partial output on error or cancellation. Run `make check` to exercise encoding and readback.

## Install and test

The portable Debian package and native installer each install only `/System/Resources/DataTypes/Images/image-bmp.so`. Run the released installer with `--help` for build options. Press F5 in Image Viewer's Open dialog after installation.

Run `make check` with GCC or Clang on Linux amd64. Checks cover real files, palette and run handling, bit masks, row order, damaged input, cancellation, thumbnail output and ELF dependencies. The coastline fixture is a BMP conversion of this project's Image-PNG test scene. Test images stay in the source tree.

Licensed under GPL-3.0-or-later. See LICENSE.

The release uses local image fixtures to verify decoding and package contents. The native installer reports missing build tools without installing other packages.

The package and provider ID are both `image-bmp`. Both installers put `image-bmp.so` in the existing Images directory.
