#!/bin/bash
# build.sh [unlocked|test]: the ROM; "unlocked": a copy for play-tests with everything open (then unlock.py); "test": the
# same, starting on the Beach (never deliver that one)
export PATH="$HOME/.cargo/bin:$PATH"
cd "$(dirname "$0")/.."
if [ "$1" = test ] || [ "$1" = unlocked ]; then
  mkdir -p "$1-build"
  rsync -a --exclude /build --exclude /.git --exclude /build.ninja --exclude /.splache --exclude /asm --exclude /assets --exclude '/undefined_*_auto.txt' --exclude '/pokemonsnap.ld' --exclude '/*.log' --exclude '/.configured' pokemonsnap/ "$1-build/"
  for d in added krabby ponyta cubone abra beedrill venonat tentacruel pidgeotto raichu spearow; do rsync -a --delete "pokemonsnap/src/$d/" "$1-build/src/$d/"; done
  mkdir -p "$1-build/assets"; rsync -a pokemonsnap/assets/krabby pokemonsnap/assets/ponyta pokemonsnap/assets/cubone pokemonsnap/assets/abra pokemonsnap/assets/beedrill pokemonsnap/assets/venonat pokemonsnap/assets/tentacruel pokemonsnap/assets/pidgeotto pokemonsnap/assets/raichu pokemonsnap/assets/spearow "$1-build/assets/"
  export SNAP_DEFS="-DSNAP_UNLOCKED $SNAP_EXTRA"
  [ "$1" = test ] && export SNAP_DEFS="-DSNAP_TEST_SCENE=${SCENE:-SCENE_BEACH} $SNAP_DEFS"
  cd "$1-build"
else cd pokemonsnap; fi
key=$( (echo "$SNAP_DEFS"; ls src/{added,krabby,ponyta,cubone,abra,beedrill,venonat,tentacruel,pidgeotto,raichu,spearow}/*.c; cat splat.yaml configure.py tools/symbol_addrs*.txt 2>/dev/null) | md5sum)
if [ "$(cat .configured 2>/dev/null)" != "$key" ]; then
  rm -f .splache .configured          # splat's cache leaves symbols out of undefined_syms_auto.txt on a second run
  uv run configure.py > configure.log 2>&1 || { tr '\r' '\n' < configure.log | tail -5; exit 1; }
  echo "$key" > .configured
fi
rm -f build/pokemonsnap.z64               # never leave an old one to be taken for the new
uv run ninja -j${JOBS:-3} > ninja.log 2>&1; r=$?; [ $r = 0 ] || grep -v "error\.c" ninja.log | grep -m12 -i "FAILED\|error:\|undefined"; tail -2 ninja.log; exit $r
