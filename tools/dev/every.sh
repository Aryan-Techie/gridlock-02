#!/bin/bash
# every.sh <lab program> <folder> [modes] [times] [names]: the pictures of "lab every" from one program, small, on all cores at once. modes: high medium low es (Low as a phone draws it);
# times: hour, r, rain. For a change that nobody must see: this with a copy of the lab made before the change and with the one after it, then "python3 tools/dev/same.py a b". All sixteen
# sets are 516 pictures and take 25 minutes on four cores; "high es" "15r0 22r1" is enough between two small steps. __DATE__ stands on the title page, so build both on the same day
# or with the same SOURCE_DATE_EPOCH. One program twice gives the same pictures: whatever differs is the change. Programs from before this line was written still differ from themselves in the chase, its tape and the title.
cd "$(dirname "$0")/../.." || exit 1
L=$(realpath "$1"); O=$2; M=${3:-"high medium low es"}; T=${4:-"15r0 19.2r0 22r0 15r1"}; export WHAT="${*:5}"
export GRIDLOCK_ROOT="$PWD" LAB_SIZE=${LAB_SIZE:-480x216} LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=1
for m in $M; do for t in $T; do echo "$m $t"; done; done | xargs -P "$(nproc)" -L 1 bash -c '
  m=$2; t=$3; d=$1/$m-$t; mkdir -p "$d"; unset LAB_ES; case $m in high) T=2;; medium) T=1;; low) T=0;; es) T=0; export LAB_ES=1;; esac
  LAB_TIER=$T LAB_PICS=$d "$0" every ${t%r*} ${t#*r} $WHAT > "$d/log.txt" 2>&1 || echo "$m $t ended with $?"' "$L" "$O"
grep -l "OpenGL error" "$O"/*/log.txt; echo "$(find "$O" -name '*.png' | wc -l) pictures in $O"
