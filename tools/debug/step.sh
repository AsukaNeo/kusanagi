#!/bin/sh
# step.sh <name> <press> [wait s]: append a live pad press, wait, grab one frame to shots/step/<name>.png
cd "$(dirname "$0")/../.."
mkdir -p shots/step shots/step/_t
[ -n "$2" ] && echo "$2" >> logs/pad.live
sleep "${3:-4}"
rm -f shots/step/_t/*.png
python tools/debug/grab.py shots/step/_t 1 0.5 >/dev/null 2>&1
mv -f "$(ls -t shots/step/_t/*.png | head -1)" "shots/step/$1.png"
python -c "
from PIL import Image
Image.open('shots/step/$1.png').convert('RGB').resize((480,360)).save('C:/Users/dgrah/AppData/Local/Temp/claude/s/655318574226/scratchpad/step.png')"
