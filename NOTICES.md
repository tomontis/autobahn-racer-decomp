# Notices for the libraries inside the game

`ar.bin` contains several free libraries. The files here that belong to them are **reconstructions**: written to match the
game's machine code and changed until the compiler gave the same bytes. They follow the libraries closely: the names, the structure, the split into files and headers and many of the comments
are the libraries' own. No copy of the libraries' source files was compiled, and none was used for writing these (the headers `zlib.h` and `png.h` were read on 2026-12-29, for their terms). An AI model wrote the files, and it knows these public libraries from its training, so parts of them may be
word for word the same. Nobody has compared them with the libraries' files. Treat them as altered versions; each file says so and names the copyright holders. For any other purpose, use the originals.

| Library | Version | Files in `matching/` |
|---|---|---|
| zlib | 1.0.4 | `adler32.c`, `compress.c`, `crc32.c`, `deflate.c`, `infblock.c`, `infcodes.c`, `inffast.c`, `inflate.c`, `inftrees.c`, `infutil.c`, `trees.c`, `uncompr.c`, `zutil.c`; `zlib.h`, `deflate.h`, `infblock.h`, `infcodes.h`, `inffast.h`, `inftrees.h`, `infutil.h` |
| libpng | 0.96 (see below) | `png.c`, `pngerror.c`, `pngget.c`, `pngmem.c`, `pngread.c`, `pngrio.c`, `pngrtran.c`, `pngrutil.c`, `pngset.c`, `pngtrans.c`; `png.h` |
| libjpeg | 6a | all files starting with `jc`, `jd`, `jf`, `ji`, `jm` or `ju`, with `jpegint.h` |
| NeuQuant | 1994 | `neuquant.cpp`, the learning part |
| ICE | - | the cipher in `alibilstream.cpp` (`CipherKey` and the `Cipher_` functions) |

How they differ from the originals: only the parts the game contains are here; the comments with addresses and notes on the compiler are this project's; some statements
are arranged only so that the compiler gives the same bytes; and 17 of them, and the game's own `jpegglue.cpp`, declare dummy variables (`..._decl_1` and so on, 3,244 in all) that don't exist and only change the compiler's choices. ALIBI's authors had changed the libraries too: `compress` got a mode as an additional parameter (2 fastest, 0 default, anything else best; it is called `compress2` here, which is our name: zlib's own function of that name came with release 1.0.8 and takes a compression level), and libjpeg is built for pixels with blue first (`RGB_RED` 2, `RGB_BLUE` 0). `jalibierr.c`, `jalibisrc.c`, `zipglue.c`, `pngglue.*` and `jpegglue.*` are the game's own code around the libraries.

## zlib 1.0.4

```
Copyright (C) 1995-1996 Jean-loup Gailly and Mark Adler

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.

Jean-loup Gailly        Mark Adler
gzip@prep.ai.mit.edu    madler@alumni.caltech.edu
```

## libpng 0.96

The version is an inference: the program passes "0.96" to the library, while the version text inside the library's own code says "0.95". One thing in the code supports 0.96: it reads the checksum after the IEND chunk (0x445070), which libpng's list of changes gives as new in that release.

```
libpng 1.0 beta 6 - version 0.96
Copyright (c) 1995, 1996 Guy Eric Schalnat, Group 42, Inc.
Copyright (c) 1996, 1997 Andreas Dilger
May 12, 1997

Contributing Authors:
   John Bowler
   Sam Bushell
   Kevin Bracey
   Andreas Dilger
   Magnus Holmgren
   Dave Martindale
   Greg Roelofs
   Guy Eric Schalnat
   Paul Schmidt
   Tom Tanner
   Tim Wegner

The PNG Reference Library is supplied "AS IS".  The Contributing Authors
and Group 42, Inc. disclaim all warranties, expressed or implied,
including, without limitation, the warranties of merchantability and of
fitness for any purpose.  The Contributing Authors and Group 42, Inc.
assume no liability for direct, indirect, incidental, special, exemplary,
or consequential damages, which may result from the use of the PNG
Reference Library, even if advised of the possibility of such damage.

Permission is hereby granted to use, copy, modify, and distribute this
source code, or portions hereof, for any purpose, without fee, subject
to the following restrictions:
1. The origin of this source code must not be misrepresented.
2. Altered versions must be plainly marked as such and must not be
   misrepresented as being the original source.
3. This Copyright notice may not be removed or altered from any source or
   altered source distribution.

The Contributing Authors and Group 42, Inc. specifically permit, without
fee, and encourage the use of this source code as a component to
supporting the PNG file format in commercial products.  If you use this
source code in a product, acknowledgment is not required but would be
appreciated.
```

## libjpeg 6a

This software is copyright (C) 1991-1996, Thomas G. Lane. All Rights Reserved except as specified in its README. It is the work of the Independent JPEG Group.

Its terms ask that the group's complete README goes with any source, unaltered, and that changes are stated. The README is `notices/libjpeg-6a-README.txt`, and the
changes are described at the top of this page. The game's program is based in part on the work of the Independent JPEG Group.

## NeuQuant

```
NeuQuant Neural-Net Quantization Algorithm
Copyright (c) 1994 Anthony Dekker

NEUQUANT Neural-Net quantization algorithm by Anthony Dekker, 1994.
See "Kohonen neural networks for optimal colour quantization"
in "Network: Computation in Neural Systems" Vol. 5 (1994) pp 351-367.
for a discussion of the algorithm.

Any party obtaining a copy of these files from the author, directly or
indirectly, is granted, free of charge, a full and unrestricted irrevocable,
world-wide, paid up, royalty-free, nonexclusive right and license to deal
in this software and documentation files (the "Software"), including without
limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons who receive
copies from any such party to do so, with the only requirement being
that this copyright notice remain intact.
```

## ICE

The game's archive reader uses the ICE block cipher by Matthew Kwan, in the short form its author calls Thin-ICE. The author has placed the algorithm in the public
domain, without patents or copyright, so no notice is required.

## Where the terms come from

Read on 2026-12-29: zlib's and libpng's in the header files of these versions (`zlib.h`, `png.h`), libjpeg's in the README of release 6a, NeuQuant's in the source on its
author's page, and ICE's statement on its author's page.
