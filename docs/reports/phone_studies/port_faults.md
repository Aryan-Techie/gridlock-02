# Faults of the Android port, found by reading

State read: branch `phone`, commit 8bf6db1. Nothing was built or run. "Certain" means: certain from the code, not seen on a phone.
Order: what a player suffers most comes first.

## 1. After a change of the screen's beat the game runs at 30 pictures, or goes soft and then runs at 30
- Where: `android/window.inc`, `Window::run` (`gov.every = gov.least = gwHz() > 100 ? 2 : 1`, once after loading); `android/app.cpp`, `fullScreen` (writes `app.hz` on every resume and focus); `android/governor.inc`, `step`.
- What happens, 120 to 60 (battery saver, heat): `every` and `least` stay 2. Two beats of 60 are 30 pictures a second, until the app is closed. The governor only goes back to `least`.
- What happens, 60 to 120 (started with battery saver on): `every` and `least` stay 1. The aim becomes 8.3 ms. The governor lowers the picture to 55 %, then `lite`, then its loop `while (beat * every < 30) every++` jumps to 30 pictures. 60 is never tried.
- How sure: certain for the logic. Likely in daily use, because the battery saver of many phones sets 60 Hz.
- Test: make `BEAT` in `tools/phone/system.inc` a variable, load at 120, set 60, call `onWindowFocusChanged` 0 and 1, count `window.pictures` for two seconds. Expected 120, today 60. The same from 60 to 120, and in `phone.sh govern` a phone that changes its beat.
- Repair: the governor should keep a goal in milliseconds (16.7), not in beats. When `gwHz()` changes, work out `least` and `every` anew and forget `roof`, `slow`, `quick`. The step after `lite` goes to the next whole number of beats, not straight to 30.

## 2. A gamepad that goes away with the stick pushed leaves the hero running, and the buttons on the screen do not come back
- Where: `android/app.cpp`, `take` (joystick branch does not look at the action) and `act`; `shared/gamepad.inc`, `frame`.
- What happens: `gwPad.lx` and the rest keep their last value. Nothing sets them to zero, not even `Gamepad::none`. While the sum is above .3 every picture sets `gPad = true, gTouch = false`, and `Window::picture` then switches `touch.on` off. An empty battery of the pad: the hero runs on, touching does not help, only closing the app does.
- How sure: certain that nothing resets the values. Likely that Android sends no zero position.
- Test: `stick(0, -1)`, then a joystick event with `ACTION_CANCEL` and the same axes, then a tap. `gTouch` must be true and `hero.p` must rest.
- Seen on 29 December (`phone.sh`, slow pictures): the same with a button. A finger that lands before the picture after a press of B leaves the key of B held down, and the next BACK does nothing. `Gamepad::frame` returns before it lets go when `gPad` is false. It has to give back what it held, but not what the keyboard holds as well.
- Repair: a cancelled joystick event means everything zero. A finger on the glass zeroes `gwPad`. `gPad` is switched on by a change of the pad, not by a value that stands. Also zero it on AWAY.

## 3. A shader that a driver refuses, or a lost graphics chip, ends the app without a word
(Half repaired for the new picture on 29 December: the start after one that ended so takes the old picture and says why, `Choice` in `gridlock.cpp`. `phone.sh` plays both cases. Nothing is saved before the end yet, and the old picture still says nothing.)
- Where: `gridlock.cpp`, `giveUp`, `compileStage`, `makeProg`; `android/app.cpp`, `gwFail`, `gwSwap`.
- What happens: `gwFail` writes to the log and calls `_exit(1)`. The player sees the app close during loading, each time again. With a lost context in play it closes in the street, and the game since the last save is gone, because `_exit` runs no `saves.quit()`.
- How sure: certain. Which chips refuse a shader nobody knows yet: only Mali-G615 and Mesa have seen them.
- Test: `GRIDLOCK_EXT` and a shader text broken on purpose through the lab; for the loss an `eglSwapBuffers` of the stand-in that answers false with `EGL_CONTEXT_LOST`.
- Repair: write the text to a file in the app's folder and show it at the next start with a plain page (`ANativeWindow_lock`, no OpenGL needed). Save before leaving. A program that is only an ornament (glare, reflections) should be left out when refused, not end the game. After a loss restart the activity instead of ending it.

## 4. Nobody asks whether a target could be made
(Repaired for the new picture on 29 December: `Pocket::init` makes a small target first and falls back to one sample, `Game::proof` looks at the first picture. The old picture still asks nobody.)
- Where: `gridlock.cpp` never calls `glCheckFramebufferStatus` or `glGetError`; `android/es.cpp`, `look`, finds `has.half` and never uses it; `has.samples` is asked for `GL_RGBA16F` alone and used for every format.
- What happens: on a chip that cannot draw to half floats, or not with four samples to R11F_G11F_B10F or depth, the picture is black or full of rubbish while sound and touch go on. There is no line in the log.
- How sure: certain that nothing checks. Suspicion which chips are hit.
- Test: `GRIDLOCK_EXT` with a list without `EXT_color_buffer_*` must end in a message or a fallback.
- Repair: check once after every (re)making of targets. Try again with fewer samples, then with RGBA8. Ask for samples by format.

## 5. Sound that cannot be opened again at once stays silent until the app is closed
- Where: `android/app.cpp`, `openSpeaker`, `sound`.
- What happens: when headphones go, `lost` is taken back, the old stream closed and one try made. If that try fails, `s` is null, and nothing tries again. At the start it is the same. The return value of `requestStart` is not looked at either.
- How sure: certain for the code. Likely while a route changes (Bluetooth, a call).
- Test: let `AAudioStreamBuilder_openStream` of the stand-in fail once after the error callback; `gSpeaker.samples` must grow again within two seconds.
- Repair: while `s` is null and the game is in front, try again twice a second.

## 6. The game plays on over a call and over the player's own music
- Where: `android/app.cpp`: audio focus is never asked for.
- What happens: a call that rings or is taken in a small window does not stop the game's music. Music from another app and the game play at once.
- How sure: certain that the code does not ask.
- Repair: `AudioManager.requestAudioFocus` through JNI on resume, give it back on pause; no listener is needed for the rest because the pause stops the stream.

## 7. Crackling when the mixer is late, and it never gets better
- Where: `android/app.cpp`, `openSpeaker`: three bursts, `LOW_LATENCY`, 44,100 a second.
- What happens: three bursts are 6 to 15 ms. A phone that is late once crackles again and again; nobody reads `AAudioStream_getXRunCount`. Phones run at 48,000, so the system must convert, which can cost the quick way.
- How sure: likely.
- Test: the stand-in counts a callback that takes longer than the buffer, and answers it in `getXRunCount`.
- Repair: read the count once a second and enlarge the buffer by a burst each time it has grown.

## 8. A screen that is taken away in the moment it is given can crash the app
- Where: `android/app.cpp`, `gwPump` and `onWindowGone`.
- What happens: `gwPump` copies `app.win` under the lock and works with it after the lock is let go. `app.mine` is set only after `takeWindow`. `onWindowGone` waits for `!app.mine`, finds it null, returns at once, and the system frees the window while `eglCreateWindowSurface` uses it.
- How sure: certain by reading, seldom in use.
- Test: `window(true)` and at once `window(false)`, two hundred times, with `PHONE_F=-fsanitize=thread`.
- Repair: set `app.mine = w` in the same locked part that reads `app.win`, or hold the window with `ANativeWindow_acquire`.

## 9. Leaving with Back and starting again at once: black, then gone
(Repaired on 29 December, because whoever changes the picture does just that: the process ends in `onPause` once he has quit. `phone.sh` and the emulator press QUIT, and the emulator starts the app again in the same moment.)
- Where: `android/app.cpp`, `body`, `ANativeActivity_onCreate` (`if (app.running) return`), `onDestroy`.
- What happens: Back on the title ends the game's thread. If the player taps the icon before the old activity is destroyed, a new one comes up in the same process. No thread draws for it, then `onDestroy` of the old one calls `_exit(0)` and takes the new one along.
- How sure: certain for the code, seldom.
- Repair: when `app.over` is set, end the process in `onPause`/`onStop` of the finishing activity, before a new one can come.

## 10. An update that will not install, and the saved game lost
- Where: `.github/workflows/android.yml` (debug key in a cache), `android/build.sh`, manifest `versionCode="1"`.
- What happens: a cache can vanish and is not shared between side branches. Then a new key is made, the phone refuses the new app over the old one, and the player must remove the old one with its saves.
- Repair: a key of our own in the secrets of the repository (`KEY`, `KEYPASS` exist already), `versionCode` counted up by the build.

## 11. On a phone whose graphics chip has a clock the old picture gets sharper in the pause and on the title
(Found and repaired on 29 December.)
- Where: `Renderer::pace` in `gridlock.cpp`, `R.budget` in `android/window.inc`.
- What happened: the PC's own governor was to be off and had only got a huge budget. So it never went down, but every 240 pictures it went up one step and switched `lite` off. In play the phone's governor overwrote that at once; in the pause and on the title nobody did, the resolution crept up to all lines, and jumped back with the next picture of play. In the speed test the piece `lite` could end in the middle of a turn.
- Which phones: those with `GL_EXT_disjoint_timer_query`. The owner's has none. The new picture never asks that clock.
- Now: a budget of 0 means that somebody else looks after the resolution. `suite bench` holds it, and `phone.sh` had shown it: in one of eight runs the paused picture was not the same when the screen came back.
