# Even pictures, steady resolution, a cool phone

Study by reading, 28 December 2026. Nothing was built, run or measured. **[S]** a source says it, address beside it. **[R]** read in the code. **[M]** measured in the reports. **[C]** concluded. **[G]** guess.
A *beat* is one refresh of the screen (8.33 ms at 120 Hz). Aim: a picture every second beat.

## 0. What matters most

1. **The governor cannot tell the graphics chip from the processor.** `Window::picture` gives it the plain clock time from the start of the picture to the end of `game.draw` [R]. The first drawing of a picture waits there for a free buffer [S1]. So a phone whose chip is too slow looks like one whose processor is too slow. The governor then switches to `lite` and to 30 a second and leaves the resolution alone [C].
2. **It puts up with one late picture in five for ever.** A picture 25 ms long adds 25 to `slow`, a good one takes 6.7 away. Below 21 % late pictures `slow` never reaches 260 [C from R]. That is twelve hitches a second without any answer.
3. **It finds the limit only by stumbling.** It has no time from the graphics chip, so every try upwards ends in at least 260 ms of late pictures [R]. Every step also makes all targets anew (`R.resize`) [R], a hitch of its own [G].
4. **The way back is closed.** From 30 to 60, and out of `lite`, needs 100 % lines and a drawing thread below 40 % of the goal, 6.7 ms at 60 [R]. That thread needs 13 to 15 ms [M]. So `lite` never ends on this phone [C].
5. **The cure is small.** Two measured times for each picture (processor work, graphics work by fence), one clock that is handed on (the moment the picture is meant to appear), `eglPresentationTimeANDROID`, `ANativeWindow_setFrameRate(60)`, and fixed steps of resolution made at the start. About 200 lines, no library.

## 1. How it is today [R]

One drawing thread does everything: `gwPump` (touches, beat) -> `Game::advance` (steps) -> `draw` -> `gov.step` -> `gwSwap`.

| Who waits | Where | For what |
|---|---|---|
| drawing thread | `gwSwap`, `gwSleep(app.due - t)`, only when `every > 1` | the middle between two beats, so that a small delay does not move the picture to the wrong one |
| drawing thread | `eglSwapBuffers` | by default until the chip has finished the picture before [S1] |
| drawing thread | first drawing into the window | a free buffer [S1]. This lies inside the time the governor calls processor |
| drawing thread | `Crew::share`, `done.wait` | the last of its three helpers |
| helpers | `Crew::wait` | the next piece |
| system's thread | `onNativeWindow...` | the game to let go of the window |

**Pictures on their way:** nobody counts or limits them. The system's own brake holds: one being drawn by the processor, one at the chip, one waiting or shown [C from S1]. There is no fence, no presentation time, no `setFrameRate`.

**The beat.** `onBeat` notes the time of a screen beat, but it runs only when `gwPump` looks, once a picture. Only its phase is used, so its age does no harm while `app.hz` is right [C]. `app.hz` is read from `getRefreshRate` on resume and on focus only. If the phone goes from 120 to 60 Hz while playing (heat, battery saver), the game does not hear of it, and `gov.every` stays 2 [C].

**90 Hz.** `every = least = gwHz() > 100 ? 2 : 1`. A 90 Hz phone is therefore driven at 90 pictures a second, against the comment beside it.

**The game's clock.** `Pacer::step` rounds the time between two *starts* to whole beats and pays the rest back at 5 %. If the starts are more than .22 beats off on average (1.8 ms at 120 Hz) it gives up and hands on the bare time, and everything that moves trembles. Above 50 ms it returns 50 ms: at 8 to 12 pictures a second the game runs at half speed.

**The governor's numbers**

| Number | Meaning | What follows [C] |
|---|---|---|
| `ms > goal * 1.35` | late | at 120 Hz one missed beat (25 ms) counts, a trembling start of more than 5.8 ms counts too |
| `slow > 260`, minus 40 % of each good picture | go down | deaf below 21 % late (120 Hz) or 17 % (60 Hz) |
| step down 8 to 20 % of the lines, `rest` 600 ms | | from 80 to 55 % in two or three steps, about 2 to 4 s after the first 2.5 s |
| `quick > 5000`, a late one costs 25 times itself | go up by 7 % | one step in 5.6 s at best; one late picture costs 625 ms |
| `roof * .90`, `pause` 60 s, doubled up to 600 s | remembers what was too much | the swing gets rarer but never stops: each try is a stumble |
| `work > goal * .88` | "the processor is late" | wrong whenever the chip holds the thread up, see 0.1 |
| only in PLAY and REPLAY | | title, pause and map run at 80 % without any care: 8 to 9 a second [M] |

## 2. How it should be done

| Tool | From | What the source says | Use |
|---|---|---|---|
| `AChoreographer_postFrameCallback64` | 10 (API 29) | the older one is deprecated; 24 has the older one [S2] | beat for Android 8 to 12; on 64 bit both are the same width [C] |
| `AChoreographer_postVsyncCallback` | 13 (33) | gives several timelines, each with deadline and expected time of showing; "This time should be used to advance any animation clocks" [S2] | the best clock |
| `registerRefreshRateCallback` | 11 (30) | told on every change of the rate [S2] | ends the deafness of `app.hz` |
| `ANativeWindow_setFrameRate(w, 60, DEFAULT)` | 11 (30) | DEFAULT is for games; no promise; may choose a multiple (120 for 60); then give presentation times; call it once, not often [S3, S4] | saves power, ends 90 Hz pull-down |
| `eglPresentationTimeANDROID` | extension, ask for it | stops the system from showing a picture too early [S4, S5] | on every picture, all versions |
| `eglSwapInterval` | all | the code says that phones do not keep to 2 [R]; no source found | stays 1 |
| `setProducerThrottlingEnabled` | API 37 | today `eglSwapBuffers` stalls until the previous picture is finished; off is "more correct" [S1] | later |

**The library (Swappy)** does four things [S5]: beat from Choreographer; presentation time, so that short pictures are not shown early; fences, so that the queue does not fill after a long one; choice of interval and screen rate from the measured times. Google recommends to begin with its automatic modes off. Its own code could not be read here (host refused). All four can be written by us [C]:

| Part | Lines [G] |
|---|---|
| clock: beat, rate, next time of showing (13+: timelines, else beat + period) | 45 |
| fence per picture, looked at without waiting; wait only when two are open | 30 |
| presentation time and `setFrameRate`, found with `dlsym` / `eglGetProcAddress` | 25 |
| counting: which picture was shown when (`eglGetFrameTimestampsANDROID` where it exists) | 30 |

## 3. Threads

**Today [R]:** no thread sets a priority, a core or a hint. On eight cores there are: the drawing thread (also does all steps of the world), 3 helpers for the picture (`crew.begin`), 5 workers for tiles (`min(6, cores - 3)`), the radio, the pen for saves, the listener for touches, the system's sound thread. The five tile workers fight with the drawing thread as its equals.

| Thread | What to do | Android |
|---|---|---|
| drawing | one hint session together with the 3 helpers, target 80 % of the picture's time, report the measured work of each picture | hints 12 (31) in Java, 13 (33) in C [S6] |
| | nice -4 if the system allows it, else 0 | all [G: not every phone allows it] |
| helpers | the same session: the drawing thread waits for them | same |
| steps of the world | stay where they are for now. A thread of its own pays only if the picture is drawn from the finished `Snap` of the step before; that costs one picture of delay | - |
| tile workers | nice 10, two instead of five while playing, all while loading | all |
| radio | sleeps 8 ms and looks again, 125 times a second, although its queue holds 3.7 s of music (160 x 1024). 250 ms is enough | all |
| sound | never touch, never lock in it; the system gives it its priority. Buffer stays three bursts | 8 (26) |

- **No binding to cores.** Google: use hints "rather than setting CPU core affinity manually"; phones often ignore it, and forcing big cores drains and heats [S7, S8].
- The hint session must be thrown away and made anew when a thread is added before 14 (`setThreads` later) [G on the version: the page read gives none].
- What is reported must not contain waiting, or the system raises the clock for nothing and warms the phone [C]. This is the same number the governor needs.
- Without hints (8 to 12, or `createSession` gives null): priorities only. A thread that is always busy is moved to a big core by the system itself [G].

## 4. Warmth

| What Android tells | From | Note |
|---|---|---|
| status NONE, LIGHT, MODERATE, SEVERE, CRITICAL, EMERGENCY, SHUTDOWN | C: 11 (30) [S9] | some phones always say NONE [S10] |
| `AThermal_getThermalHeadroom(s)`: 0 to 1 and more, 1.0 = SEVERE; can look ahead | 12 (31) [S9] | reference: not more than once a second; guide: once in 10 s, else NaN. First value 0 or NaN: not supported [S9, S10] |
| .85 may be LIGHT, .95 MODERATE, above 1.0 SEVERE | [S10] | where the phone gives no thresholds of its own |
| listener for headroom | 16 (36) [S9] | not needed |
| nothing | 8 to 10 from C | then watch the chip: the same rung needs 25 % longer than when it was chosen, for 30 s: count that as step 1, for a minute step 2 [C] |

Ask every 10 s with a look 10 s ahead, from one thread. Going down, what is noticed least goes first:

| Step | At headroom | What | Saves [C] |
|---|---|---|---|
| 0 | below .75 | everything | |
| 1 | .80 | points: one rung down; shadow maps every second picture | about a fifth of the chip's points |
| 2 | .87 | points: another rung; details: far people, cars and lamps end sooner, faded | another fifth, and processor |
| 3 | .93 | rate: 40 on 120 Hz (three beats), 30 on 60 Hz; points go up a rung again | a third to half of everything |
| 4 | 1.0 or SEVERE | 30, lowest rung | |

- Rate last, because it is the only step everybody sees [C]. But it saves most, for it is the only one that also halves the processor.
- One step at a time, at least 20 s between two. Back up when .08 below the threshold for 60 s, one step a minute, and only at a hidden moment (a cut, a page, a door, a black picture).
- Best is never to need it: choose the first level so that chip and processor are at most 65 % busy [G for the number; the half hour in parcel 5 must show it].
- `setFrameRate(60)` lets the screen itself fall to 60 Hz where the phone wants that [S4].

## 5. Design

### Clock (`struct Beat`, replaces `Pacer` and the arithmetic in `gwSwap`)
T = the picture's time, 16.67 ms. `lead` = one beat for the system, or the deadline of the timeline on 13+.
1. **Before a picture:** if two are still under way, wait for the fence of the one before last. Never more: one being made, one at the chip.
2. **Choose its moment:** `show = last show + T`, but at least `now + W95 + G95 + lead`, rounded up to a beat. If that moves it, it moves once and the row goes on from there: one hitch, not five.
3. **The game's clock** gets `show - last show`. That is always whole beats, exactly. No rounding, no paying back. After a pause or more than 100 ms it gets T.
4. **Hand over** at once with `eglPresentationTimeANDROID(show - half a beat)`, half a beat early because the time means "not before" [C]. No `gwSleep` any more. Where the extension is missing: hold back as today.
5. Later: begin at `show - W95 - G95 - lead - 2 ms`, so touches are read as late as possible.

### What is measured, for each picture
- `W` = `gwWorked(false)` over the picture + the time in `Crew::share` waiting for helpers. Never the plain clock.
- `G` = fence of this picture - later of (fence of the one before, first flush of this one). `gwMark` has the fence already; it needs a look without waiting (`poll` with 0) and is read one or two pictures later.
- `late` = its fence came after `show - lead`. Cause: chip if `G > .85 T`, processor if `W > .85 T`, else **somebody else**: then nothing is changed.
- `W95`, `G95` = second largest of the last 30 for going down, of the last 120 for going up. Why 120: the memory of this phone changes its speed every half second by up to a third [M]. Two seconds always contain a slow turn, so nothing goes up on the strength of a quick one.
- **`G` in milliseconds proves room, but not the lack of it.** The chip lowers its clock when it has little to do (214 to 570 MHz [M]), so 14 ms may be a chip at rest. So: never down without late pictures.

### The ladder
Six fixed rungs: 100, 90, 80, 72, 65, 58 % of the lines, each about a fifth fewer points. All targets are made while loading, none while playing: one 32 bit colour target each, 39 MB for all six at 2400x1080, 20 MB for the lower four. Beside it three steps of detail (processor), and the rate 60, 40, 30.

### States

| State | Goes to | When |
|---|---|---|
| LOAD | MEASURE or HOLD | loaded; HOLD if the level is known |
| MEASURE | HOLD | two seconds at most, see below |
| HOLD | DOWN | **quick:** 4 late of the last 30, cause chip. **slow:** 18 late of the last 600 (3 %) |
| HOLD | TRY | no late one for 10 s, and `G95 x 1.25 < .75 T` |
| HOLD | LESS | the same two rules, cause processor: one step of detail, resolution untouched |
| DOWN | HOLD | after 8 pictures. Goes straight to the rung with `G95 x points < .80 T`, one to three rungs at once, not step by step |
| TRY | HOLD | 60 pictures with at most 1 late |
| TRY | DOWN | 2 late with cause chip: back at once, this rung is barred 60 s, then 2, 4, 8 min |
| HOLD | HALF | lowest rung and least detail and still 25 % late over 2 s. 40 on 120 Hz, 30 on 60 Hz |
| HALF | HOLD | `W95 < .75 T60` and `G95 < .75 T60` for 10 s, at most once in 2 min |
| any | AWAY | another app in front: no picture, no sound |
| AWAY, LOAD | HOLD | 30 pictures without judgement, same rung as before |

- **Settling:** 4 late pictures + 8 = under half a second, one change. Aim in `PHONE.md`: two seconds.
- **No swing:** after a step up the chip is at 75 % at most and must get a third slower before it is late; after a step down it is at 80 %, and up needs 60 %.
- Bars are lifted when the level, the rate or the warmth step changes.
- 90 Hz: ask for 60. If the screen stays at 90 for a second: 45 in whole beats, or 90 if both times are below 60 % of 11.1 ms. Never 60 on 90.
- Rate told by `registerRefreshRateCallback`, on 8 to 10 by the middle of the last 16 distances between beats.

### First start
While the loading picture stands at the end: the street of the title page, without waiting for the screen (`gwHold(false)`), 6 pictures to wake the clocks, then 10 at 80 % and 10 at 58 %, by fences, middle value each. Two sizes give `G = a + b x points`, so every rung is known without trying it. Level and rung: the best with `G <= .65 T` and `W <= .75 T`. WEAK if even 58 % at LOW does not fit. A second at 40 ms a picture, two on a very weak phone (stop after 2 s). Kept with the name of the chip and the version of the game; measured again only if one of them changes or by OPTIONS. Later starts begin on the rung that held longest in the last five minutes of play.

### Pages
| Where | Rate | World |
|---|---|---|
| loading | at most 15 a second, all cores for loading | none |
| title | 60, same governor, same rungs | drawn |
| pause, map, options | 60 while a finger is down and 2 s after, else 30 | drawn once and kept as a picture |
| after a pause | first step T, rung as before, no judgement for 30 pictures | |

## 6. Test without a phone

`tools/phone/phone.sh govern` plays eight made-up phones, but it hands the governor the *true* processor time and exact beats [R]. The real phone cannot give it either. So the test is green while the phone fails. To change:
- `Beat` and `Governor` get every time as an argument or from one small object (`now`, `sleepTo`, `fence`, `show`), so the same code runs on a made-up clock. Half an hour is then played in under a second [G].
- The made-up phone needs: 3 buffers; the system takes a picture only if its fence is passed and its time has come; waiting for a buffer inside the drawing; a chip clock that follows its load; memory that is a third slower every other half second; warmth that rises with work and falls by itself, and halves the clock at 1.0; hitches from outside; a screen that changes its rate.

| Played | Limit |
|---|---|
| good phone, ten minutes | no change after 2 s, below .1 % late, every step exactly 2 beats |
| load 1.4 times at 30 s | one change, settled in .7 s, at most 8 late |
| memory turns of half a second | at most one change in ten minutes |
| chip too slow, waiting counted by the clock | never 30 before the lowest rung |
| processor too slow | resolution untouched |
| 10 % late pictures for ever | gone after 10 s (today: never) |
| 120 to 60 Hz while playing, and back | right after 2 pictures, still 60 a second |
| 90 Hz that refuses 60 | 45 or 90, never mixed |
| one 60 ms hitch every 5 s from outside | no change |
| half an hour, warm | headroom below .95, at most 6 changes, never two at once |
| pause of 10 s, 400 ms of loading | next step T, no change |

## 7. Order of work
1. `W` instead of the clock in `gov.step`, fence `G`, the test that shows the mistake. 2. `Beat` with presentation time and `setFrameRate`. 3. The ladder with ready targets, the states. 4. Title and pages, first start. 5. Priorities, radio, hints. 6. Warmth.
A parcel must bring back for each place: share late, cause, rung, rate of the screen, headroom, `W95`, `G95`. One line a second in a file is enough.

## Sources
- [S1] https://developer.android.com/ndk/reference/group/a-native-window (`ANativeWindow_setProducerThrottlingEnabled`)
- [S2] https://developer.android.com/ndk/reference/group/choreographer
- [S3] https://developer.android.com/ndk/reference/group/a-native-window (`setFrameRate`, compatibility)
- [S4] https://developer.android.com/media/optimize/performance/frame-rate
- [S5] https://developer.android.com/games/sdk/frame-pacing
- [S6] https://developer.android.com/ndk/reference/group/a-performance-hint and the page of the hint API, found by search only: https://developer.android.com/games/optimize/adpf/performance-hint-api
- [S7] https://developer.android.com/agi/sys-trace/threads-scheduling
- [S8] https://docs.unity3d.com/Manual/android-thread-configuration.html
- [S9] https://developer.android.com/ndk/reference/group/thermal
- [S10] https://developer.android.com/games/optimize/adpf/thermal
