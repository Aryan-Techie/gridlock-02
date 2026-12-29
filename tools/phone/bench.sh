#!/bin/bash
# The speed test of the game (shared/bench.inc) on a phone at the end of a cable: starts it without a touch of the screen, waits, fetches what it says and compares that
# with an earlier run of the same kind. About a minute and a half with the start of the game. Needs adb and Python; works on Linux and in Git Bash.
#   bash tools/phone/bench.sh                            the short form, with the game that is on the phone
#   bash tools/phone/bench.sh new                        with the picture of the phone's own renderer, "old" with that of the PC's; without either the one that is chosen on the phone
#   bash tools/phone/bench.sh build                      builds the app first and installs it; "install" only installs what is built
#   bash tools/phone/bench.sh long only=street+rain      all other words go to the test, which explains them at the top of shared/bench.inc
#   ... runs=3        three times, with the spread between them
#   ... with=file     compares with that run, not with the last one that had the same settings
#   ... counters      reads the counters of the graphics chip as well, see tools/phone/counters.py
#   ... cool=40       waits before every run until the graphics chip is not warmer than that
#   ... stay          leaves the page with the results on the screen
# Every run stays in work/bench: the lines of the test, a picture of its page, and the counters.
set -e; cd "$(dirname "$0")/../.."; export MSYS_NO_PATHCONV=1; P=game.gridlock02; D=work/bench; mkdir -p "$D"
RUNS=1; WITH=; COUNT=; COOL=; STAY=; WORDS=()
for w in "$@"; do case $w in
  build) ANDROID_HOME="${ANDROID_HOME:-${LOCALAPPDATA:+$(cygpath -u "$LOCALAPPDATA")/Android/Sdk}}" bash android/build.sh; I=1 ;;
  install) I=1 ;; runs=*) RUNS=${w#*=} ;; with=*) WITH=${w#*=} ;; counters) COUNT=1 ;; cool=*) COOL=${w#*=} ;; stay) STAY=1 ;; *) WORDS+=("$w") ;; esac; done
for PY in python3 python; do "$PY" -c "" 2>/dev/null && break; done
[ "$(adb devices | grep -c 'device$')" = 1 ] || { echo "there must be one phone at the cable, and it must have allowed this computer"; exit 1; }
[ -z "$I" ] || adb install -r build/gridlock02.apk | tail -1
heat() { adb shell dumpsys thermalservice | tr -d '\r' | sed -n '/Current temperatures/,$p' | sed -n 's/.*mValue=\([0-9.]*\), mType=[0-9]*, mName=\(GPU\|SKIN\|BATTERY\),.*/\2=\1/p' | sort -u -t= -k1,1 | tr '\n' ' '; }
front() { adb shell dumpsys window | grep mCurrentFocus; }
WORDS=$(IFS=,; echo "${WORDS[*]:-short}"); LOGS=()
for ((r = 1; r <= RUNS; r++)); do
  case "$(front)" in *auncher*|*$P*) ;; *) echo "somebody is using the phone: $(front)"; exit 1 ;; esac
  while [ -n "$COOL" ] && t=$(heat | sed -n 's/.*GPU=\([0-9]*\).*/\1/p') && [ -n "$t" ] && [ "$t" -gt "$COOL" ]; do echo "the chip has $t degrees, waiting"; sleep 10; done
  F="$D/$(date +%m%d-%H%M%S)"; L="$F.log"; T=$(adb shell "date '+%m-%d %H:%M:%S.000'" | tr -d '\r')
  { echo "words $WORDS"; echo "heat before $(heat)"; } > "$L"
  adb shell am start -S -n $P/android.app.NativeActivity -e bench "$WORDS" >/dev/null
  adb logcat -v time -T "$T" -s 'gridlock:*' 'DEBUG:*' >> "$L" & CAT=$!; trap 'kill $CAT 2>/dev/null' EXIT
  until grep -qE 'loading [5-9].%|BENCH begin' "$L"; do sleep 1; adb shell pidof $P >/dev/null || { echo "the game has ended by itself, see $L"; exit 1; }; done
  [ -z "$COUNT" ] || "$PY" tools/phone/counters.py record "$F.pb" 1500 & REC=$!
  echo "run $r of $RUNS: $WORDS, into $L"
  until grep -q 'BENCH end' "$L"; do sleep 1; adb shell pidof $P >/dev/null || { echo "the game has ended by itself, see $L"; exit 1; }; done
  sleep 1; case "$(front)" in *$P*) adb exec-out screencap -p > "$F.png" ;; esac
  [ -z "$COUNT" ] || "$PY" tools/phone/counters.py stop; wait $REC
  { echo "heat after $(heat)"; adb shell dumpsys meminfo $P | tr -d '\r' | sed -n '/Pss/,/TOTAL PSS/s/^/meminfo /p'; } >> "$L"; kill $CAT 2>/dev/null || true; trap - EXIT
  [ -n "$STAY" ] && [ "$r" = "$RUNS" ] || adb shell am force-stop $P
  LOGS+=("$L")
done
"$PY" tools/phone/bench.py "${LOGS[@]}" ${WITH:+with "$WITH"}
[ -z "$COUNT" ] || for L in "${LOGS[@]}"; do echo; "$PY" tools/phone/counters.py read "${L%.log}.pb" "$L"; done
