# The far city on the phone: how it is drawn today, and how it could be drawn for a tenth

Study of 28 December 2026 for step 2, part 5 of `docs/PHONE.md`. Nothing was built or run for it.
Every number says where it comes from: **[M]** measured, in the reports or tables of the project; **[R]** read in the code; **[C]** computed here from those; **[E]** estimated.
"Point" is a point of the picture at 80 % of the lines (1920x864, view 1.0 rad high): 1.26 m wide at 1 km [C].

## 0. The result in short
1. The coarsest level of detail drops parts below 0.4 m [R]. By the game's own rule for LOW (parts up to 2.6 points may go) that is right at about 120 m [C]. At 1 to 3 km the rule would allow 3 to 10 m, so far blocks are drawn 8 to 25 times finer than the game itself asks for [C]. That is the main cause of the 796 thousand triangles.
2. So the first cure is a *simpler shape*, not a picture: houses as boxes with the baked front textures of part 2. Parallax, depth, sun, night windows and rain stay right by themselves, nothing has to be drawn again.
3. Pictures pay only where a block is far and turns slowly, beyond about 1,400 m. Nearer they go stale every few metres of the way.
4. Mixture: near tile to 150 m as today; full boxes to 600 m; bare boxes to 1,400 m; a picture for each block beyond; a ring for hills and horizon.
5. Mud Bowl: 1,075 thousand triangles become about 250 to 300 [E], the far city in it about 20 to 30. Its share of the chip's work falls from 10.4 [M] to about 1 to 1.5 Mcycles [E].
6. Memory: about 45 to 50 MB instead of 128.5 MB, without pictures about 20 [E].
7. Pictures are drawn again at a fixed pace: at most 2 a frame, each a small pass of its own.
8. The streets gain less (440 to about 335 thousand [E]). There the near city is the cost, and cars and things on the pavement.
9. Boxes alone bring more than nine tenths of the gain. Build them first, look at them, then add the pictures.

## 1. How it is drawn today
**The way of a tile [R].** `World::listTiles` cuts the world into tiles. `World::init` builds the far look of all of them at the start (`buildFar`, `cook`) and puts it into shared buffers (`GpuMesh::share`). `World::stream` builds the full look when a tile is nearer than 150 m (`NEAR_R`) and drops it beyond 230 m (`DROP_R`). `World::draw` hands over one of the two; for 0.7 s (`SWAP`) both, which share the four samples of each point in quarters (`R.fades`, `glSampleMaski`). `Renderer::see` leaves out what is outside the view or behind the `Veil`, and picks the level of detail for every chunk.

| Kind | Tiles [C from `listTiles`] | Size, m | Far look [R] | Triangles, bytes |
|---|---|---|---|---|
| blocks | 348 | 176 x 76 | `blockFar`: the same houses as near by (`cityBlock`, `raise`), only without props and solids | about 1,500 a block in the Mud Bowl's view [C, see below] |
| Hudson and East River shore | 27 + 27 | one street each | piers, ships beside them | not known one by one |
| Central Park | 16 | 132 x 127 | ground, trees as cards | |
| ends of the map | 12 + 15 | 176 x 110 | a row of houses | |
| Hudson bridge | 13 | 100 long | deck, towers, cables | |
| New Jersey | 80 | 175 x 135 | town, cliff, fair, yard with cranes | |
| city beyond the map (`Outer`) | 55 | several blocks | one form only, no levels worth the name (chunks of 960 m) | 225,000 and 16 MB [M] |
| water with `Kit::horizon` | 1 | all of it | river, next towns, refinery, about 500 gabled houses, bridges, 700 crowns | |
| hills / massifs / ridges | 170 / 8 / 55 | 160 / 800 / up to 7,000 | hills only within 650 m; else a mesh for each massif; ridges coarser outwards | |
| all | 827 | | | 128.5 MB, 136.6 near the hills [M] |

**What it costs [M, flat colours].** Mud Bowl: beyond 500 m 796 thousand triangles: buildings 658, plants 94, streets 45; 122 calls; 10.4 of 20.4 Mcycles. Everything beyond 150 m left out at 55 % of the lines: 1,065 to 212 thousand triangles, 18.5 to 3.5 Mcycles, 115 to 19 MB read. That is about 17 to 18 cycles and 110 bytes for each triangle [C].
**Why so many [C].** From the Mud Bowl 347 of the 348 blocks are in view, the nearest 1,040 m away, the farthest 3.3 km. 658 thousand by 347 blocks and some 40 outer tiles is about 1,500 a block, on 40 to 120 points of width.
**Why nothing is hidden [R, C].** The `Veil` takes a wall only if its area is more than 0.003 of its distance squared: 3,000 square metres at 1 km, 12,000 at 2 km. In the street that is every house, from the cliff only a few towers. So behind the first row all rows are drawn.
**Levels change hard [R].** Near and far tile fade into each other, but the four levels inside a mesh switch at once, chunk by chunk.

**What of it changes [R]**
| What | How | What it means for a form that is kept |
|---|---|---|
| sun, sky light, haze | every frame in the shader; the shadow map of the skyline (760 m to each side) is redrawn at most every 45 frames, from the same far tiles | a picture grows stale, a box does not |
| lit windows | a roll of the dice for each window against `uHomes`; from 150 to 1,100 m up to 2.5 times brighter (`glint`) | the share of lit windows changes over the evening |
| wet, rain | shine of the ground, thicker haze | far off mostly haze |
| ships (4 make waves), wheel of the fair, traffic | drawn as moving things, not in tiles; traffic seen from the air is painted by the road's shader beyond 230 to 300 m | never part of a picture |
| cranes, bridge, yard | stand still, in tiles | can be boxes |
| screens of Times Square | moving pictures in the shader | glow on the box behind it is enough from 600 m |

## 2. The ways, compared
Error of a flat picture: when the eye moves sideways by b metres, a point h metres before or behind the middle slides by b x h / D² (in radians). One point of error for a block that is 76 m half deep: b = 6 m at 600 m, 17 m at 1 km, 33 m at 1.4 km, 67 m at 2 km, 150 m at 3 km [C].

| Way | Good | Bad | Verdict |
|---|---|---|---|
| A. A picture of each block from the present direction | 2 triangles; smooth edges and no shimmer by its smaller copies | stale by motion, sun, hour; edges need `discard` or blending, layers behind each other are shaded several times; a pass for each refresh | beyond 1,400 m |
| B. A ring of skyline panels round the eye | cheapest of all to show | one panel holds things from 1 to 3 km: one point of error after 5 m of way at the Mud Bowl [C], and then the *whole* city is drawn again | only for what is beyond 4 km: ridges, next towns, haze |
| C. Boxes with baked fronts | never stale, right depth, live light and windows, mirror image and shadow from the same mesh, no passes, no `discard` | 80 to 600 triangles a block; plain close by | the workhorse, 150 to 1,400 m |
| D. Mixture | each where it is best | three changes to hide | proposed |

**How often pictures would have to be drawn again** (blocks of the map in view, one point of error, all of them at this speed) [C, a grid of 348 blocks, no hiding]:
| Where, speed | in view at 150-600 / 600-1,400 / 1,400-2,400 / farther | redraws a second for these distances |
|---|---|---|
| street, walking 2 m/s | 22 / 113 / 99 / 0, nearly all hidden by the Veil | 12 / 10 / 3 / 0 |
| Mud Bowl, a car at 16 m/s | 0 / 28 / 158 / 161 | 0 / 12 / 29 / 12 |
| Hudson bridge, 30 m/s | 18 / 93 / 179 / 41 | 154 / 118 / 59 / 7 |
| boat on the river, 25 m/s | 10 / 109 / 160 / 51 | 42 / 120 / 47 / 8 |
| roof in Midtown, 2 m/s | 24 / 103 / 17 / 0 | 12 / 7 / 1 / 0 |
| helicopter over Midtown, 60 m/s | 24 / 83 / 4 / 0 | 336 / 186 / 4 / 0 |
| helicopter over the river, 60 m/s | 20 / 99 / 166 / 36 | 229 / 255 / 121 / 14 |
| mountain, 20 m/s | 0 / 0 / 0 / 348 | 0 / 0 / 0 / 23 |

Pictures from 1,400 m need at worst 135 redraws a second, about 2 a frame. From 600 m it would be 390, 6 to 7 a frame, and from 150 m more than 600. That is why the border lies at 1,400 m.

## 3. The design
### Forms and distances
| Form | From, to (metres to the edge of the block) | Made of | Triangles a block [E] |
|---|---|---|---|
| near tile | 0 to 150, kept to 230 | as today | thousands, not the subject here |
| S1 full boxes | 150 to 600 | every house a box with its own front, colour and height; one strip for the cornice; tanks, stair heads, set-backs as five-sided boxes; trees as cards | 300 to 600 |
| S2 bare boxes | 600 to 1,400 | neighbours whose roofs differ by less than 1.5 m joined; no strips, no tanks below 3 m; trees as one low body | 80 to 150 |
| P picture | 1,400 to 4,000 | one flat piece cut to the outline of the block in eight corners | 6 |
| ring | beyond 4,000, and all hills beyond 2,500 | 16 panels round the eye, 256 x 64 points each | 32 in all |

- Landmarks (towers over 150 m, bridges, gas works, stacks) stay boxes at every distance: some 40 of them, 100 to 400 triangles each. They make the skyline, and their edges are what the eye follows.
- The distances are for 80 % of the lines and grow with the lines and with the zoom: choose by size on the screen (metres in a point), with 10 % of slack both ways.
- S1 and S2 come from the same plan (`plan(b)`, `raise(l)`, `l.tier`), written as a second, small builder, not by `partLevels`: merging corners in cells of 3 m would bend the walls and their texture coordinates.
- `Outer` gets the same two forms and pictures; a tile of it is cut into its blocks.

### The front textures
Shared with part 2 (materials). A sheet of 16 fronts (8 styles of `M_FACADE`, 6 of `M_CURTAIN`, 2 for works and rear walls), each 256 x 256 points over 8 bays and 8 floors, ASTC 6x6 (ETC2 as fallback) with smaller copies: 16 layers x 65,536 x 0.44 bytes x 1.33 = 0.6 MB for each of two sheets [C]. Sheet one: colour. Sheet two: window share, glass share, brightness of the window at night, shade.
The smaller copies must be made so that the *mean* stays right (share of glass and of lit windows), else the wall changes its brightness with the distance.

### The pictures
- **Size.** A block is at most 192 m across its corners. At 1,400 m that is 108 points, at 2,000 m 76, at 2,800 m 54, at 4,000 m 38 [C]. So 128 x 128 up to 2,400 m and 64 x 64 beyond, never more than about 1.7 points of the picture for one on the screen and never less than one. Blocks with a tower over 110 m but below 150 m: 128 x 256.
- **Store.** Two array textures, SRGB8_ALPHA8 with smaller copies: 256 layers of 128 x 128 (22.4 MB) and 256 layers of 64 x 64 (5.6 MB), together 28 MB [C]; 256 layers is what ES 3.1 promises. From the Mud Bowl 158 blocks of the map need the large size and 161 the small one [C]. The city beyond the map has several hundred blocks more; there one large picture holds four blocks (352 x 152 m), some 90 of them in view [E]. WEAK: half as many lines, so 64 and 32, 7 MB.
- **Why layers and no big atlas.** Each layer is cleared, drawn and stored as a whole. Part of an atlas would make the chip fetch the rest of its tiles back from memory.
- **What is in it.** Finished colour with sun and windows, *without haze*; coverage in the fourth number, colour multiplied by it. Haze is added when it is shown, from the distance. So fog and rain need no redraw. Colour is stored as the square root of colour / 4, so that lit windows keep their strength.
- **Drawn from** S2 (S1 for 128 x 256): 80 to 600 triangles, orthographic towards the middle of the block, four samples that stay in the tile, no depth stored.
- **Shown** as a flat piece through the middle of the block, turned to the eye about the upright axis, tilted when he looks down more than 20 degrees.

### When a picture is drawn again
Each picture has a debt; the two largest debts are paid in every frame. The debt is the largest of:
| Cause | Full debt at | How often [C, E] |
|---|---|---|
| direction | error of 1 point: b x h / (D² x point) | table above, 1 to 135 a second |
| height of the eye | the same formula with the depth of the roofs | helicopter climbing, rare |
| sun | 3 degrees | DAYLENGTH |
| lit windows, lamps on or off | share changed by 0.06 | some 12 times in an evening |
| rain, cloud (sun gone) | light changed by 8 % | once in a change of weather, spread over 3 seconds |
| distance | more than 1.5 points on the screen for one of the picture | rare |

If he turns, nothing is due: the direction *to the block* does not change. After a jump (taxi, flight, restart) up to 200 pictures are missing: S2 stands there meanwhile, see fallback.

### What it costs in a frame [E]
- 2 passes of 128 x 128, each 20 x fewer points than one line-band of the screen (33 thousand points together, 2 % of the main view), 200 to 1,200 triangles, 2 to 6 calls. About .05 to .15 Mcycles and 0.2 MB written. The fixed price of a pass on this chip was never measured: ask the phone (section 5).
- Smaller copies by `glGenerateMipmap` on one layer view is not offered in ES 3.1: draw the next two sizes with a copy from the size above (2 tiny passes more), or render the picture at its three sizes. Simplest: three sizes only, all from the same call list.

### Parallax and order between blocks
- Between blocks parallax is exact: each picture stands at its own middle. Only inside a block it is off, by at most the one point of the table.
- Order: in a grid of blocks that do not touch, one block can hide another only if that one lies farther in *both* directions of the grid. So the order of the middles along the view direction is always right [C]. Pieces of neighbours may cross in space, therefore every piece gets one flat depth, that of its middle, and is drawn far to near with blending, after all solid things of the main pass and before the glass. No depth is written point by point (`gl_FragDepth` would switch off the early test).
- Blocks larger than one cell (Javits, Rockefeller, stations) are cut at the grid lines, or stay boxes.
- Layers behind each other: from the Mud Bowl 13 blocks deep, but low ones hide behind the first rows. Pieces cut to the outline, and pieces of which nothing shows above the row before them left out (one height for each of 64 directions, computed on the processor): about 2 to 2.5 layers instead of 5 [E].

### Hiding the change
- S2 to picture: the picture is drawn *from S2*, with the same light and the same textures, at one point for one or more. At the moment of the change both look the same up to the filter. Then 0.4 s of blending the piece over the boxes, only for blocks at rest in the order (no two neighbours in the same moment).
- Picture to its newer self: the new one goes into a free layer, and the shader blends from the old to the new over 8 frames (two reads during that time only). With one point of error nothing jumps.
- S1 to S2: same boxes, roofs joined. Fade by quarters of the samples as today for 0.4 s. It needs the four samples, which part 1 has.
- Near tile to S1: as today, `SWAP`. This is the visible one, because tenements lose their fire escapes at 150 to 230 m. The front texture must have the stairs' shadow painted in (one of the 16 fronts).
- Haze is worked out for each corner, the same formula in all forms.
- No shimmer: windows are finer than a point from about 1.3 km on; the smaller copies average them, and never may a form roll dice by point on the screen.

### Night
- In boxes: sheet two says where a window is and how bright; whether it is lit comes from a hash of house and floor against `uHomes`. Where a point holds several windows, the mean is used, with a slow variation from house to house (one hash for each 4 x 4 windows), so that the wall does not become an even grey glow. Today's `glint` stays: farther means brighter, up to 2.5 times.
- In pictures the same shader has drawn it. At 1 point for 1.3 to 1.8 m thousands of windows become grains of light of one or two points. They stay in place on the wall because the picture is kept, which makes them calmer than today.
- Windows that go out one by one over the evening: each redraw takes the present `uHomes` with the same dice, so windows only go on or only go off, never flicker.
- Red lamps on towers, signs on roofs, bridge lights: sprites from a list of about 300, not in pictures.

### Mirror image in the river
- Today LOW has no true mirror image; the water sees a made-up low skyline (`envOpen`) [R].
- With boxes and pieces it can be had: the far forms alone, turned over at the water, into the small picture of sky and town of part 4 (320 x 144), 15 to 25 thousand triangles without S1, every second frame or only when he moved. Pieces need no redraw: from the water's side a block looks nearly the same.
- WEAK keeps the made-up skyline.

### Fallback
- Rule: *a picture is only ever a replacement for boxes that are there*. S2 of the whole map lies in memory (below), so a missing picture costs triangles, never a hole. All 348 blocks as S2: 30 to 50 thousand triangles. Even that is a tenth of today.
- So the start and a jump need no waiting. In the first two seconds pictures come at 4 a frame.
- If a driver cannot draw to a layer of such an array, the level WEAK simply lives on S2.

### Memory [E, computed from assumed triangles]
| What | MB |
|---|---|
| S1, 348 blocks x 450 triangles, 16 bytes a corner, 2 corners a triangle, 16 bit indices | 6 |
| S2, 348 x 120 | 1.6 |
| shores, park, ends, bridge, New Jersey in both forms (about 200 tiles) | 4 |
| `Outer` in S2, about 70 thousand triangles | 2.5 |
| water, massifs, ridges with packed corners | 5 to 8 |
| pictures | 28 (WEAK 7) |
| ring | 0.3 |
| together | about 47 to 50 (WEAK 27; without pictures 20) instead of 128.5 |

The corner shrinks from 32 to 16 bytes [E]: place as 3 x 16 bit in the block, direction as one of 6 to 16, colour from a table, texture place 2 x 16 bit.

## 4. Triangles before and after, main view (thousands)
**All numbers of the column "after" are estimated.** Parts beyond 150 and 500 m were measured in four places only; for the others the share is a guess, so there "before" is the count and "after" is weak.

| Place | before | of it 150-500 m | beyond 500 m | after, far part | after, all | how sure |
|---|---|---|---|---|---|---|
| street, day | 440 [M] | 78, city 45 [M] | 71 [M] | 8 + 3 | 335 [E] | fair |
| Times Square, night | 400 [M] | 31, city 15 [M] | 60 [M] | 3 + 3 | 330 [E] | fair |
| chase | 378 [M] | 24, city 12 [M] | 94 [M] | 2 + 4 | 280 [E] | fair |
| Mud Bowl | 1,075 [M] | 57, city 56 [M] | 796 [M] | 10 + 25 | 260 [E] | fair |
| title | 530 [M, C] | guess 80 | guess 330 | 15 + 20 | 155 [E] | weak |
| rain | 490 [lab] | guess 60 | guess 65 | 10 + 3 | 380 [E] | weak |
| driving fast | 326 [lab] | guess 50 | guess 100 | 9 + 5 | 190 [E] | weak |
| river front | 137 to 157 [lab] | guess 20 | guess 60 | 4 + 4 | 75 to 85 [E] | weak |

How they were got:
- Before: street, Times Square, chase, Mud Bowl from `phone/distance-flat-colours.txt` ("everything", "all150", "all500"). Title: 556 in the full picture (`phone/counters-1.txt`) less about 23 for the shadow maps. Rain, fast, river: main pass as the lab counted it in the short form of the speed test.
- Beyond 500 m: the S1, S2 and picture counts of section 3 for the blocks in view. Mud Bowl: 28 blocks as S2 x 120 = 3.4; 319 pictures x 6 = 1.9; `Outer` in 90 pictures 0.5; 40 landmarks x 250 = 10; shore, cliff and piers between 500 and 1,000 m 5 to 8; river 1; ring 0.03. Sum 22 to 25.
- 150 to 500 m: "city" is buildings, plants and streets, and falls to one sixth (300 to 600 instead of some 2,500 a block, trees as fewer cards). Cars and things there stay as they are and are counted in "after".
- **Without pictures**, boxes only: Mud Bowl 347 blocks x 120 = 42, `Outer` in S2 about 30, landmarks 10, the rest 8: about 90 instead of 25, so 325 in all. That is still 70 % less than today, without one extra pass.
- In work of the chip: at the measured 17 to 18 cycles for a triangle in flat colours the 853 thousand far triangles cost 15 Mcycles at 55 %; 39 thousand would cost 0.7, boxes only 1.8 [C]. Points covered by them still cost what the material costs.

## 5. What can go wrong, and how to test it without a phone
| Risk | Test without a phone |
|---|---|
| Boxes look poor between 150 and 400 m: no fire escapes, no cornices with depth | pictures `lab see` of ten streets with near tiles forced off beyond 150 m, before and after, day, dusk, night, rain; the owner judges in a parcel |
| Brightness jumps between forms | the lab draws the same block in two forms at the distance of the change and compares the means of 8 x 8 fields: limit 3 % by day, 6 % at night |
| Popping when a picture is renewed | a drive along the cliff and a flight at 60 m/s, frame by frame; largest change of a point between neighbours in time against the same drive with S2 only |
| Shimmer of windows | the flicker test the project already uses for facades (`turtle`, `parkave`, `skynight`), run on the skyline from the Mud Bowl at 1, 2 and 3 km |
| Wrong order of pieces at crossings, big blocks | a test that draws every block in one plain colour as box and as piece from 64 directions and three heights and counts points of the wrong colour: at most 0.5 % of the skyline |
| Debt never paid: too many pictures stale at once | a count without drawing: the flight over the river and a jump to every place; largest debt and longest wait as limits in the suite (direction at most 2 points, wait at most 2 s) |
| Passes cost more on the phone than thought | cannot be known here. Count passes and bytes in `LAB_ES=1`; put into parcel 2 a look of the speed test with 0, 2 and 8 refreshes a frame |
| Blending of large pieces: many layers | count the points covered per frame by the pieces (a look that adds 1 for each layer): at most 2.5 on the mean of the skyline |
| Colour of 8 bits in dark nights: steps in the sky glow on walls | night picture enlarged, count of grey steps; fallback RGB10_A2 with a mask by a second read, or a little fixed noise |
| Some drivers handle layers of arrays badly as targets | the list of extensions of a phone in the lab; fallback S2 only |
| Shadows: map of the skyline is drawn from the far tiles as well | compare pictures at low sun; draw S1 and S2 into it, which saves triangles there too |
| The PC picture changes | the PC keeps its far tiles; the same pictures before and after must be equal |
| More work for the processor | `lab cost`: choosing 348 blocks and 256 debts must stay below 0.15 ms; the far city becomes about 10 calls instead of 122 |
| Start gets longer | time of the builder of S1 and S2 against that of the far tiles, which are then not built on the phone at all |

## 6. Order of work
1. Two more levels of detail as a trial of one hour (1.5 m and 5 m in `LOD_SIZE`), only to see in the lab how many triangles the present meshes lose. Not for keeping.
2. S2 for blocks and `Outer`, instanced or in one buffer, fronts from the texture. Pictures of the Mud Bowl. This alone brings about nine tenths.
3. S1, change with the near tile, fade.
4. Look and count. Only then pictures: store, debt, blending, order.
5. Ring for hills and horizon. Mirror image. Levels.

## 7. Not known
- The view of the title, the rain, the fast drive and the river by distance: one run `far` with `only=title+rain+fast+river` on the phone would tell.
- How many triangles each kind of tile has: `lab sizes` prints it in a minute; it was not run for this study.
- The price of a small pass on the phone, and of the blended pieces.
- Whether part 2 delivers fronts whose smaller copies keep their mean brightness. The whole plan rests on that.
