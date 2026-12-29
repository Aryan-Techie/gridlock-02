#!/bin/bash
# Every shader as a phone gets it, those of the game, those of the phone's renderer and those of the looks of the speed test: translated by android/es.cpp, compiled by Mesa's OpenGL ES driver, written down by the lab as that
# driver got them, and compiled once more by the reference compiler (apt install glslang-tools).
#   bash tools/shaders/es_check.sh        a device with every extension, the owner's phone at LOW, then one with nothing beyond the standard
cd "$(dirname "$0")/../.." || exit 1; LAB_B=1 bash tools/lab/lab.sh || exit 1; bad=0; export LAB_ES=1 LAB_SIZE=64x64 LAB_SAY=1
for device in all phone bare; do
  D=$(mktemp -d); unset GRIDLOCK_NO_EXT GRIDLOCK_EXT; export LAB_TIER=1; n=0
  [ $device != bare ] || export GRIDLOCK_NO_EXT=1
  [ $device != phone ] || export LAB_TIER=0 GRIDLOCK_EXT=docs/reports/phone/gl-extensions-of-the-phone.txt
  for own in "" 1; do GRIDLOCK_PHONE=$own bash tools/lab/lab.sh shaders "$D" >> "$D/said" 2>&1 || bad=1; done; grep -E "ES 3|failed|error|lost|cannot|texts" "$D/said"; rm "$D/said"
  while read -r f; do
    sed -i '/GL_EXT_clip_cull_distance/d; s/gl_ClipDistance\[0\]=[^;]*;//' "$f"  # the reference compiler does not know this one, the driver above does
    o=$(glslangValidator "$f" 2>&1) && n=$((n+1)) || { bad=1; echo "$f"; echo "$o" | grep ERROR | head -4; }
  done < <(find "$D" -name '*.frag' -o -name '*.vert')
  echo "$device: $n of $(find "$D" -type f | wc -l) shaders ok"; [ $bad = 0 ] && rm -r "$D"
done; [ $bad = 0 ] && echo "all good"; exit $bad
