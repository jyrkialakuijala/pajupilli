#!/bin/bash
# Makes the page's two oil paintings, still.webp and curtain.webp: scene.cc and curtain.svg give what is to be painted, and ~/oil-painting paints it,
# stroke by stroke. paint.sh FOLDER (for what is in between). Three to four minutes on one core at the lowest priority.
set -e
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; to=$(cd "$1" && pwd); export OMP_NUM_THREADS=${THREADS:-1} PYTHONDONTWRITEBYTECODE=1
nice -n 19 g++ -O3 -march=native -ffast-math -std=c++20 -o "$to/scene" "$here/scene.cc"
google-chrome --headless=new --disable-gpu --no-first-run --user-data-dir="$to/chrome" --window-size=640,2000 --screenshot="$to/curtain.png" "file://$here/curtain.svg"
nice -n 19 "$to/scene" "$to/still.ppm" 700 5; nice -n 19 "$to/scene" "$to/guide.ppm" 700 0; for f in still guide; do convert "$to/$f.ppm" "$to/$f.png"; done
nice -n 19 python3 "$here/oil.py" "$to/curtain.png" flat --style baroque --rows 1000 --height 0.8 --strokes 3000 --out "$to/oil_curtain"
nice -n 19 python3 "$here/oil.py" "$to/still.png" "$to/guide.png" --style baroque --rows 760 --height 0.6 --strokes 7000 --depth 0 --out "$to/oil_still"
convert "$to/oil_still/painting.png" -quality 84 "$here/still.webp"; convert "$to/oil_curtain/painting.png" -quality 82 "$here/curtain.webp"
