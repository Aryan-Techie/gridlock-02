# The speed of the phone version, measured on a real phone

State: 27 December 2026. Game of commit e64ccec, speed test up to 66a2d41. Tables: `phone/`. What follows from it: `../PHONE.md`. Since then nothing has been measured on a phone; the last three sections were brought up to date on 28 December.

## In two sentences
At 80 % of the lines the phone makes 8 to 13 pictures a second, and in all eight places the graphics chip is the limit. With flat colours the same city makes about 60, then the processor is the limit; with one trial short shader it made 46, 59, 54 and 31.

## Measured (Mali-G615 MC2, 1920x864 of 2400x1080, LOW, 48 pictures in each place)

| place | present picture, a second (two or three runs) | ms | flat colours at 55 % | short shader at 80 %, one run |
|---|---|---|---|---|
| title | 8.1 to 8.9 | 113 to 123 | 58 | not tried |
| street, day | 9.4 to 11.5 | 87 to 107 | 62 | 45.6 |
| Times Square, night | 9.8 to 11.0 | 91 to 102 | 66 | 58.5 |
| rain | 9.6 to 9.8 | 102 to 104 | 60 | not tried |
| driving fast | 12.0 to 12.7 | 79 to 83 | 62 | 54.3 |
| chase | 8.1 to 10.0 | 100 to 123 | 63 | not tried |
| Mud Bowl | 8.9 to 10.1 | 99 to 113 | 55 | 30.8 |
| river | 11.7 to 12.8 | 78 to 86 | 63 | not tried |

- The spread between runs is up to 20 %. Cause: the memory of the phone runs faster and slower by turns of about half a second; the same picture takes 75 to 100 ms at the same clock and the same bytes. The test therefore counts the quickest third of the turns.
- **Not to be compared with later runs** are the places river, driving fast and chase. "River" stood on 11th Avenue and looked at shops; since version 4 of the test it stands at the bank of the Hudson. Fast and chase met other traffic in every start, because he drove ahead of the threads that build the ground: the chase showed up to a sixth more or fewer triangles, which is part of its spread above. Since version 4 every start shows the same to the triangle.
- In `flat-colours-55-percent.txt` the column "limit" says GRAPHICS in most places. That is wrong and was repaired later: the clock of the chip had fallen, the processor was the limit (14 of 16 ms).
- The clock of the chip falls when it has little to do (214 to 570 MHz with flat colours). Its milliseconds then say nothing, only its cycles do. At full clock 60 a second leaves 17.4 million cycles (Mcycles) a picture.
- Flat colours at 80 %: street 9.7, Times Square 7.3 to 7.6, chase 7.8 to 8.1, Mud Bowl 19.4 to 20.4 Mcycles; 48 to 62 pictures a second.
- The short shader: corner colour, two patterns, one shadow read, haze, sky, four samples that stay in the tile, 32 bit colour, one last pass. All in 32 bit numbers and with lamps missing (Times Square is dark in `phone/picture-short-shaders.jpg`), so real looks cost more. Its cycles were not read.

**What a picture is quicker without a part** (street / Times Square, ms, ± is the spread; whole picture 79 / 87). Only values clearly above their spread:

| part | street | Times Square |
|---|---|---|
| all materials and light at the points | 40.6 ±2.0 | 43.8 ±6.4 |
| 55 % of the lines instead of 80 % | 31.5 ±0.7 | 15.0 ±0.4 (processor becomes the limit) |
| shadow reads | 16.1 ±1.0 | 11.9 ±3.4 |
| walls | 15.1 ±0.9 | 7.5 ±2.1 |
| one sample instead of four | 14.8 ±9.2 | 17.3 ±8.0 |
| paint, cloth, metal | 11.9 ±0.3 | 15.4 ±3.5 |
| ground | 11.1 ±1.1 | 14.7 ±3.4 |
| backs of things | 11.0 ±4.7 | 11.2 ±1.2 |
| leaves, signs, fences | 9.2 ±1.6 | not usable |
| reads along slants | 7.3 ±2.6 | 7.6 ±2.0 |
| lamps | 4.3 ±0.3 | 16.0 ±7.6 |
| cars | 1.6 ±0.1 | 22.8 ±0.9 |

Water, mirrors in windows and things on the pavement are 2 to 3 ms in the street. Everything else, among it glow, occlusion, sky, haze, people, last pass, is smaller than its spread. Negative values in the file are noise.

**Per pass, street, Mcycles:** main pass 68 to 74 of about 90 to 98; resolve 3.6 to 4.7; second half of the main pass 3.6; last pass with the writing 3.1; shadow maps 3.3 together; occlusion 1.7; glow 1.2. Passes timed one by one are useful in cycles on this chip. Milliseconds of passes that overlap are not.
**Why the main pass is slow (proven):** every material shader has too many values for the registers and spills to memory (74 to 374 bytes a point, Arm's offline compiler); 97 % of its groups of points need more than 32 registers, which halves how many the chip can hold. It reads 440 MB and writes 340 MB a picture; four samples of 64 bit colour and 32 bit depth are 80 MB each time they are stored. No target is ever declared unwanted. Visible triangles are about six points large and 2.2 points are shaded for each one seen.
**Processor (flat colours, nothing else in the way):** 13 to 15 ms, 29 to 34 Mcycles in the drawing thread. Street, milliseconds (one is 2.3 Mcycles there): choosing what is seen 3.1, sending figures 2.4, drawing calls 2.4, bending figures 2.1, things .7, traffic .6, together 11.3 of 14.5. No setting of the graphics removes this; 60 a second with a reserve needs about 20 Mcycles or less.
**What the shaders are made of** (counted on 28 December by the open compiler for Mali chips, `bash tools/shaders/mali.sh`, for the G610, next of kin to this G615; nothing was timed; `phone/shader-costs-g610.txt`):

| | steps for a point | registers | written to memory and read again |
|---|---|---|---|
| rich / wall / base / ground, today at LOW | 32,000 / 14,700 / 11,300 / 10,800 | 64 | 210 to 650 numbers written, 900 to 1,640 read |
| leaves and signs / particles / panes, today | 3,800 / 3,200 / 2,600 | 64 | leaves 78 and 252 |
| simple / rich look of the speed test, solid things | 264 / 415 | 32 / 64 | none |
| flat colours | 29 | 32 | none |
| sketches in `phone_studies/sketches`: tile, sun, shadow, haze, tone; the same with the lamp map | 59 / 92 | 32 | none |

**And for a corner:** every shader of the scene, flat colours too, runs the one long text `VS_SCENE`: 691 steps for the place of *every* corner, 480 to 1,000 more for each that shows, 64 registers. It holds dents, crowds and wind, which a house has no use for. The sketch for what stands still needs 39 and 126, with 32 registers. That agrees with the counters: with flat colours the chip was busy with corners for two thirds of its time, some 80 cycles of the chip for each group of sixteen. **So the work per corner is the second great cost beside the work per point, and it was in all runs with short shaders too.** All branches are counted here, also those that a corner does not go through; how much is saved in truth only the phone can tell.

**Distance, flat colours, exact:** Mud Bowl: what lies beyond 500 m is 796 of 1,075 thousand triangles and 10.4 of 20.4 Mcycles. Street: beyond 150 m 149 of 440 thousand triangles, 2.4 of 9.7 Mcycles. In the full picture only "everything beyond 500 m" in the Mud Bowl is a firm result (29.0 ±1.7 ms, buildings 21.1 ±2.6); "beyond 40 m" there 35.7 ±4.7. Street and Times Square are within or near the spread: do not use them.
**Memory:** 1,241 to 1,332 MB. With the driver 828 to 914, own heap 341 to 375. Textures 498 MB, of these the signs 291. Buffers 225 to 325 MB, of these the far city 128.
**Loading:** 17 to 21 s, of which compiling 34 shader programs 8.8 to 11 s. Five of them are for mirrors that LOW never uses. The rest was not broken down.
**Governor (read in the code, not measured):** it does nothing on the title page; it counts waiting for the graphics chip as processor work; it lowers the lines step by step and climbs back only after five seconds and more.

## Outside facts
- Google, 24 November 2025, handhelds: OpenGL ES 3.2 98.24 %, 3.1 .39 %, 3.0 .86 %; Vulkan none 7.37 %, 1.0 3.86 %. So ES 3.0 is not worth it. https://developer.android.com/about/dashboards
- Share of this chip's speed (Notebookcheck, Manhattan 3.1 / Aztec): Adreno 619 .55/.49, Mali-G57 MC2 .41/.37, G52 MC2 .24/.22, Adreno 610 .23/.20, G57 MC1 .15/.14, PowerVR GE8320 .11. https://www.notebookcheck.net/ARM-Mali-G615-MP2-Benchmarks-and-Specs.860333.0.html
- Payback 2, from its maker's diaries: light baked into a texture for every surface, texture sheets put together on another thread as one moves, resolution gives way before the frame rate, simpler shaders on weak chips, 30 or 60 by device. Seen from outside only: low simple buildings, pools of lamp light, star-shaped sprites at lamps, dark edges. Baked light, sprites instead of a glow pass and resolution first carry over. Full baking does not: our sun and weather move. https://apex-designs.net/payback2_reports_ios1.html https://apex-designs.net/payback2_reports_mobile4.html

## Guesses only
- Budget for a weak phone at 60 a second, on this phone: class Helio G99 about 5.5 to 6.5 Mcycles graphics and 20 to 23 Mcycles processor; class Helio G85 or Snapdragon 680 about 3.5 to 4 and 13 to 15, where 30 is more realistic; Unisoc T606 and PowerVR GE8320 not at 60.
- GFLOPS of these chips for the scale of Payback 3 were not looked up.
- 60 in the streets looks reachable on this phone with a renderer of its own, if a point costs no more than about 50 cycles for each group of sixteen, far buildings become pictures, and the drawing thread loses a third of its work. The Mud Bowl needs the far city as pictures first.

## Ideas for the phone's own renderer (none built, none tried on a second chip)
Where they differ from `../PHONE.md`, that file wins.
1. One main pass: four samples that never leave the tile (GL_EXT_multisampled_render_to_texture; Adreno is said to have it, check), 32 bit colour, 24 bit depth thrown away. Fallback: one sample and more lines.
2. Tone and colour at the end of each material shader; then only a copy to the screen, with text and buttons on top at full sharpness. Strong phones: a pass of their own and glow.
3. Patterns of the materials baked into ASTC textures (ETC2 as fallback) with the game's own shaders at build time, not computed at every point. 16 bit numbers, at most 32 registers, no spilling.
4. Sun: one shadow read. Lamps at night: one look at a small map of all lamp light seen from above, and sprites with a halo instead of the glow pass. Two or so real lamps near the player.
5. Sky and the mirror image in glass, paint and water from one small picture refreshed now and then. Panes not see-through far off.
6. Far blocks and skyline as pictures; larger triangles everywhere, since six points a triangle waste half the work.
7. People bent by the graphics chip, fewer calls, programs kept on disk between starts.
8. GL_EXT_fragment_shading_rate (offered here): one colour for two by two points with sharp edges. Fallback: fewer lines.
9. It would sit beside `Renderer::render()` and use the same lists (`R.inst`, `R.light`, `R.statics`, `R.parts`, `R.halo`, `R.pud`, `Snap`), so that game code stays as it is. This plug-in point was only looked at, not worked out.

**OpenGL ES or Vulkan, as far as can be said:** stay on ES for now. The limit is the work per point, which Vulkan does not lessen. Drawing and sending calls take about 5 ms of the 13 to 15 ms of the processor here; how much Vulkan would save of that is a guess. ES already offers samples in the tile, throwing targets away, reading the tile and stored programs on this phone. Vulkan 1.1 would shut out about 11 % of handhelds.

## Code: what there is
APK packing in Git Bash, platform calls, marks, speed test (OPTIONS and adb), distances, memory, `tools/phone/bench.sh`, `bench.py`, `counters.py`. Since 28 December, without a phone:
- **The looks** (`shared/bench_looks.inc`) have been through a driver: all of them compile, draw and do what they say, by day and at night, and leave nothing behind (`suite looks`). None had run before. What was wrong in them, so that nobody looks for numbers of the old ones: the sky did not compile; most sums were in 32 bits, not 16; `post` and `wide` measured the game's heavy sky as well; the lamps were read from the wrong place and the light from above was invented; signs and leaves were solid cards; the load that keeps the chip awake never drew on OpenGL ES.
- **`floor`** draws again what it drew at 66a2d41: title, street, Times Square, rain and driving fast point for point, the Mud Bowl but for some 80 points, with the same calls, triangles, passes and bytes. Chase and river have moved. In the other places its numbers above still hold.
- **A new piece, `still`:** what is neither dented nor blown about by the wind gets a short program for its corners, in the shadow maps too. Counted by the open compiler (G610): 43 steps for the place of a corner instead of 691, 176 instead of 915 for the rest, 32 registers instead of 64. 70 to 90 of 100 triangles have it, and the picture is the same point for point. It tells what the corners cost.
- **No cable needed:** OPTIONS, Speed test: the game as it is; the simple look; the rich look; what each piece costs; the three pictures to look at. A button copies the numbers of all tests in short (about 15 KB for all of them) for a message, `bench.py` reads that text, and after a crash the results still tell how far it came.
- **Only stand-ins have run** what Mesa cannot do: four samples that never leave the tile (66a2d41 did run that on the phone) and two or four points with one colour (never run by a real driver). Both have a check of the order of their calls in the lab, no more.

On the phone: a quick build of 66a2d41 made for measuring, not the official APK. My temporary files there are removed, the game is closed. "Stay awake" is still on and yours to set back.

## How to run it
- `bash tools/phone/bench.sh` (short form), `... long only=street+times counters trace rounds=5`, `... far ...`, `... floor`, `runs=3`, `with=file`, `build`, `install`. All words: top of `shared/bench.inc`. By hand: OPTIONS, speed test.
- Lab: `LAB_B=1 bash tools/lab/lab.sh`, then `bash tools/lab/lab.sh suite bench`.
- What each piece costs: `bash tools/phone/bench.sh looks trace counters rounds=8 only=street+times+derby`; one look in all places: `... look=simple`, `look=rich`, or its pieces by name. Tried in the lab only.
- What somebody has pasted into a message: `python3 tools/phone/bench.py pasted.txt`.

## Left to do, in this order
1. On the phone, by the owner (parcel 1): the five entries of the page, in the order they stand there. They answer what each piece costs: texture, shadow, light from above, lamps, 16 against 32 bits, packed textures, samples, corners, one colour for several points.
2. Looks at 55 and 100 % of the lines, long form in title and rain, short form three times with cooling, for a proper spread. With a cable, or as entries of their own if the design needs them.
3. Processor by function (simpleperf), own heap by origin, the steps of loading (read in `phone_studies/loading_memory.md`, not measured).
4. Numbers of a real Windows PC. The Windows game was played under Wine only: page, pictures, copying and a test work, times say nothing there.
5. Adreno and weak Mali: whether every look compiles and draws there. By their papers: `phone_studies/chips.md`.
6. Whether "Cost of a picture" in OPTIONS shows something useful on a phone, whose driver has no clock for the chip. (It showed nothing there at all before 29 December; parcel 2a asks for a picture of it.)
