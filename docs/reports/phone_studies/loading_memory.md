# Loading and memory of the phone version: what there is, and what to do

Study, 28 December 2026. Nothing was built or run for it. Four kinds of statement, marked throughout:
**M** measured, from the reports or from logs that were there. **R** read in the code. **C** computed from sizes in the code. **E** estimated.
MB are millions of bytes, as in the speed test.

## In short
1. Loading is one long row on one thread: programs, signs, far city, cars. The processor work waits for the driver although it needs nothing from it (R).
2. Of 34 programs LOW never uses six, five of them large (R): about 4 s (E).
3. Before the title page 19 pictures are drawn in full size (R), about 2 s (E). Seven of them can never change the answer on a phone (R).
4. The textures below add up to 498 MB, as measured. Signs as ASTC 6x6: 32 MB instead of 291 (C).
5. About 190 MB of the own heap can be named from the code (C); the largest piece is speech, blown up to 7 bytes for each stored one.
6. Under 700 MB is reachable with signs, targets, vertices and sounds alone (C and E). Under 500 needs the far city as pictures as well.

## 1. The start, step by step
All on the game's own thread, one after the other, unless the last column says otherwise. (R)

| # | Step (function) | What | Waits for / side by side |
|---|---|---|---|
| 1 | `gwOpen`, `saves.open` | window, EGL, folder | |
| 2 | `voices.open`, `effects.open` | table of the clips; the packs lie unpacked in the APK and are read in place | |
| 3 | `crew.begin` | two or three helpers | |
| 4 | `ink.init` | menu letters as distances (`bake`), 1 program | letters on all cores |
| 5 | `R.makeNoise` | 512x512 | one core |
| 6 | `hills` | heights beyond the river | thread of its own, beside step 7 |
| 7 | `R.init` | **31 programs, one after the other**; `clothFolds` and `peopleMeshes` in a thread beside them | after each program the driver is asked at once whether it is good, so it can never work on two |
| 8 | `makeWear`, `makeWaves`, `makeLeaves`, `makeCloth` | 2048, 512, 12 x 512, 8 x 256 | wait for 7 without need |
| 9 | targets, shadow maps | at LOW 4 + 2 maps of 1024 | |
| 10 | `ui.init` | letters 2048x2048, scrolling lines | one core |
| 11 | `flora.init` | plants on all cores, then `sit` draws their portraits (1 program) | |
| 12 | `W.init`: `gMap.build`, `paintProps` ... `paintPlaces` | 13 pages of signs, 73 places that call `Atlas::add` | **one core** |
| 13 | `Atlas::finish` | every page: alpha repaired, sent, `glFinish` | the driver, 13 times |
| 14 | `W.init`: `protoProp`, `buildFar` | things of the street, then the far look of every tile in parts of 90 | tiles on all cores, sending between the parts |
| 15 | `chart.init` | the map, 1 program | one core |
| 16 | `W.stream(..., true)` | the near city round the start | 2 to 6 workers, the main thread waits |
| 17 | `cars.init` (`carArt.init`) | all vehicles | building on all cores, sending one by one |
| 18 | `bikeArt`, `helmetArt`, `beasts`, `coach`, `life`, `traffic`, `police`, `missions` | | one core |
| 19 | `snd.prepare` | every sound, tape, murmur | 3 to 8 threads, nobody waits. They compete with 20 and 21 |
| 20 | `game.warm` | 12 pictures of one small thing, **at 100 % of the lines** | driver and chip |
| 21 | `judge` | 7 pictures of the title, 100 % of the lines, each with `glFinish` | driver and chip |

What follows:
- Steps 4 to 6, 8, 10 to 12, 14 to 19 need no driver, except to hand over a finished picture or mesh. They could all run beside step 7.
- `judge` runs at **every** start, because `front.look` is set only by the player's own choice. The phone begins with `R.tier = 0`, and only a picture under 5 ms would raise that. This chip needs 113 to 123 ms at 80 % (M).
- `Window::loading` shows a picture some 35 times; each may wait for the beat of the screen (8 ms): up to .3 s (E).

**Where the seconds go.** Measured is only the sum and the programs.

| Part | Seconds | |
|---|---|---|
| 34 programs | 8.8 to 11 | M |
| everything else | about 8 to 10 | M, as the difference |
| of it: 12 warm pictures and 7 of `judge` | about 2 | E: seven at 120 ms x 1.45 (100 against 80 % of the lines) = 1.2, the small ones .5 to 1 |
| of it: signs, far city, near city, cars, letters | 6 to 8 | E, the rest |

An older run of the app on Linux (24 December, four cores, drawn by the processor; M, but not the phone): to 10 % .3 s; six materials 1.9; rest of the programs, patterns, letters, plants and signs 2.4; far city, near city, cars and the rest 2.2. So the processor's own work is 4 to 5 s even there, mostly on one core.

### The programs
34 = 6 materials + 5 mirrored materials + 20 small ones + 3 outside of `Renderer` (`portraits`, `ink`, `plan`). (R)

| Never used at LOW (R) | Why |
|---|---|
| `low[]`, 5 materials with `LOW` and `MIRROR` | `QUALITY[0].mirror` is false |
| `air` | `QUALITY[0].beams` is false |

- `FS_SCENE` is 127 kB of text and is compiled 11 times; all other fragment shaders together have about 40 kB, each with 11 kB of common text in front. (R)
- If the materials are nine tenths of the time, the five mirrors cost 5/11 of that: **3.6 to 4.5 s**. (E). The bench log already prints `BENCH program name= ms=` for each one; nobody has written those lines down yet.
- `portraits` is needed only to paint one texture. With that texture on disk it goes too.
- `half`, `ssr`, `ssrAvg`, `ssrMix` are needed in rain and at the river; the new renderer does without them.

## 2. Programs kept on disk
**Can this phone?** `GL_ARM_mali_program_binary` and `GL_OES_get_program_binary` are in its list (M). ES 3.0 has the calls in its core, but a driver may offer zero formats: ask `GL_NUM_PROGRAM_BINARY_FORMATS` first. `GL_KHR_parallel_shader_compile` is **not** in the list (M).

**Key.** 64 bit hash of, in this order: number of the file format; `GL_VENDOR`, `GL_RENDERER`, `GL_VERSION`; what `es.cpp` found (`has`, since `translate` changes the text by it); both texts *after* `translate`. The number of the build is not needed: a changed text is a changed key, and an update that leaves the shaders alone keeps them. The driver's version string changes with a system update; that is the usual reason for a refusal.

**File.** One file `programs.bin`, read in one go:
`"GWP1"`, format number, hash of the driver strings, how many; then for each: key 8 bytes, binary format 4, length 4, checksum 4, name 16, place 4; then the bytes. Written under another name, `fsync`, then renamed, so that half a file never exists.

**Where.** `HOME` is the app's `files` folder. Better is its neighbour `code_cache`, made for this: Android empties it by itself at an update of the app and of the system. If it cannot be written, `files`. Never in the backup of saved games.

**Where in the code.** `makeProg` is the only place that makes programs. In front of its two `compileStage`: `if (kept.load(p.id, key))` skip to what follows the linking. Block binding and the numbers of the samplers must be set in both cases, as `makeProg` does now: a loaded binary starts with fresh values. Before linking: `GL_PROGRAM_BINARY_RETRIEVABLE_HINT`. The file is written once, by another thread, after the title page stands.

**Refused.** `GL_LINK_STATUS` is false after `glProgramBinary`: compile as today, replace this one entry, count it. Wrong checksum or length: the same without asking the driver. More than half refused: throw the file away.
**A driver that crashes on it.** Write a mark `trying` before the first load, remove it after the first picture. If it is there at the next start, delete the store and do not use it until the build changes. Without this a bad binary would lock the player out for good.

**Size and time.** 28 programs of 30 to 200 kB, 2 to 5 MB (E). Reading: 10 ms. The driver: 2 to 10 ms each, .1 to .3 s together instead of 8.8 to 11 (E). To be measured with parcel 3.

**Tests in the lab** (`LAB_ES=1`; whether Mesa's software driver offers a binary format has to be looked up first, else a small stand-in for the two calls in `tools/lab`, which is needed for the refusals anyway):
1. Empty folder: all compiled, file written. 2. Again: none compiled, pictures equal byte for byte.
3. One byte changed; file cut in half; another driver string; another `has`: only what is concerned is compiled, the file is whole afterwards.
4. The stand-in refuses every third. 5. Folder not writable, disk full: the game starts. 6. Mark `trying` left behind: store unused. 7. Zero formats: no file.
8. In the emulator run on GitHub: start twice, the log of the second says `0 compiled`.

**First start.** Nothing to load, so compile less and beside other work:
- only what the level uses (28, or 22 with the new renderer);
- all processor work on other threads meanwhile (section 1);
- a second and third thread with contexts that share with the first (`eglCreateContext` with `share_context`, a surface of one point): compiling is processor work, and a phone has cores to spare. Whether Arm's driver really compiles side by side is not known: a question for the speed test.
- At least: send all texts first and ask for the results afterwards. It costs nothing, and drivers that have threads of their own use it.

### What else is worth keeping
| What | Size | Made in | Read back | Worth it |
|---|---|---|---|---|
| sign pages, packed | 32 MB (6x6) or 73 (4x4) (C) | 2 to 4 s (E) | .05 to .15 s; weak phones .2 to .4 (E) | **yes** |
| `wear`, `wave`, `leaf`, `cloth`, `noise`, letters, portraits, packed or as they are | 10 to 20 MB (E) | 1 to 2 s (E) | .05 s | yes, in the same file |
| far city, cooked | 128 MB, 60 packed (C) | 1.5 to 3 s on all cores (E) | .15 to .3 s | after the vertices are smaller, or not at all once it is pictures |
| vehicles, bikes, things | 10 to 20 MB (E) | .5 to 1 s (E) | .05 s | second round |
| sounds, 16 bit | 25 to 35 MB (E) | some seconds on 3 to 8 threads, hidden (R) | mapped, not read | yes: more for heat and memory than for time |

Key for all of these: number of the build and, for signs, a hash of the font files (`truetype.inc` takes the phone's own). All of it may lie in Android's `cache` folder, which the system empties when it is short of room; then it is made again. Room on the disk: about 100 MB; say so in the report of the port.

## 3. Memory
Measured: 1,241 to 1,332 MB in all; driver 828 to 914, own heap 341 to 375; textures 498 (signs 291), buffers 225 to 325 (far city 128). (M)
Textures and buffers together are 723 to 823 MB. The driver holds some 90 to 105 MB more: three pictures of the screen are 31 (C), the rest is programs, lists of the tiles and orders not yet done (E).

### Textures (sizes R, sums C; 1920x864, LOW; smaller copies included)
| Texture | Made in | Size, format | MB | Packed | MB then |
|---|---|---|---|---|---|
| signs | `Atlas` | 13 x 2048², SRGB8_A8, 6 levels | 290.7 | ASTC 4x4 / 5x5 / 6x6 | 72.7 / 46.5 / 32.3 |
| scene, colour | `resize` | 4 samples of RGBA16F | 53.1 | samples stay in the tile | 0 |
| scene, depth | `resize` | 4 samples of 32F | 26.5 | thrown away in the tile | 0 |
| wear of roads | `makeWear` | 2048², RGBA8 | 22.4 | ASTC 6x6, or 1024² | 2.5 |
| leaves | `makeLeaves` | 12 x 512² | 16.8 | ASTC 5x5 (alpha matters) | 2.7 |
| resolved picture | `resize` | RGBA16F | 13.3 | RGB10_A2 or gone | 0 to 6.6 |
| portraits of trees | `Flora::sit` | 9 x 512² | 12.6 | ASTC 5x5 | 2.0 |
| shadow maps | `shadowMaps` | 4 + 2 kept of 1024², 16 bit | 12.6 | as the new design says | 4 to 8 |
| letters: HUD, scrolling lines | `UI::init`, `UI::words` | 2048² and 2048x1024, R8 | 8.4 | already one byte; packing saves nothing at 4x4 | 8.4 |
| mirror, reflections, half pictures, occlusion, light in the air, glow | `resize` | half size | 19.1 | mostly gone in the new renderer | 2 to 5 |
| crowd at the fair | `Extras::upload` | RGBA16I, one layer a moment | 12.7 (E: what is missing to 498) | made within 520 m of the fair, but never given back (R) | 0 elsewhere |
| noise, waves | | 512², 16 bit | 5.6 | half the size as RGBA8 | 1.4 to 2.8 |
| cloth, roofs, bent cars, lamps | | | 4.2 | | 4.2 |
| **sum** | | | **498** | | **about 75 to 90** (signs 5x5 or 6x6) |

Not in the list of the speed test, so on top of the 498: the letters of menus and HUD, `Ink::bake`, 2048 wide, R8, up to 5.6 MB (R).
The targets alone are 112 MB (C). They go with part 1 of the new renderer, not with packing.

### Signs
- **Which format.** 6x6 keeps large letters and faces; thin white letters on dark ground get dirty edges. So choose by page: 4x4 where the painted letters are under some 40 points high, 6x6 elsewhere. One texture array has one format, so this makes two arrays and two samplers; if that costs too much in the shader, 5x5 for all (46.5 MB). To be decided by eye in the lab: Mesa unpacks ASTC on the processor, so pictures are right there.
- **ETC2** as fallback: colour with 8 bit alpha is as large as ASTC 4x4 (72.7 MB). ASTC is part of ES 3.2 (98 % of devices); the rest gets ETC2, which every ES 3.0 has.
- **A small encoder of our own, ASTC 4x4.** Only two kinds of block, both without the awkward number systems of ASTC:
  - opaque: one pair of colours, 8 bit each (48 bits), 16 weights of 3 bits (48), head 17: fits in 128;
  - with alpha: two colours with alpha, 8 bit each (64 bits), 16 weights of 2 bits (32), head 17: fits;
  - one single colour: the short "void" block, already written in `bench_looks.inc` (`patterns`).
  - 6x6: the same with a grid of weights of 6x6 at 1 or 2 bits, or a coarser grid of 4x4 spread over the block. The coarse grid is the simplest start and is what makes letters soft.
  - Way: mean of the 16 points, main direction by three rounds of multiplying with the 4x4 table of how the channels vary together, ends at the outermost points, weights by projecting, one round of least squares for the ends. Alpha: points without paint do not count for the colour.
  - Smaller copies are made on the processor, in linear light and weighted with alpha, level by level (today `glGenerateMipmap` does it).
- **Time.** 13 pages with all copies are 72.7 million points, 4.5 million blocks of 4x4, 2.0 million of 6x6 (C). At 600 to 1,200 cycles a block in plain C++: 2.7 to 5.5 thousand million cycles, that is 1 to 2 s on one core at 2.6 GHz, .3 to .6 s on four (E). With NEON a third of it. Unpainted blocks cost nothing.
- **Order.** As soon as a page is full it is packed by a helper, sent and given back. So never more than two or three pages of 16.8 MB lie in the heap, instead of 13 (218 MB at once today, C: this is the peak of the start, and on a phone with 4 GB the moment at which Android may kill the app).
- **As large as they are seen.** A point of the screen at 864 lines covers 1.26 mm for each metre of distance (field of view 1 rad, C). A sign read from 6 m needs no more than 130 points a metre, one read from 20 m no more than 40. `Atlas::add` gets the width in metres and the nearest distance from which it can be looked at, and paints with a scale: nothing in the callers' drawing changes, since `Paint` works in units. Billboards on roofs and the high signs of Times Square then need a quarter. How many pages that saves needs a count in the lab: a list of `add` with size in points and in metres. Guess: 13 pages to 7 or 8 (E).
- **Pages on demand.** The painting is already ordered by district (`paintCity`, `paintWest`, `paintEast`, `paintJersey`, `paintFair`, `Highlands::paint`). If each district begins a new page: all pages stay at half size (level 1 and smaller, a quarter of the bytes), and 4 places at full size hold the pages near the player. The shader reads `place[page]` from sixteen numbers in the frame block. 6x6: 8.1 + 4 x 2.5 = 18 MB; 4x4: 18.2 + 22.4 = 41 (C). Fetching a page of 2.5 MB from the file: 5 to 15 ms on another thread (E), sending in slices as `GpuMesh::feed` does. Only worth it if 32 MB are still too much; it is the way for WEAK.

### Buffers
| What | MB | |
|---|---|---|
| far look of the city, always there | 128.5 | M (lab, `farcity`) |
| near tiles within 150 m, dropped beyond 230 m | 24 to 120, street at noon 120 | M (lab, `nearcity`) |
| vehicles, people, animals, plants, things, guns, map | about 30 to 50 | E, the difference |

A corner is 32 bytes (`GVtx`: place 12, normal 4, picture 8, colour 4, material 4), an index 4; one flat wall is 4 x 32 + 6 x 4 = 152 bytes (R, C).
- **16 bytes:** place as 3 x 16 bit within the tile (2 mm in 128 m) + 16 bit of normal; picture 2 x 16 bit; colour as 3 bytes + 1 byte that names one of 256 finishes (kind, roughness, glow, parameter) of a table. Index 16 bit. The same wall: 4 x 16 + 6 x 2 = 76 bytes, **half** (C). Risk: pictures that repeat many times over a long wall and the page number in `u` need a scale for each part.
- **20 bytes** keeps the four material bytes: 92 bytes, 40 % less, no table, far less risk. Start with it.
- Far 128 to 77 (20 bytes) or 64; near 120 to 72 or 60.
- With far blocks as pictures (step 2 part 5) only the simple shapes in between stay: a quarter of the far city, 15 to 30 MB (E).
- `DROP_R` 230 on LOW nearer to `NEAR_R` 150, for instance 180: a third of the near tiles less while driving (E). Risk: tiles are built again when one turns round.

### Own heap: 341 to 375 MB (M). What the code explains
| What | Where | MB | |
|---|---|---|---|
| recorded lines as 32 bit numbers at 44,100 | `Audio::make`, `Voices::wave`: 194.6 s, 127 clips | 34.3 | C; the pack itself has 4.7 and is mapped |
| replay | `Recorder::ring`, `tab` 3600 x 314 x 4, `tick_` | 36.1 | C |
| dents for the replay | `DentPool`, 6000 x 1008 bytes | 6.0 | C |
| tape | `Tape`, 48 bars at 90, 29,400 a second | 15.1 | C |
| recorded car sounds | `takes`, `tyreTakes`: 61.8 s | up to 10.9 | C |
| murmur of crowds | `babble`, 40 s | 7.1 | C |
| made-up sounds, some 110 kinds with several takes | `bank` | 20 to 45 | E |
| radio queue, echoes, hall | `Radio::q`, mixer | 2 to 4 | C and E |
| cells of the collision map, 2 x 704 x 344 empty lists of 24 bytes | `World::cell`, `rcell` | 11.6 | C; with contents 20 to 25 (E) |
| heights of the hills and ways there | `Hills`, 801 x 1361 x 4 bytes | 4.7 | C |
| solids (108 bytes each), rails, things, lights, lots of the near tiles | `World::sol` ... | 5 to 15 | E |
| meshes kept after sending | `proto[].mesh` and `.glass`, `carArt.shape`, `peopleMeshes`, 40 bytes a corner | 5 to 20 | E |
| finished tiles waiting to be sent (`cm`, `cg`) and builders | up to workers + 1 tiles of 3 to 7 MB | 10 to 40 | E |
| traffic lanes, paths, map, texts, code tables | | 10 to 20 | E |
| **named so far** | | **about 190 to 270** | |
| given back but still held by the allocator | the start makes and frees hundreds of MB | 70 to 150 | E, the difference |

- One `Snap` is 33 kB; the four of them in `Game` do not matter (C).
- Pictures of the signs are not in it: `finish` gives them back with `munmap`. Neither are mesh lists after sending: `commit`, `share` and `init` of the vehicles clear them. (R)
- To know instead of guess: the lab can count with `mallinfo2` before and after every step of section 1; one more line for each step beside `loading %`. On the phone `dumpsys meminfo`, which `tools/phone/bench.sh` already reads.

## 4. Measures in the order of gain for effort
Effort: S up to half a day, M one to two days, L more. All savings are for this phone at LOW. "C" computed, "E" estimated.

### Loading (now 17 to 21 s)
| # | Measure | Saves, first start | Later starts | Effort | Risk |
|---|---|---|---|---|---|
| 1 | no mirrored materials and no `air` at LOW; made when `choose` raises the level | 3.6 to 4.5 s E | the same | S | a short pause when somebody changes GRAPHICS; `choose` must make them |
| 2 | `judge` leaves at once at `R.tier == 0` on a phone, or its answer is kept with the saved options | 1.2 s E | the same | S | none; the level WEAK needs a measurement of its own, once, kept |
| 3 | `warm` in 64 x 64 points | .3 to .8 s E | the same | S | formats and states must stay the same; check in the log that no first picture stutters |
| 4 | programs on disk | 0 | 5 to 6.5 s E (after 1) | M | drivers: see section 2 |
| 5 | signs painted, patterns made and far city cooked on other threads beside the programs | 3 to 5 s E | 1 s, more while 6 is not there | M | order of `Atlas::add` fixes the page numbers: the painting stays one thread of its own; `gRng` and other shared state must not be touched by two |
| 6 | packed signs and patterns on disk | 0 | 3 to 5 s E | M | 40 to 80 MB on the disk; key with the fonts |
| 7 | sounds wait until the title stands, or come from disk | .5 to 1.5 s E, since they take cores from steps 20 and 21 | the same | S | the title's own music and clicks first |
| 8 | the renderer's short shaders (step 2 of the work order) | most of what is left of the 5 to 6.5 s | - | in work | |
| 9 | programs on two or three threads with shared contexts | up to half of what is left E | 0 | M | drivers differ; only after 1, 4 and 8, and only if still needed |

Sum, first start: 19 - 4 - 1.2 - .5 - 4 = about 9 s, with 8 about 6. Later starts: 19 - 4 - 1.2 - .5 - 5.5 - 4 = about 4 s. (E) The aims of 10 and 6 look reachable without measure 9.

### Memory (now 1,241 to 1,332 MB)
| # | Measure | Saves MB | Effort | Risk |
|---|---|---|---|---|
| 1 | new renderer: samples and depth stay in the tile, no resolve, few half pictures | 95 to 105 C | in work | |
| 2 | signs as ASTC (5x5 for all, or 4x4 and 6x6) | 218 to 258 C | M | thin letters: look at every page |
| 3 | recorded lines read from the mapped pack while they play, not unfolded: one table of 256 values and a step of 24,000/44,100 | 34 C | S | none for the ear if the step stays the same between two points |
| 4 | tape, murmur, made-up sounds as 16 bit numbers | 20 to 35 C and E | S | none audible |
| 5 | after loading once `mallopt(M_PURGE, 0)`, and again after a jump across the map | 30 to 100 E | S | one call; Android 9 and later. Measure first |
| 6 | corners of 20 bytes, indices of 16 bits | 51 far + up to 48 near C | M | every place that makes a `GVtx`; picture must not change |
| 7 | leaves, portraits, wear, noise packed or smaller | 44 C | S after 2 | road cracks: 1024² may be too soft right in front of the camera |
| 8 | far city as pictures | 40 to 60 more E | in work | |
| 9 | crowd of the fair given back when he is 700 m away | 13 E, only after a visit | S | `Extras::make` builds it again on another thread; two thresholds, so that it does not go to and fro |
| 10 | replay of 15 s instead of 30 on WEAK | 18 C | S | shorter replays: a feature gets smaller, so only with the owner's word |
| 11 | signs as large as they are seen; pages on demand | 10 to 20 more C | M to L | only for WEAK |
| 12 | collision map as one list with starts instead of 484,352 lists | 10 C | M | the game reads it everywhere |

Sum with 1 to 7: 1,290 - 100 - 240 - 34 - 27 - 50 - 80 - 44 = **about 715 MB** (E). With 8 and 9: **about 650**. So the aim of 700 needs the far city as pictures or 16-byte corners; there is little to spare. For WEAK, further: 720 instead of 864 lines hardly counts then; 11, a shorter near range (`NEAR_R` 100: 40 to 60 MB, E), shadow maps of 512: **480 to 550**. Under 500 is the hardest of the four aims and not certain.

## 5. What is unsure, and how to find out
1. Seconds of every step on the phone: `Window::loading` already writes them with `GRIDLOCK_BENCH` set, and `makeProg` a line for each program. One cable run of `bench.sh` answers both. First thing to do; most (E) in section 1 hang on it.
2. Whether the driver compiles side by side, and how large and quick its binaries are: a word `programs` in the speed test, result on the page, one parcel.
3. Whether a first picture stutters although the program came from disk: some drivers finish a program when it is first drawn with. `warm` therefore stays.
4. The own heap: names above cover about two thirds. `mallinfo2` in the lab for each step.
5. How ASTC signs look: all 13 pages before and after, at 100 and 200 %, by eye, and the error of each block as a limit in the suite.
6. Counted memory: Android counts pages, not bytes asked for. The driver may round every texture up. Only the phone tells.
