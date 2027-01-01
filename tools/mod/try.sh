#!/bin/bash
# try.sh <script> <new folder> [cols]: builds the Beach test ROM, checks nothing moved, plays the script into a folder
# that must not exist yet, makes sheet.png there. NOBUILD=1: plays the last one built. SECS: play time limit.
cd "$(dirname "$0")/.."
mkdir "$2" || exit 1
mkdir "$2/st"
if [ -z "$NOBUILD" ]; then
  timeout 100 ./tools/build.sh test > "$2/build.txt" 2>&1; grep -i "error" test-build/ninja.log | grep -v "error.c"
  grep "\(krabby\|added\|ponyta\|cubone\|abra\|beedrill\|venonat\|tentacruel\|pidgeotto\|raichu\|spearow\).*No prototype" test-build/ninja.log && exit 1   # floats would arrive as garbage
  python3 tools/check_moves.py test-build/build/pokemonsnap.map | tail -1
  python3 tools/unlock.py test-build/build/pokemonsnap.z64 test-build/build/pokemonsnap.map test-build/build/unlocked.z64
  python3 tools/finish_rom.py test-build/build/unlocked.z64 test-build/beach-test.z64
fi
EMU_SET="Core[SaveStatePath]=$(realpath "$2")/st/" timeout ${SECS:-75} python3 tools/emu_drive.py test-build/beach-test.z64 "$1" "$2" > /dev/null
python3 - "$2" ${3:-3} <<'P'
import glob,sys
from PIL import Image
f=sorted(glob.glob(sys.argv[1]+'/*.png')); c=int(sys.argv[2])
o=Image.new('RGB',(c*640,(len(f)+c-1)//c*480))
for i,p in enumerate(f): o.paste(Image.open(p).convert('RGB').resize((640,480)),(i%c*640,i//c*480))
o.resize((1920,o.height*1920//o.width)).save(sys.argv[1]+'/sheet.png')
P
