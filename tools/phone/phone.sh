#!/bin/bash
# The Android app on Linux: builds android/app.cpp and the game as for a phone, then tools/phone/phone.cpp treats it like Android does (start upright, turn, tap, pause, take the screen away, another size, headphones
# out, gamepad, close) and says what went wrong: six starts of one app, six minutes. The first has the old picture, and in it he chooses the new one; the second has the new picture and goes through all of it again; the third
# dies while it loads; the fourth has the old one again and says so; in the fifth he leaves from the title at once; from the sixth the graphics chip is taken away. Pictures go to work/lab-pics. Needs clang, Mesa's EGL and an X
# server without a screen:
#   sudo apt install clang libegl1 libgl1-mesa-dri libx11-dev xvfb fonts-liberation fonts-dejavu && Xvfb :9 -screen 0 1700x1000x24 &
#   DISPLAY=:9 bash tools/phone/phone.sh           PHONE_SIZE=960x432 the screen   PHONE_O=1 optimisation   PHONE_F="-fsanitize=thread"   PHONE_B=1 build only
#   bash tools/phone/phone.sh new                  one of these starts (old, new, refused, after, quits, lost) with what the ones before it have left; "old" begins with nothing
#   bash tools/phone/phone.sh govern               how the resolution settles on eight made-up phones
set -e -o pipefail; cd "$(dirname "$0")/../.."; O="${PHONE_O:-1}"; D="$PWD/work/phone"; B="$D/o$O${PHONE_F:+-x}"; mkdir -p "$B" "$D/assets" work/lab-pics; export DISPLAY="${DISPLAY:-:9}"
# Android's own headers, as Ubuntu packs them (they are not part of this repository)
if [ ! -f "$D/deb/usr/include/android/android/native_activity.h" ]; then
  mkdir -p "$D/deb" "$D/dl"; (cd "$D/dl" && apt-get download android-platform-frameworks-native-headers android-libnativehelper-dev android-liblog-dev libegl-dev libgles-dev)
  for f in "$D"/dl/*.deb; do dpkg-deb -x "$f" "$D/deb"; done
fi
mkdir -p "$D/inc"; for q in android/android android/jni.h EGL; do [ ! -e "$D/deb/usr/include/$q" ] || ln -sfn "$D/deb/usr/include/$q" "$D/inc/$(basename $q)"; done
ln -sfn "$D/deb/usr/include/android/log.h" "$D/deb/usr/include/android/android/log.h"; ln -sfn "$D/deb/usr/include/android/log" "$D/deb/usr/include/android/android/log"
F="-std=c++17 -O$O -g1 -march=x86-64-v3 -fsigned-char -D__ANDROID__ -D__ANDROID_API_T__=33 -D__RENAME_IF_FILE_OFFSET64(x)= -D__INTRODUCED_IN(x)= -D__DEPRECATED_IN(x)= -Iwindows -Itools/phone/include -isystem $D/inc $PHONE_F"
old() { local t="$1" f; shift; [ -f "$t" ] || return 0; for f in "$@"; do [ "$f" -nt "$t" ] && return 0; done; return 1; }
S="shared/platform_api.h android/platform.h windows/gl_names.h windows/gl_functions.inc"
if old "$B/platform.o" android/platform.cpp android/truetype.inc shared/*.inc $S; then clang++ $F -c android/platform.cpp -o "$B/platform.o" & fi
if old "$B/es.o" android/es.cpp $S; then clang++ $F -c android/es.cpp -o "$B/es.o" & fi
if old "$B/app.o" android/app.cpp tools/phone/include/*/*.h $S; then clang++ $F -Wall -Wextra -c android/app.cpp -o "$B/app.o" & fi
if old "$B/phone.o" gridlock.cpp shared/*.inc android/*.inc tools/phone/*.cpp tools/phone/*.inc tools/lab/png.inc $S; then echo "building ..." >&2; rm -f "$B/phone.o"; clang++ $F -w -ferror-limit=8 -c tools/phone/phone.cpp -o "$B/phone.o"; fi
wait
if old "$B/phone" "$B"/*.o; then rm -f "$B/phone"; clang++ $F "$B/phone.o" "$B/platform.o" "$B/es.o" "$B/app.o" -o "$B/phone" -l:libEGL.so.1 -lX11 -lpthread -ldl; fi
[ -z "$PHONE_B" ] || exit 0
ln -sf "$PWD/voices/voices.pak" "$PWD/sounds/sounds.pak" "$D/assets/"
[ "$1" != govern ] || exec "$B/phone" govern
wrong=; S="$D/data/Library/Application Support/GRIDLOCK 02"
for one in ${*:-old new refused after quits lost}; do
  [ $one != old ] || rm -rf "$D/data"
  echo "--- the start \"$one\""; r=0; rm -f "$D/$one.message"; "$B/phone" $one 2>&1 | tee "$D/$one.txt" || r=${PIPESTATUS[0]}
  case $one in
    refused) [ "$r" = 1 ] && grep -q 'log: The shader "phone cut far" does not compile' "$D/$one.txt" && [ -f "$S/picture.trying" ] && echo "        ok    it ended by itself, with a word" || wrong="$wrong $one" ;;
    lost) [ "$r" = 1 ] && grep -q 'log: The graphics chip was taken away' "$D/$one.txt" && [ "$(cat "$S/picture.txt")" = new ] && [ ! -f "$S/picture.trying" ] && echo "        ok    it ended with a word, and the next start will have the new picture as well" || wrong="$wrong $one" ;;
    *) grep -q "  all good$" "$D/$one.txt" && ! grep -q " WRONG" "$D/$one.txt" || wrong="$wrong $one" ;;
  esac
  # What he has copied is read as it will be read when it has come in a message. Beside it lies a table that is none of the speed test's
  if [ -f "$D/$one.message" ]; then
    echo "place  in some other table" > "$D/other.log"
    python3 tools/phone/bench.py "$D/$one.message" > "$D/$one.table" 2>&1 && grep -qE "^(1\. )?(NEW|OLD) PICTURE\. " "$D/$one.table" && echo "        ok    the results he has copied can be read" || { tail -2 "$D/$one.table"; wrong="$wrong $one"; }
  fi
done
[ -z "$wrong" ] && echo "phone.sh: all good" || { echo "phone.sh: WRONG in$wrong"; exit 1; }
