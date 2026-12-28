# The drawing thread: from 29-34 to about 20 million cycles a picture

Study by reading, 28 December 2026. Nothing was built or run for it.
**[M]** measured on the phone, in the reports. **[L]** the lab's log: one core of a PC, no graphics driver behind it. **[R]** read in the code. **[E]** estimated.

## 0. Three things first

1. **The known street numbers are milliseconds, not millions of cycles.** 3.1 / 2.4 / 2.4 / 2.1 / .7 / .6 add up to 11.3 of the 14.5 ms this thread works [M]. They fit the row "street" of `flat-colours-55-percent.txt` only as milliseconds: sending 2.4 + calls 2.4 + 1.0 for the rest is its "driver 5.8"; choosing 3.1 + bodies 2.1 + things .7 + 1.4 for the rest is its "scene 7.3"; traffic .6 + .8 is its "steps 1.4". One millisecond in the street is 2.31 Mcycles (33.5 / 14.5). **These parts are 2.3 times larger than believed, and only about 3 ms are "spread".**
2. **The lines "BENCH cpu" and "BENCH work" are not in the two files.** Of each place only the sums steps / scene / driver were kept. A full row of marks for all eight places exists only from the lab. Section 2 joins both. The next run on the phone must keep these lines.
3. The aim, 20 Mcycles, is 8.7 ms at 2.31 GHz. In the street 13.5 Mcycles or 5.8 ms must go. (All runs with flat colours: 28.6 to 36.8 Mcycles; the worst is Times Square at 80 % of the lines [M].)

## 1. One picture, in order [R]

| # | part (mark) | functions | loops over | gets memory | other cores / waits |
|---|---|---|---|---|---|
| 1 | steps, 120 a second, two a picture | `Game::tick`: `fairground.step`, `player.step`, `traffic.step`, `lots`, `police`, `cars`, `crunch`, `arsenal`, `fires`, `life`, `fauna`, `missions` | 560 agents of the traffic, 88 + 26 people, vehicles, 28 animals | a whole new `Snap` a step (`prev = cur; cur = Snap()`), then `recd.push` | nothing |
| 2 | camera | `mixSnap`, `mcam.update` / `cam.update` | every list of the snapshot | - | nothing |
| 3 | tiles | `World::stream` | all tiles three times | three small lists a picture | wakes **every** builder thread twice a picture (`cv.notify_all`), also without work: up to 600 wake-ups a second with five of them; `feed` sends up to 1.5 MB |
| 4 | sound | `Game::mix`, `ears.hear` | vehicles, people | - | hands over to the sound thread |
| 5 | city | `World::draw` | all tiles, their props, plants, lamps | keeps its lists | nothing |
| 6 | figures | `player.draw`, `Life::draw`, `fauna.draw`, `police.draw`, `drawRiders` | all people, near and far | meshes are kept | `Crew::share`: `personSkel`, `drawPerson` / `drawFar`, lots of 1, 3, 6 or 16 people; the caller helps, then **waits for the slowest** |
| 7 | vehicles, things | `cars.draw`, `traffic.drawSignals`, `harbor`, `missions`, `fairground`, `crunch`, `stands`, `fx.emitQuads` | vehicles in view, signals, marks, smoke | - | nothing |
| 8 | light | `environment`, `lampLights`, `airLights`, `gridLights`, `sortInsts` | all lamps; at night up to 480 lamps into 96 x 96 cells of 16 places | `stable_sort` gets a second list every picture | nothing; two texture uploads at night |
| 9 | choice, 1 | the four shadow boxes | 4 | - | nothing |
| 10 | send, 1 | `GpuMesh::flow` = `brew` + `commit` | all corners and triangles that move | `glBufferData` twice, new memory at the driver every picture | `brew` shares twice (corners, then triangles); waits both times. One share is one mesh, so the largest mesh holds up the rest |
| 11 | choice, 2 | `hang`, `Veil::finish`, `pick` x 1 (main) + x 3 (thinned, if any) + x 2 (shadows on Low) | large walls of all tiles in view, up to 400 of them into 320 x 192 numbers; all queued things once per `pick` | a list per `pick` | **nothing. All of it on this thread** |
| 12 | send, 2 | `glBufferData` for instances (80 bytes each) and `Frame`; bends of cars into a texture; 14 textures bound | - | new memory at the driver | the driver |
| 13 | shadows | `cast`: map 0 whole in every picture (`see` over all tiles), map 1 copied and only what moves added; the still parts of 1, 2 and 3 only when sun or place have moved | all tiles and their chunks | - | the driver |
| 14 | main | list of all tiles copied and `stable_sort`ed by distance; `see` with the veil; walls once for their depth alone, then five families of `opaque`; panes; particles; rain | all tiles, chunks, batches | list, sort | the driver |
| 15 | after, flat | last passes; `front.paint`: text and buttons | letters | `glBufferData` | the driver |
| 16 | swap | `gwSwap` | - | - | waits for screen and graphics chip; not counted in "worked" |

Two properties of this order cost most:
- **The veil comes after the bodies.** People and cars are bent, brewed and sent although a building hides them. `Life::draw` asks only for the edge of the picture and the distance. `Garage::draw` does not even ask for the edge: every vehicle up to 420 m queues body, lamps and wheels, also behind the camera; `pick` throws them out later, in each of its rounds.
- **The parts run one after the other.** The thread has three helpers, but only parts 6 and 10 use them, and each time it waits at the end.

The marks count this thread alone. What helpers do for the bodies is not in any number here, only in the warmth.

## 2. The numbers

**The phone, flat colours, 55 % of the lines [M]**; the split of the cycles by share is mine.

| place | worked ms | Mcycles | steps ms (%) | scene ms (%) | driver ms (%) |
|---|---|---|---|---|---|
| title | 13.9 | 28.6 | .8 (6) | 5.0 (36) | 8.2 (59) |
| street | 14.5 | 33.5 | 1.4 (10) | 7.3 (50) | 5.8 (40) |
| Times Square, night | 13.7 | 34.4 | 1.5 (11) | 7.1 (52) | 5.0 (37) |
| rain | 14.4 | 32.7 | 1.5 (10) | 7.2 (50) | 5.8 (40) |
| fast | 14.6 | 29.1 | 1.4 (10) | 7.2 (50) | 5.9 (41) |
| chase | 14.8 | 33.3 | 1.8 (12) | 7.3 (50) | 5.6 (38) |
| Mud Bowl | 13.6 | 34.4 | 1.4 (10) | 5.1 (38) | 6.9 (51) |
| river | 14.6 | 30.7 | 1.4 (10) | 8.0 (56) | 5.0 (35) |

steps = marks 1; scene = camera to light and choice; driver = send, shadows, main, after, flat.

**The lab, milliseconds a picture and share of the sum [L]** (work of this thread without waiting, the lower of two or more runs, Low, 1280 x 720)

| mark | title | street | times | rain | fast | chase | bowl | river |
|---|---|---|---|---|---|---|---|---|
| traffic | .04 | .18 | .24 | .25 | .19 | .16 | .03 | .21 |
| cars | .00 | .00 | .00 | .00 | .02 | .10 | .16 | .00 |
| people | .00 | .05 | .08 | .08 | .06 | .07 | .02 | .06 |
| other steps | .07 | .15 | .11 | .11 | .10 | .12 | .11 | .10 |
| camera, tiles, sound | .04 | .07 | .07 | .07 | .07 | .08 | .06 | .07 |
| city | .01 | .05 | .03 | .04 | .02 | .05 | .01 | .04 |
| figures | .23 | .51 | .57 | .46 | .40 | .38 | .33 | .70 |
| vehicles | .01 | .09 | .13 | .11 | .10 | .18 | .03 | .07 |
| things | .05 | .21 | .10 | .06 | .07 | .05 | .31 | .05 |
| light | .01 | .07 | **.29** | .08 | .03 | .08 | .14 | .06 |
| **choice** | .49 | **.89** | **.96** | **.90** | .68 | **.88** | .48 | .74 |
| send | .02 | .22-.43 | .36 | .33 | .36 | .34 | .32 | .39 |
| shadows | .03 | .04 | .04 | .04 | .03 | .04 | .00 | .04 |
| main | .56 | .42 | .32 | .40 | .27 | .33 | .64 | .18 |
| after, flat | .02 | .05 | .05 | .05 | .07 | .08 | .06 | .06 |
| **sum** | 1.58 | 2.96-3.4 | 3.34 | 2.97 | 2.46 | 2.92 | 2.68 | 2.77 |
| share of choice | 31 % | 27-30 % | 29 % | 30 % | 28 % | 30 % | 18 % | 27 % |

### What the numbers say
- **Work, not waiting.** On the phone the clock sum steps + scene + driver equals the worked time within .2 ms in all eight places [M]. So this thread hardly ever waits for helpers or driver. Every saving has to take work away from it.
- **From the lab to the phone: times 3.3** where only the game's own code runs [E, from four pairs in the street: choice 3.1 / .94, figures 2.1 / .65, things .7 / .21 give 3.3, traffic .6 / .20 gives 2.9]. The rule gives Times Square 7.0 against 7.1 measured, chase 6.5 against 7.3, bowl 4.6 against 5.1. It fails for title, fast and river: the phone needs 2 to 2.5 ms more there than the rule says. Reason not known; suspects are tiles that arrive (fast) and the many far tiles.
- **The driver itself** is what is left over: calls 2.4 - 3.3 x .43 = 1.0 ms, sending 2.4 - 3.3 x .43 = 1.0 ms in the street [E]. The other 2.8 ms of "sending" and "calls" are the game's own code: `brew`, `see`, sorting, walking through lists. The same sum over the whole of "driver": title 6.1, street 2.7, Times Square 2.5, rain 3.1, fast 3.5, chase 3.0, bowl 3.5, river 2.8 ms.
- **Title and bowl stand out.** The title makes 852 single calls [L], at about 5 µs that explains most of its 8.2 ms. The bowl has only 335 calls and still 6.9 ms: calls do not explain it, something there grows with its million triangles.
- **Few calls alone do not help.** With flat colours, leaving out all beyond 40 m took away 483 of 593 calls in the street and only 1.6 of 12.6 ms; Times Square 382 calls and 2.5 ms, chase 354 and nothing, bowl 248 and 3.5 ms [M]. Over the four places that is about 5 µs a call with all that hangs on it [E]. **About 10 ms stay although almost nothing is drawn.**
- **Fixed, the same everywhere:** steps 1.4 ms, sending .32 to .39 in the lab, half of the choice (.48 even in the bowl and on the title, where hardly a wall stands: clearing, filling and reading the veil), camera, tiles, sound, last passes.
- **Grows with the scene:** the other half of the choice (tall streets), figures, vehicles, light (night: four times the day), main (bowl: 320 calls for tiles).

## 3. Where the large savings are

Street, phone. ms x 2.31 = Mcycles. Nothing here was tried; expect the gains to be wrong by a third either way.

| # | what makes it slow [R] | better way | saves [E] | risk |
|---|---|---|---|---|
| A | `see` for main, two shadow maps and panes, and `hang`, run on this thread one after the other. `runs` is one list for all views, so nothing can run side by side | `see` writes into a list of its own for each view. When `World::draw` is done, helpers do veil + main + panes and the shadow maps while this thread does the bodies | 2.3 ms, 5.3 Mc: choice 3.1 less the picks (.4), plus .5 of `see` in shadows and main, less .9 for handing over and what is not ready | a helper on a small core is late: the thread takes over what nobody has begun, as `Crew::take` does |
| B | bodies are made before the veil is known | first the veil, in four strips of rows (`crew.share(4)`, no two touch the same number), then ask it before `personSkel`, `drawPerson` and the vehicles | .8 ms, 1.8 Mc, if a third of the bodies stands behind houses | who is hidden may still throw a shadow into view: only skip beyond the reach of map 1 (48 m), or test body and shadow together |
| C | `Veil`: 61,440 numbers cleared and filled, `finish` reads them all one at a time (the least of 64, which the compiler may not do four at a time without permission) | four at a time by hand (NEON / SSE), or 160 x 96 on the phone | .4 ms, .9 Mc | the small one hides less: count calls and triangles |
| D | `drawPerson` builds every body anew from tubes, `brew` packs, sorts and copies it, `glBufferData` sends it: three times over the same corners | middle and far people (more than about 21 m) bent by the chip. `Extras` does it: corners of ready-made moments in a texture, two of them blended, two numbers a person. Walking 8 moments, standing and talking a few more | 1.5 ms, 3.5 Mc: half of figures (2.1), of `brew` (1.4) and of the upload | six bodies against a whole wardrobe: more bodies, or colours for top, trousers, hair. Change at 21 m must not show. The largest piece of work here |
| E | `glBufferData` for corners, indices, instances, `Frame`, particles, halos, letters: the driver finds new memory each time | one buffer for three pictures with fences; written straight by the helpers inside `brew`. This phone lists `GL_EXT_buffer_storage` [M]; without it `glMapBufferRange` unsynchronized, in every ES 3 | .7 ms, 1.6 Mc | a missing fence shows torn bodies; the lab must look at pictures in a row |
| F | `GpuMesh::instances`: 8 calls for one drawn group: bind, bind, five `glVertexAttribPointer`, draw. Lab, street: 1,320 pointer calls for 264 groups [L] | ES 3.1 has `glBindVertexBuffer`: the layout stays in the vertex array, one call sets the start. 3 calls instead of 8. Later: instance data from a texture by `gl_InstanceID`, as bends of cars already are | .3 ms, .7 Mc | the PC (GL 4.1) keeps the old way: two paths |
| G | walls are drawn once for depth alone: 112 calls in the street, 91 in Times Square [M] | not on the phone; the chip sorts by itself what lies in front if the near comes first | .5 ms, 1.1 Mc | belongs to step 2 of the plan; do it there |
| H | shadow maps: 173 and 222 calls a picture [M]. The still things in the smallest map are drawn anew every picture | keep them as maps 1 and 2 do, in steps of some metres | .3 ms, .7 Mc, and work of the chip | larger steps need a slightly larger map |
| I | sorting: main sorts all tiles with a comparison that works out two distances each time; `sortInsts` moves whole records of about 110 bytes | work out the distance once, sort pairs; sort numbers, not records | .3 ms, .6 Mc | none, the order stays the same |
| J | night: `gridLights`, .29 in the lab, about 1 ms at Times Square [E]; then 295 kB of cells are sent every picture | lamps that stand still come ready with their tile; or let a helper do it. The new renderer may not need the cells at all | up to .9 ms at night | wait for the design of the lamps |
| K | `World::stream` wakes all builders twice a picture for nothing: 120 to 240 rounds a second for up to 6 threads | wake them only when a job was added | .05 ms here, but calmer cores and less warmth | none if `approach` tells as well |
| L | the build for the phone uses plain `-O2` | profile from a run of the lab, given to the compiler (PGO) | 5 to 10 %: .7 to 1.4 ms, 1.6 to 3.3 Mc | never tried; a profile from a PC may fit badly |

Small and not worth a commit of their own: names of uniforms compared as text (`Prog::u`), `pick` running up to six times (all together .11 to .15 ms on a PC [M, PC]).

**All tiles in one buffer** (as the far city already is) would spare most of the 430 changes of vertex arrays [L] and join neighbours. Gain .3 to .6 ms [E], but it needs a manager of holes while tiles come and go. Only after A to F. This phone does not list `multi_draw` [M].

**Sum for the street [E]:** A 2.3 + B .8 + C .4 + D 1.5 + E .7 + F .3 + G .5 + H .3 + I .3 = 7.1 ms on paper. They overlap (A with C, B with D), so count on 5 to 6. That is 14.5 to about 9 ms, or 33.5 to about 21 Mcycles. **The aim is reachable, but without D or L there is no reserve.**

## 4. The steps of the world

Two steps a picture at 60: 1.4 ms or 3.2 Mcycles in the street, 1.8 ms in the chase, .8 on the title [M]. Lab, share of the steps: traffic 47 % in the street, 54 % in Times Square; people 14 to 19 %; notes (`Snap`, `Recorder`) 9 %; cars 50 % in the bowl, 22 % in the chase [L].

| idea | saves [E] | does it play the same? |
|---|---|---|
| `Traffic::step` already staggers: thinking every second step for real cars, every fourth for the rest, `parked` every fifth [R]. But `sort` and `obstacles` go through all 560 agents every step. Every second step is enough: a car moves 12 cm meanwhile | .15 ms | nearly: distances are 8 ms old. Test with `suite road`, `smooth` |
| `prev = cur; cur = Snap()` copies and clears everything twice a picture: change places of two snapshots, clear only what is used | .05 ms | yes, exactly |
| `Recorder::push` on a helper. The next step reads it (`Traffic::obstacles`, stunts), so only the last step of a picture can hand it over | .05 ms | yes, if the next step and a replay wait for it |
| people far from the player think every second or fourth step, as the traffic does | .1 ms | nearly. Not read in depth |
| all steps on another core while the last picture is drawn | 1.4 ms | **not advised.** Drawing reads living things beside the `Snap` (`missions`, `W`, `hero`, `gTime`), so it means locks everywhere, and every touch of a button shows one picture later |

The steps are 10 % of the work. They are not where the time is. Do them last.

## 5. Plan, best gain for the effort first

Each line is one commit. Test for all of them: the lab's pictures before and after are the same (or the named difference), counts of calls, triangles and bytes, `lab cost`, `busy()` round the part itself, then `suite`.

| # | commit | saves | own test |
|---|---|---|---|
| 0 | The speed test on the phone keeps its "cpu" and "work" lines; marks split: `hang`, `see`, `pick`, `brew`, upload, `sort` | 0, but shows where the 2.3 ms of A lie | the lines are in the file; sum of marks = worked |
| 1 | I + K: sort pairs and numbers, wake builders only for work | .3 ms | order of tiles and instances equal to the old one, all eight places |
| 2 | A1: `see` with a list of its own for each view; still on one thread | 0 | same calls in the same order |
| 3 | A2: veil, main, panes, maps on helpers while bodies are made | 2.3 ms | same calls; 1,000 pictures with helpers held up at random; run once with no helpers |
| 4 | B: veil before the bodies, in strips; hidden bodies left out | .8 ms | same picture; count of bodies made; a walk round a corner, picture by picture |
| 5 | E: three pictures in one buffer, written by the helpers | .7 ms | bytes sent; bodies in 100 pictures in a row |
| 6 | F: `glBindVertexBuffer` on ES | .3 ms | pointer calls from about 1,300 to 0 |
| 7 | C: veil four at a time | .4 ms | veil equal to the old one, number by number |
| 8 | H: still part of the small map kept | .3 ms | shadows while walking, driving, turning |
| 9 | D1: far people (more than 46 m) from ready-made moments | .4 ms | picture of a crowd, near and far; count of corners sent |
| 10 | D2: middle people (21 to 46 m) as well, more bodies and colours | 1.1 ms | the change at 21 m, by eye, at walking pace |
| 11 | J, L, section 4 | rest | night at Times Square; `suite road`, `smooth` |

G comes with the renderer of step 2. After commit 4 the phone should be asked: a short run of 0 to 4 with its new lines tells whether D is needed.

## 6. Not known
- How "choice" divides on the phone into `hang`, `see` and `pick`. The old clocks (1.1 to 1.4 ms for `hang` on a PC) are from before the walls were sorted by size.
- Whether helpers run on large or small cores there, and how long waking takes. A stands or falls with it.
- What the driver does in "sending": new memory or waiting inside the call. "Worked" counts only the first.
- Why title, fast and river take longer than the rule says, and why "driver" is 8.2 ms on the title.
- The new renderer will change calls, maps and lamps. F, G, H and J must be looked at again then.
