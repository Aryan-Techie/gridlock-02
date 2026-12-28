# The phone: what to do, in which order, and when a step is done

Work order of 27 December 2026. It comes before everything under "Next" in `STATUS.md`. Read with it:
- `reports/phone_measurements.md`: what was measured on the real phone, and what is only a guess
- `reports/phone_howto.md`: how phone chips want to be used, with sources, and what is known about Payback 2 and 3
- `reports/phone/`: the tables. `reports/mobile.md`: how the port is built

## What the owner wants
1. **Smooth.** 60 pictures a second in normal play on his phone (class Mali-G615 MC2, 2400x1080, 120 Hz), never below 30 in the worst places, even times from picture to picture. Smoothness goes before beauty: a slightly simpler or softer picture is accepted, a stutter is not. His example is Payback 2.
2. **Weak phones too.** A level below LOW that aims at 60 there as well. It may look simple, but decent and never broken.
3. **The whole game.** No missions, places, vehicles, people or features removed on any phone. Only the way it is drawn gets cheaper.
4. **Controls like a real open-world game on a phone:** big buttons, in proportion to the screen, easy for the thumbs, in the arrangement players know from the released GTA phone games, one for walking and one for driving. Today they are "janky and small".
5. **Colours and water with the vibrance of Just Cause 3:** strong clean colours, warm bright sun, deep blue sky, beautiful water. A reference for mood only.
6. The PC picture gets neither uglier nor slower.

Of all games named here only the idea, the mood or the arrangement is taken. No art, icons, names, shaders or texts, and nobody takes their apps apart.

## Decided
- **The phone gets a renderer of its own**, designed for phone chips. Not the PC's picture with parts switched off. City, models, missions, vehicles, people, physics and sound stay shared, the PC keeps its renderer.
- C++ and OpenGL ES 3.1 stay. No change of engine: with flat colours the same program and the same city run at about 60. Vulkan would not lessen the work per point, which is the limit, and would shut out about 11 % of devices (`reports/phone_measurements.md`). The question may be opened again after step 3 if calls to the driver are then the limit.
- Floor: Android 8, 64 bit, OpenGL ES 3.1.
- Until the gate of step 2 is passed the old picture stays available (OPTIONS and a word for the speed test), so that both can be compared on the same phone.

## What a machine without a phone can and cannot do
Cannot: say how fast something is on a phone, how it feels, how warm it gets, or what a real driver makes of a shader. Never write such a number as if it had been measured.
Can: the length, registers and spilling of every shader on chips like this one (`bash tools/shaders/mali.sh`, the open compiler, works everywhere); the same from Arm's own compiler for exactly this chip (`malioc`, on GitHub's machines); bytes, passes, triangles and calls of a picture (speed test in the lab, `LAB_ES=1`); pictures as OpenGL ES draws them; scripted fingers; the start in an emulator on GitHub; processor time in the lab against its state before.

**The owner measures.** He has the phone and is not a programmer. For every question to the phone he gets a *parcel*, in plain words and at most five steps:
1. the link to the GitHub run whose artifact holds the APK, and the day the title screen must show
2. what to touch: OPTIONS, speed test
3. what to send back: a screenshot of the page with the results, one of the street by day and one of Times Square at night
4. one or two questions about how it feels
Whatever a parcel shall answer must be startable from OPTIONS, without a cable. With the cable, `bash tools/phone/bench.sh` does it all.
Put several questions into one parcel, and go on with work that does not hang on the answer.

## Steps
One worker at a time. The next step starts when the last one is checked, joined and pushed, and GitHub's three runs (suite, windows, android) are green.

### 1. Finish the measuring tools and write the design
**Done on 28 December, except that parcel 1 waits for an app** (GitHub's machines are switched off). Design: `reports/phone_renderer.md`. Parcel: `reports/phone_parcel_1.md`.
- Repair and finish `shared/bench_looks.inc` (marked unfinished: it compiles as C++, but none of its shaders has been through a driver). `reports/phone_measurements.md` says how to begin. After it `floor` must again give what it gave at commit 66a2d41.
- Every look can be started from OPTIONS and shows its results on the page.
- Check: speed test on Windows builds, the lab's part `suite bench`, `tools/phone/phone.sh`, pictures of the normal game before and after are the same.
- Design of the renderer in `reports/phone_renderer.md`: passes and targets, what stays in tile memory, where patterns and light come from, shadows, lamps, sky, water, glass, people, cars, far blocks, last step, text; for every part a budget in Mcycles, triangles, calls and bytes; levels WEAK, LOW, STRONG; fallbacks for Adreno and older Mali; where it is connected in `gridlock.cpp`.
- **Done when** looks run in the lab as OpenGL ES, the design has numbers from malioc or counts for every shader, and parcel 1 is with the owner.
- **Do not wait for the answer.** Go on with step 2 along the design, and correct it when the numbers come.

### 2. The renderer
`reports/phone_renderer.md` decides how; its section 12 deals these eight parts out into fifteen commits, each with the test that stays. In this order, with pictures by day, at dusk, at night and in rain:
1. One main pass with four samples that never leave the tile, 32 bit colour, depth thrown away at the end; tone and colour in the material shader; text and buttons on top at full sharpness.
2. Short shaders for materials: patterns baked into packed textures, sun with one shadow read, shade per corner or baked, sky light, haze. Within the budget of the design, no spilling, at most 32 registers. **And short ones for corners**: what stands still gets a program of its own (today every corner runs 691 steps for its place, a sketch needs 39), dents, crowds and wind one each; places of corners lie in a stream of their own, small numbers, small indices.
3. Lamps, signs, windows and headlights at night. Night must be colourful and readable; Times Square is the test.
4. Glass, paint and water from one small picture of the sky and the town.
5. The far city: blocks and skyline as pictures drawn once and refreshed rarely, simple shapes in between, haze over the change. No popping, no shimmer. The Mud Bowl is the test: 796 of its 1,075 thousand triangles lie beyond 500 m.
6. People, cars, trees, smoke, rain, marks on the ground.
7. The levels, the measurement at the first start, and the governor: also on the title page, settles within two seconds, never calls waiting for the graphics chip processor work, does not swing.
8. Memory: signs (291 MB) packed and only as large as they are seen, the far city's 128 MB of buffers, everything LOW never uses. Aim: under 700 MB as Android counts it (PSS), WEAK under 500.
- **Gate, parcel 2:** a picture that looks good, and about 45 a second or more in the streets on the owner's phone. **If it misses, stop work on the renderer** and tell the owner plainly. He chooses: simpler looks, 30 a second, or another way of drawing. Meanwhile step 4 can be done.

### 3. Processor, stutter, loading
- Drawing thread from 29-34 to about 20 Mcycles a picture: choosing what is seen, sending figures, calls, bending figures (numbers in the measurements). More on other cores, fewer calls, bodies bent by the graphics chip.
- Nothing is built, compiled or sent for the first time while playing.
- Loading from 17-21 s to under 10 on the first start and under 6 afterwards: programs kept on disk (`glProgramBinary`), none compiled that the level never uses.
- Even pictures: 60 on 120 Hz screens in whole beats, choice of 30 or 60 in OPTIONS, warmth watched where Android tells it.
- **Done when** the lab shows the savings and parcel 3 confirms them, with ten minutes of play for the warmth.

### 4. Controls
- First look up how the released GTA phone games arrange their buttons (help pages, manuals, videos, screenshots) and write the sources down. Expected, to be checked: *walking*: radar top left, stick that appears under the left thumb, look by dragging on the right half, one big main button at the right thumb with run, jump and enter in an arc round it, weapon top right, pause at the top edge. *Driving*: steering at the left thumb (two large arrows, stick or tilt, by choice), large gas and brake side by side at the right thumb, handbrake above, leave, horn and shoot at the sides.
- Sizes in millimetres from the density of the screen: common buttons at least 10 mm, main ones 14 or more, touch areas larger than what is drawn, gaps between them, clear of camera holes and Android's edges. The same reach on long, square and small screens.
- Symbols of our own instead of words where a symbol is clear. Only what makes sense at the moment is shown. Enter appears beside a car.
- Smooth: touches read as late as possible, historical samples used, dead zone and curve, no jump when a finger lands, several fingers never cancel each other, looking works while a button is held, gentle aim help, steering that returns softly.
- OPTIONS: size, opacity, sensitivity, left-handed, vibration, way of steering, and an editor to drag and resize buttons.
- **Done when** scripted fingers play walking, shooting, driving, skating, boat, helicopter and parachute on at least four shapes of screen, and parcel 4 is with the owner.

### 5. Colour
- For PC and phone. Look first: ten places at noon, late afternoon, dusk, night and in rain. Say what makes each dull and repair that cause; do not just turn up saturation.
- Warm bright sun against clear blue shade with detail in it; rich blue sky with clouds that have bodies; thin blue haze, never grey over the city; golden and pink evenings; deep blue nights with saturated neon; rain cooler, not muddy. Bright colours keep their hue, skin stays natural, blacks deep but not crushed.
- One grade for every hour and weather, blended smoothly; on the phone it is a small table read once in the last step.
- The try c43283a on `gfx-light` may be looked at. NATURAL / VIVID in OPTIONS, VIVID as default.
- **Done when** eight pairs before and after are in `docs/pictures`, the difference is plain at first glance, and limits for saturation, clipping and skin are in the suite.

### 6. Water
- Replaces the grey-green river of 23 December. Turquoise where it is shallow, teal, then deep blue; the bed shows near the shore; the Hudson deeper but clean.
- Waves of several sizes without visible repetition or flicker, a glittering path under the sun, light through crests, foam at shores, piers and hulls, wakes, splashes, rings of rain; under water colour, fading sight and light rays. What is seen must match what boats feel.
- Fuller at MEDIUM and HIGH; on the phone few texture reads and no copy of the screen.
- **Done when** river, harbour, lake, brook, falls and fountains are seen by day, dusk, night and rain at every level, within the budget.

### 7. Close
Whole suite, all places at all levels, PC against its limits, parcel 5 with half an hour of play. Then documents, and the list "Next" in `STATUS.md` goes on.

## Forbidden everywhere
Shimmer, specks, outlines round windows, neon-green grass, orange skin, glow that hides the picture, popping, and claims of speed that nobody measured.
