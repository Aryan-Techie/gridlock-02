#!/bin/bash
# Starts the finished app in an emulator (a complete Android 14 whose graphics are done by the processor) and says whether it lives: tools/phone/emulator.sh app.apk
# Two starts of one app. The first has the old picture: a speed test of one place in the rich look, the title, in OPTIONS he chooses NEW PICTURE by thumb, the street, QUIT. The second has the new picture, because he has chosen it:
# a speed test of the same place, the title, the street, QUIT, and in the same moment he starts it once more.
# SYMBOLS=libgridlock.so with its symbols (build/android/x86_64) turns a crash into lines of the game. For GitHub's Linux machines or any with KVM and the Android SDK. Pictures and the log go to build/emulator. Every step has a
# time limit, and whatever happens the first start is told about in the notes of this step. What there is to say of the second one comes with a step of its own: tools/phone/emulator.sh notes new
O=build/emulator; mkdir -p "$O"
# GitHub keeps ten notes of every kind for a step, and 4096 letters of each. So a picture is made small enough for four of them (put together again: base64 -d), and the summary has two. What the speed test says and its page go
# out as "warnings", only because the notices are full. And that is why each of the two pictures has a step for its notes. A title ends at its first comma.
picture() { [ -s "$1" ] || return; local q; for q in 60 45 34 25 16 8; do convert "$1" -resize 512x -quality $q "$O/small.jpg" 2>/dev/null; [ "$(stat -c %s "$O/small.jpg")" -le 12000 ] && break; done; base64 -w0 "$O/small.jpg" | fold -w 4000 | awk -v k="${2:-notice}" -v t="$(basename "$1" .png)" '{print "::" k " title=picture " t " " NR "::" $0}'; }
notes() {  # $1: old or new. Ends well if that start lived, and with the new picture if he could choose it as well
  local s="$O/speed_$1.txt" k=error; [ -s "$s" ] && sed 's/%/%25/g' "$s" | head -c 3900 | awk -v n=$1 '{b=b $0 "%0A"} END{print "::warning title=speed test in the emulator with the " n " picture::" b}'
  picture "$O/speed_$1.png" warning; picture "$O/title_$1.png"; picture "$O/street_$1.png"; [ $1 = old ] || picture "$O/options.png" warning
  [ -f "$O/lives_$1" ] && k=notice
  sed 's/%/%25/g' "$O/summary_$1.txt" | awk -v k=$k -v p=$1 'function out(){if(b!=""&&++n<3)print "::" k " title=emulator with the " p " picture " n "::" b; b=""} {l=$0 "%0A"; if(length(b)+length(l)>3900)out(); b=b l} END{out()}'
  [ $k = notice ]
}
if [ "$1" = notes ]; then notes "$2"; exit $?; fi
A="$1"; SDK="${ANDROID_HOME:?}"; I="system-images;android-34;${IMAGE:-default};x86_64"; P=game.gridlock02; T0=$(date +%s); N=old
export PATH="$SDK/platform-tools:$SDK/emulator:$SDK/cmdline-tools/latest/bin:$PATH"; rm -f "$O"/lives_*; echo "it was never started" > "$O/summary_new.txt"; : > "$O/summary_old.txt"
say() { echo "$(($(date +%s) - T0)) s: $*" | cut -c1-400 | tee -a "$O/summary_$N.txt"; }
sh_() { timeout 20 adb shell "$@" 2>/dev/null | tr -d '\r'; }
shot() { timeout 90 adb exec-out screencap -p > "$O/$1.png"; }
trap 'notes old; exit $?' EXIT
# x and y as shares of 1000 of the picture. Its height is 720 units of the game's canvas, and what stands where on its pages is said in these: at() makes shares of them
tap() { sh_ input tap $((w * $1 / 1000)) $((h * $2 / 1000)); }
at() { local c=$((720 * w / h)) x=$1; [ "$x" -ge 0 ] || x=$((c + x)); tap $((x * 1000 / c)) $(($2 * 1000 / 720)); }  # x below nought: from the right
until_() { local i; for i in $(seq 1 "$2"); do grep -qE "$1" "$L" && return; [ "$i" -gt 5 ] && [ -z "$(sh_ pidof $P)" ] && return 1; sleep 3; done; return 1; }  # a word in the log, or the end of the app, or so many times three seconds
# The speed test before the game is played, as short as can be: whether its shaders get through the translator of a real Android, whether it comes to its end, and whether the button puts the results on the clipboard. How long it
# takes here says nothing.
speed() {
  if until_ "BENCH end|Fatal signal" 100 && grep -q "BENCH end" "$L"; then
    sleep 8; shot speed_$N; at -376 679; for i in $(seq 1 15); do grep -q "BENCH copied" "$L" && break; sleep 2; done  # COPY THE RESULTS
    at -130 679; sleep 15  # DONE
  else sh_ input keyevent 4; sleep 15; fi
  grep -oE "BENCH (offers|begin|lost|place|weight|pass|memory|copied|end).*" "$L" | cut -c7-420 > "$O/speed_$N.txt"
  say "speed test: $(grep -c "BENCH place" "$L") place measured, $(grep -c "BENCH lost" "$L") words or shaders lost, $(grep -oE "BENCH copied=.*" "$L" | tail -1 || true)$(grep -q "BENCH end" "$L" || echo " IT DID NOT GET TO ITS END")"
}
# OPTIONS, and there the line "Picture", until the log says that the new one is kept. Every tap changes it, and on a slow day one of them comes only after the next has been sent, or a window of the system swallows it: so what counts
# is the word that still stands there half a minute later. Then back to the title
choose() {
  local i k; at 144 456; sleep 20
  isnew() { grep "chosen for the next start" "$L" | tail -1 | grep -q "the new picture"; }
  for i in 1 2 3 4 5; do
    at 842 634; for k in $(seq 1 15); do isnew && break; sleep 3; done
    sleep 30; isnew && { : > "$O/chosen"; break; }
  done
  shot options; [ -f "$O/chosen" ] && say "NEW PICTURE was chosen by thumb, with $i taps" || say "THE NEW PICTURE COULD NOT BE CHOSEN by thumb"
  sh_ input keyevent 4; sleep 20
}
# He quits: BACK, QUIT, and once more, for it asks. $1: how long he waits in between. After the start with the old picture the app has to be gone then, because only a new one takes the picture he has chosen. After the one with the
# new picture he starts it again in the same moment, that is as soon as something else is in front, for before that nobody sees an icon he could tap; and it has to come up and to have that picture
leave() {
  local i n q="input tap $((w * 103 / (720 * w / h))) $((h * 452 / 720))"; rm -f "$O/left"; sh_ input keyevent 4; sleep $1; sh_ "$q"; sleep $1
  if [ $N = old ]; then
    sh_ "$q"; for i in $(seq 1 30); do [ -z "$(sh_ pidof $P)" ] && break; sleep 2; done
    [ -z "$(sh_ pidof $P)" ] && : > "$O/left" && say "QUIT has ended it" || say "QUIT DID NOT END IT"
  else
    timeout 60 adb shell "$q; for i in \$(seq 1 60); do dumpsys activity activities | grep -q 'topResumedActivity.*$P' || break; sleep .1; done; am start -n $P/android.app.NativeActivity" > "$O/again.txt" 2>&1; for i in $(seq 1 30); do n=$(grep -c "loaded in" "$L"); [ "$n" -gt 1 ] && break; sleep 3; done; sleep 10
    [ "$n" -gt 1 ] && [ -n "$(sh_ pidof $P)" ] && [ "$(grep -c "): the new picture" "$L")" -gt 1 ] && : > "$O/left" && say "he has quit and started it again at once: it is there, with the new picture" || say "HE HAS QUIT AND STARTED IT AGAIN AT ONCE, AND IT IS NOT THERE, or not with the new picture"
  fi
}
# One start of the app. $1: old or new, $2: the words for the speed test
start() {
  N=$1; L="$O/log_$N.txt"; : > "$O/summary_$N.txt"; timeout 10 adb logcat -c; timeout 1300 adb logcat -v time > "$L" 2>/dev/null & local l=$!
  timeout 60 adb shell am start -W -n $P/android.app.NativeActivity -e bench "$2" > "$O/start.txt" 2>&1; say "started with $2: $(grep -E 'Status|Error|TotalTime' "$O/start.txt" | tr '\n' ' ')"
  until_ "loaded in|has no OpenGL|taken away|Fatal signal" 150; say "$(grep -oE 'gridlock *\( *[0-9]+\): the (old|new) picture.*' "$L" | tail -1 | sed 's/^.*): //'), $(grep -E 'loaded in' "$L" | tail -1 | sed 's/^.*: //')"
  speed; sleep 20; shot title_$N; [ $N = new ] || choose
  tap 90 500; sleep ${STREET:-60}; shot street_$N
  sh_ dumpsys window windows | awk '/Window #/{on=/NativeActivity/} on' | grep -E "Window #|Frames|mAttrs|fl=|utout" | cut -c1-200 | head -8 > "$O/window.txt"; sh_ dumpsys window displays | grep -E "init=|cutout" | cut -c1-240 | head -3 >> "$O/window.txt"
  local live="$(sh_ pidof $P)"; [ -n "$live" ] && say "alive, $(sh_ dumpsys meminfo $P | grep -m1 -E 'TOTAL PSS|TOTAL')" || say "it is gone"
  say "Android found the game too slow $(grep -c "NOT RESPONDING" "$O/monitor.txt") times and was told to wait"
  [ -z "$live" ] || leave $([ $N = old ] && echo 15 || echo 5)
  kill $l 2>/dev/null; { echo "--- the window"; cat "$O/window.txt"; echo "--- what the app said"; grep -E "gridlock *\(" "$L" | grep -v "BENCH " | cut -c7-19,20- | sed 's/I\/gridlock *( *[0-9]*)//' | head -45; echo "--- what the system said"; n=$(grep -oE "gridlock *\( *[0-9]+" "$L" | tail -1 | grep -oE "[0-9]+$"); grep -E "F/DEBUG|F/libc|AndroidRuntime|/libEGL|/ANGLE|ANR in|ActivityManager.*(Reason|PID|Load|debugged)|Process $P .*died|lowmemorykiller|Zygote.* ${n:-none} |crash_dump|oom" "$L" | grep -vE " (x|r)[0-9a-z]+ +0[0-9a-f]{7}" | cut -c20- | head -50
    echo "--- its last words, whatever the tag"; grep -E "\( *${n:-none}\)" "$L" | tail -25 | cut -c7-; echo "--- the emulator itself"; grep -viE "^INFO.*(boot|snapshot)" "$O/emulator_$gpu.txt" | tail -25; sh_ dmesg 2>/dev/null | grep -iE "killed process|out of memory|segfault|traps:" | tail -5; } | cut -c1-260 >> "$O/summary_$N.txt"
  # where in the game: the crash speaks of places in the library, the symbols that were left out of the package turn them into lines
  if [ -f "$SYMBOLS" ]; then grep -oE "#[0-9]+ pc [0-9a-f]+ .*libgridlock.so" "$L" | awk '{print $3}' | head -24 | while read -r a; do echo "0x$a $("$(ls -d "$SDK"/ndk/*/toolchains/llvm/prebuilt/*/bin/llvm-symbolizer | sort -V | tail -1)" -e "$SYMBOLS" "0x$a" | paste -sd' ' | cut -c1-240)"; done >> "$O/summary_$N.txt"; fi
  sh_ am force-stop $P
  [ -n "$live" ] && [ -f "$O/left" ] && grep -q "loaded in" "$L" && grep -q "the $N picture" "$L" && grep -q "BENCH end" "$L" && [ $N = old -o -f "$O/chosen" ] && : > "$O/lives_$N" && say "the app started with the $N picture and lives"
}
# Android takes a chip that needs seconds for a picture for a broken one and lays "isn't responding" over the game. Every tap then hits that window and not the game, all pictures show it, and once
# the whole system went down over it. Whoever watches as a monitor is asked first: here he always says "wait". A crash goes its usual way ("c"), and so does the early warning, which knows no "wait".
patient() {
  local f="$O/answers"; rm -f "$f"; mkfifo "$f" || return
  adb shell am monitor < "$f" 2>&1 | tee "$O/monitor.txt" | while read -r q; do case "$q" in *ERROR*EARLY*|*ERROR*CRASHED*) sleep 1; echo c;; *ERROR*"NOT RESPONDING"*) sleep 1; echo w;; esac; done > "$f"
}
export ANDROID_AVD_HOME="$HOME/.android/avd"; mkdir -p "$ANDROID_AVD_HOME"  # both tools have their own idea of where devices live
[ -w /dev/kvm ] || sudo chmod 666 /dev/kvm; [ -w /dev/kvm ] || { say "no KVM on this machine"; exit; }
yes 2>/dev/null | timeout 420 sdkmanager --install emulator platform-tools "$I" > "$O/sdk.txt" 2>&1 || { say "no emulator: $(tail -2 "$O/sdk.txt" | tr '\n' ' ')"; exit; }
echo no | timeout 60 avdmanager create avd -f -n phone -k "$I" -d pixel_5 > "$O/avd.txt" 2>&1 || { say "no device: $(tail -2 "$O/avd.txt" | tr '\n' ' ')"; exit; }
B="$(emulator -version 2>/dev/null | head -1)"
for gpu in ${GPUS:-swangle_indirect}; do  # the other one, swiftshader_indirect, only has OpenGL ES 3.0
  N=old; emulator -avd phone -no-window -no-audio -no-boot-anim -no-snapshot -no-metrics -gpu $gpu -memory 4096 -cores 4 -skin 960x432 > "$O/emulator_$gpu.txt" 2>&1 & e=$!
  timeout 90 adb wait-for-device; for i in $(seq 1 120); do [ "$(sh_ getprop sys.boot_completed)" = 1 ] && break; kill -0 $e 2>/dev/null || break; sleep 2; done
  if [ "$(sh_ getprop sys.boot_completed)" != 1 ]; then say "$gpu: Android did not come up. $(grep -iE 'error|fatal|fail' "$O/emulator_$gpu.txt" | tail -3 | tr '\n' ' ')"; kill -9 $e 2>/dev/null; continue; fi
  H="$B $gpu: Android $(sh_ getprop ro.build.version.release) is up, OpenGL ES $(sh_ getprop ro.opengles.version), $(sh_ dumpsys SurfaceFlinger | grep -m1 GLES)"
  # No hint of the system in the pictures. And no judgement about speed: here the processor draws every picture, some seconds each, and with all its cores busy even the system's own threads are late
  sh_ settings put secure immersive_mode_confirmations confirmed; sh_ am set-debug-app --persistent $P
  H="$H; $(timeout 180 adb install -r "$A" 2>&1 | tail -1)"
  s=($(sh_ wm size | grep -oE "[0-9]+x[0-9]+" | tail -1 | tr x ' ')); w=$((s[0] > s[1] ? s[0] : s[1])); h=$((s[0] > s[1] ? s[1] : s[0]))
  patient & m=$!
  rm -f "$O/chosen"; start old old,look=rich,n=4,rounds=1,only=street; echo "$H" >> "$O/summary_old.txt"
  c=; [ -f "$O/chosen" ] || c=new,  # if he could not choose it, it is still worth a look
  start new ${c}n=4,rounds=1,only=street
  timeout 20 adb emu kill > /dev/null 2>&1; sleep 3; kill -9 $e 2>/dev/null; kill $m 2>/dev/null; wait $e $m 2>/dev/null; rm -f "$O/answers"
  [ -f "$O/lives_old" ] && exit
done
