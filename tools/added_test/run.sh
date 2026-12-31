#!/bin/bash
# the added Pokemon's part of the save and the lookups, tested on this computer
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
gcc -m32 "-Dsize_t=unsigned int" -std=gnu90 -w -fno-builtin -D_LANGUAGE_C -DF3DEX_GBI_2 -DNDEBUG -D_FINALROM -DBUILD_VERSION=VERSION_I -nostdinc \
  -Iinclude -Isrc -Iultralib/include -Iultralib/include/ido -Iultralib/include/PR -Iultralib/src -Ibuild/include -Ibuild -I. \
  tools/added_test/test_save.c -o "$out/t" && "$out/t"
