# The phone's own renderer: the design

28 December 2026, for step 2 of `../PHONE.md`. It decides. Where a study in `phone_studies/` says something else, this file wins; the reasons are in section 13. Built are lines 1 and 2 of section 12; "The first picture" in section 13 says what that is, "The phone's side" below it how the app chooses this picture and measures it. Nobody has timed any of it on a phone.
**[M]** measured on the owner's phone. **[C]** counted: by the open compiler for Mali chips (`bash tools/shaders/mali.sh`, G610, next of kin to his G615), in the lab, or in the code. **[S]** seen in pictures of the lab. **[E]** estimated or computed from the others.
Mcycles are millions of cycles of his chip (Mali-G615 MC2, 1047 MHz [M]). A beat of 60 a second has 17.4. LOW may take 11, WEAK 4 to 4.5.

## 0. How the prices were found
Nineteen pictures with flat colours were measured with the counters of the chip. One sum fits them to .3 Mcycles on the mean, .7 at worst [E from M]:
`3.35 x corners put in their place + 12.5 x corners of triangles that show + 2.96 x groups of 16 points`, all three as the counters give them, for one of the two cores.
- **A triangle costs about 18 cycles** that way, in the street as in the Mud Bowl. That is today's corner program: 691 steps for the place, 478 to 830 for the rest, 64 registers [C]. The new ones have 42 and 70 to 150 with 32 registers and read 24 bytes, not 32. What such a triangle costs nobody has measured. **Assumed here: 10 cycles, somewhere between 6 and 18.** Of today's 691 steps a house walks only 53, so the gain is less than the ratio promises.
- **Points.** The one short shader that was measured (223 steps; 45.6, 54.3 and 30.8 pictures a second in the street, at speed, in the Mud Bowl) fits the same sum within 3 % if its points cost 8.7 to 9.5 Mcycles; Times Square within 10 %. Its sums are 1.86 in the table of `mali.sh`. So the points of a picture at 80 % of the lines cost about **4.9 Mcycles x A**, A being the mean of that column, with the overlap and the small triangles of today. Texture reads (T) and numbers handed over from the corners (V) are other units that work beside the sums. From the measured passes they cost at most 3 T and 1.6 V, which is less than 4.9 A in all 28 places that were counted. So the sums set the price, as far as one can know now.
- At 576 lines the same points cost .64 of that at 864, not .44: groups at the edges of triangles stay [E from M].
- The last pass into the window as a bare copy with text and radar: 1.3 Mcycles [M].

**What this foretells for parcel 1, so that it can be proved wrong:** the simple look 44 pictures a second in the street (41 to 48), the rich look 35 (32 to 38). `still` saves about 4 Mcycles there if a triangle falls to 10 cycles.

## 1. The picture in one page
Four steps, and nobody reads the picture before the last one: **1.** the near shadow map, by day. **2.** One small job, at most one a picture: the far shadow map, one side of the small picture of the town, a piece of the clouds, or two video boards. **3.** The main pass, everything in it. **4.** The window: stretch, colours, text.
Order in the main pass: people, cars and things, near ones first; walls, fronts, shops; ground and water; far city and hills; what is cut out; sky. Then what is blended: marks and beams of light on the ground, signs mirrored in the wet, panes, smoke, rims of light and halos, rain.

| Mcycles [E] | LOW: street, day | Times Square, rain at night | midtown, dusk | WEAK: street | Times Square, rain |
|---|---|---|---|---|---|
| near shadow map | .45 | 0 | 0 | .2 | 0 |
| small job, mean | .3 | .3 | .3 | .15 | .15 |
| corners: thousands of triangles x 10 cycles | 130: 1.3 | 110: 1.1 | 120: 1.2 | 80: .8 | 70: .7 |
| points of what is solid, or cut out | 2.9 | 4.3 | 4.6 | 1.7 | 2.4 |
| what is blended over it | .2 | .6 | .3 | .1 | .3 |
| window with all text | 1.4 | 1.4 | 1.4 | .6 (720 lines) | .6 |
| **sum** | **6.6** | **7.7** | **7.8** | **3.6** | **4.2** |
| the same if a triangle still costs 18, in the shadow map too, and points a tenth more | 8.2 | 9.0 | 9.2 | 4.5 | 4.9 |
| **may cost** | 11 | 11 | 11 | 4 to 4.5 | 4 to 4.5 |

**Part by part, LOW** [E]: Mcycles of corners and points; thousands of triangles; calls; MB read and written. The shares of the picture that the points come from were counted in 28 places (street: ground 44 %, walls and things 27, cut out 13, fronts and towers 8, sky 4, people 3, cars 1) [C].
| Part | Street: Mcycles | triangles | calls | MB in / out | Times Square: Mcycles | triangles | calls | MB in / out |
|---|---|---|---|---|---|---|---|---|
| ground, dry or wet | 1.4 | 4 | 10 | 4.0 / .3 | 2.3 | 5 | 10 | 5.0 / .3 |
| houses, shops, boards, towers | 1.05 | 45 | 50 | 5.9 / 3.1 | 1.1 | 20 | 40 | 3.8 / 1.4 |
| far city, hills | .3 | 12 | 10 | 1.4 / .8 | .15 | 6 | 10 | .7 / .4 |
| things on the pavement | .5 | 18 | 35 | 2.6 / 1.2 | .3 | 6 | 20 | 1.2 / .4 |
| cars | .25 | 18 | 30 | 1.8 / 1.2 | .85 | 50 | 45 | 5.3 / 3.5 |
| people, himself | .25 | 16 | 4 | 1.9 / 1.1 | .25 | 15 | 4 | 1.8 / 1.0 |
| leaves, signs, fences | .5 | 15 | 25 | 2.6 / 1.0 | .45 | 5 | 15 | 1.3 / .3 |
| sky, sun, moon, stars | .05 | 1 | 3 | .3 / 0 | .05 | 1 | 3 | .1 / 0 |
| signs and lamps in the wet | - | - | - | - | .3 | 4 | 6 | .6 / .2 |
| panes, marks, beams, smoke, halos, rain | .2 | 2 | 12 | .5 / .2 | .3 | 9 | 14 | 1.0 / .5 |
| near shadow map | .45 | 35 | 40 | 4.8 / 3.0 | - | - | - | - |
| small job | .3 | 5 | 10 | .5 / .6 | .3 | 1 | 10 | .3 / .5 |
| the picture itself, window, text | 1.4 | 2 | 12 | 7.1 / 17 | 1.4 | 2 | 12 | 7.1 / 17 |
| **together** | **6.6** | **173** | **241** | **33 / 30** | **7.7** | **124** | **189** | **28 / 26** |

Today the street takes 90 to 98 Mcycles, 890 calls, 743 thousand triangles with the shadow maps, and reads 440 and writes 340 MB [M].
LOW has room even in the worst case, so it may give the owner's phone 90 to 100 % of the lines; that is decided by the numbers of parcel 2, not here. **WEAK stands or falls with the price of a corner.** For the drawing thread it means a third of the calls and no lists of lamps; the lamp map is put together on other cores (.2 to .3 ms [E]). Its other savings belong to step 3.

## 2. Passes and targets
| Pass | Target | At its start | At its end | MB in / out [E] |
|---|---|---|---|---|
| near shadow map | 1024 x 1024, depth 16 | cleared | kept | corners 1.8 / corners 1, map 2 |
| far shadow map, when the sun has moved half a degree or he 25 m, or a tile has come | the same, a second texture layer | cleared | kept | 2 / 2.0, about once a second while driving |
| one side of the town | cube, 128 x 128, RGBA8; depth 16 | both cleared | colour kept, depth thrown away | .1 / .1 |
| a piece of the clouds | 256 x 256 beside, then `glCopyTexSubImage2D` into the sheet | thrown away | kept | .3 / .5 |
| two video boards | 256 x 128 each | thrown away | kept | .1 / .3 |
| **main** | SRGB8_ALPHA8 texture, four samples by `glFramebufferTexture2DMultisampleEXT`; depth 24 as renderbuffer by `glRenderbufferStorageMultisampleEXT` | colour, depth **and stencil** cleared (a forgotten stencil makes Adreno load the old picture) | depth thrown away, colour kept as one sample | corners 12, textures 8, shadow maps 3 / corners 9, colour 6.6 |
| window | what the system gives: 8 bits, no samples, no depth | thrown away | shown | 6.6 / 10.4 |

- One target for the main pass, as large as the highest rung this phone uses. Lower rungs draw into a part of it (smaller viewport and scissor) and the last step reads that part. So a change of resolution makes nothing anew, and six targets of 39 MB are not needed.
- In the tile stay four samples of 32 bits of colour and of 32 bits of depth and stencil, 32 bytes a point. Nothing of that is ever written out but one colour a point.
- The alpha of the picture is a message, not cover: how much the ground mirrors here. Everything else writes 0. Nothing is read back; the blending unit of the chip uses it (section 5).
- No depth pass of walls, exposure, glow, occlusion, reflections on the screen, half-size pictures.
- The small pictures are used one picture after they were made, for PowerVR may read too early; only the near shadow map is read in the picture that made it.

## 3. Programs
The sketches lie in `phone_studies/sketches/phone/` (written by `make.py` beside it) and are counted in `phone/sketch-costs.txt` for G610, G57 and G52 [C]. All need 32 registers or fewer, none spills.
**Seen once** (`phone/picture-sketches.jpg`): 40 of the 43 have drawn a street, a quay and a meadow that were made up for it, through OpenGL ES on Mesa's software driver, with invented patterns and the colours of `colour_water.md`. That is neither the city nor its look; it only says that the formulas do what they are meant to do. Windows had no lines round them, rooms varied, two bays did not look repeated, signs stood in the wet, water went from turquoise to blue. By day the far program and the near one differed by 1 of 255 in the mean; at dusk and at night they do not match yet, 5 to 40 % apart by place: lit rooms and the glow at the foot of far houses have still to be set against each other (limit in commit 11). It also found what no compiler sees, all repaired: fronts got no light from the lamps, hills glowed, halos vanished, puddles had torn edges like specks, windows turned black when seen from above. Not drawn: `wet_sun`, `plain`, `shade_cut`.
Whatever is lit comes in up to three kinds: **sun** (two shadow maps), **dusk** (the far shadow map and the lamps), **lamp** (the lamp map alone). Bodies need two, for the processor hands them their lamp light.

| Program | Draws | Texture reads for a point | Steps: sun / dusk / lamp (limit) | Corner: place + rest |
|---|---|---|---|---|
| **solid** | walls without windows, things in tiles | tile, shadow or lamps | 73 / 93 / 81 (110) | 42 + 95 to 129 |
| ground | streets, pavements | tile, soft picture, light | 86 / 105 / 91 (110) | the same |
| wet | the same in rain, and until they dry | tile, soft, light, town | 148 / - / 161 (170) | the same |
| land | hills, lawns, earth | two tiles, light | 95 / - / 101 (110) | 42 + 112 |
| **front** | houses near by, with rooms behind the glass | tile, room, light | 138 / 160 / 148 (170) | 42 + 108 to 140 |
| tower | glass towers | tile, town, light | 161 / - / 167 (170) | 42 + 147 |
| shop | shop windows | back wall, goods | 65 | 42 + 102 |
| **cut** | signs, fences, leaves farther off | picture, light | 85 / 105 / 93 (110) | 42 + 95 to 129 |
| sway | leaves to 25 m | the same | 85 / - / 93 (110) | 98 + 163 |
| tree | trees from afar, cards | portrait twice | 89 (110) | 72 + 110 |
| far, plain | houses beyond 90 m; far ground and roofs | tile; none | 126; 45 (170) | 42 + 108 |
| piece, loose, crowd | things in many copies; people near; people far and in the stands | tile, shadow | 73 by day, 54 at night (120) | 49 + 153; 34 + 109; 74 + 211 |
| paint, bent | lacquer, chrome, dark glass; dented cars | dirt, town, shadow | 124 by day, 102 at night (130) | 49 + 164; 70 + 197 |
| pane | glass one sees through | town | 95 (130) | 42 + 57 |
| water | rivers, lakes, pools | two waves, town, shadow | 151 (170) | 91 + 202 |
| sky | dome of 250 triangles | colours, clouds | 19 (40) | 35 + 22 |
| puff | smoke, dust, fire, marks, beams on the road | sheet | 27 (45) | 34 + 58 |
| mirrored | signs and lamps upside down in the wet | page, ripples | 42 (45) | 42 + 52 |
| halo; rain | lamps, sun, moon, stars, rims of signs; drops | disc; none | 17 (15); 6 (15) | 53 + 35; 207 + 150 |
| **last** | the window | picture, colour table | 39 (45) | 13 + 13 |
| shadow maps | everything; what is cut out | none; its picture | 0; 8 | the first number of each row |

- 42 programs and about 7 for the shadow maps. Today's materials have 2,600 to 32,000 steps for a point [C].
- **Over a limit:** the corners of front at dusk (140) and tower (147) against 130, crowd (211) against 200, halo by 2 steps. Few corners, few points. No program for points that carries the picture is over.
- Besides these: tape look, sharp focus and fade of the replay are a second form of `last`; the video boards, the clouds and the colours of the sky keep today's long shaders, cut out of `FS_SCENE` and `FS_SKY`, because they draw small pictures only.
- One array of textures for each size, so that everything that shares a program is drawn without a change of texture: 1024 (ground), 512 (things, walls, fronts), 256 (clothes, hair, dirt), rooms, shops, signs, leaves, portraits. At most five textures in one program.
- Numbers for a whole picture lie in one block, and no program uses more than 32 vectors of it, so that the chip has them at hand. For a draw only its origin and its lamp level change.
- **Handed over from corner to point: 14 to 33 numbers of 16 bits.** That unit is the narrowest on a G57 (V is 1.25 to 2.1 against .5 to 1.3 for the sums). Whoever adds one adds it there.

## 4. The corner
Built and connected (`shared/phone_mesh.inc`); its numbers and what came out differently stand at the end of section 13.
| Stream | Bytes | What |
|---|---|---|
| 1, place | 3 x 16 bit | place in its range, steps of 1/256 m, origin on the same grid, so that neighbouring tiles leave no crack. What is larger than 255 m or has more than 65,536 corners falls into several ranges. From afar 1/64 m along the ground (ridges 1/8, water 1/4) and in height as near by, so that nearly every tile is one range. A thing that repeats takes 1/65,534 of its length along each axis, counted from its middle |
| | 16 bit | how far paint is pulled forward, or how much a leaf stirs |
| 2, all else | 4 | way it faces, 10 bits each; 2 bits: its uv lies within one page, or repeats up to 32, or up to 256 times either way |
| | 2 x 16 bit | uv, in repeats of its tile |
| | 4 | colour as its root, already made linear and darkened as `VS_SCENE` does it now; own light |
| | 4 | layer of its array; seed of the house, second ground or how much it mirrors; share of lamp light, home or office, or "takes the colour of the piece"; shade |
| **together** | **24** (today 32) | indices 16 bit (today 32) |
- Shadow maps read stream 1 alone, and so does the chip when it sorts triangles into its tiles.
- **One function makes it:** `slim(const Cooked &)`, called on the worker after `cook`, and by `GpuMesh::commit`, `feed` and `share`. What builds the city does not change. `slim` also: picks layer and repeat by material, parameter and house; divides uv by the size of the tile; cuts a front into foot, middle and crown at whole floors; cuts a strip of 1.3 m of pavement along houses and of road along kerbs for the dirt; works out the shade.
- **Shade** is what today's occlusion pass and the factor for streets in `ambient()` give: 1 under the open sky, .55 to .8 in a street by its width and the height above it, darker along the foot of a wall, in courts, under roofs. It also stands in for the shadow where no map reaches.
- 16 bit indices hold for 65,536 corners; larger meshes are drawn in ranges with a base (`glDrawElementsBaseVertex`, else `glBindVertexBuffer` with an offset, both without a new vertex array).
- What moves: things in copies keep a matrix of three rows, a tint, and get the light of the lamps on them (colour, direction): 72 bytes, with a divisor, not by `gl_InstanceID` (faulty on GE8320). People near by come from the processor: place from the eye in 32 bits, stream 2, light of the lamps: 32 bytes. Crowd: today's `folkTex`. Dents: seven by three by four knots in a texture that the chip blends itself, one read where it is nine now; how far the skin turns there is worked out once at the blow. Today's fine creases in the outline are lost beyond that; a crumpled tile takes their place.
- What stands still and moves in no wind has the first program; leaves use `sway` only to 25 m.

## 5. Light, and everything it falls on
**Which light when.** Programs change only at moments when what changes is nought.
| Kind | When | Sun or moon | Lamps |
|---|---|---|---|
| sun | sun higher than 9 degrees (until about 19:00); after dark where no lamp stands: hills, river, open country, by the moon | near map where it reaches, else the far one | none |
| dusk | from 9 degrees to 1.5 below the horizon, about 55 minutes of the clock | far map alone: shadows are long and soft then | yes |
| lamp | after that, and in rain at any hour | none; the moon only through the light from the sky | yes; by day the map is black |

Between 12 and 9 degrees the near map shrinks to nothing, dark patches under feet and cars stay. The light of the lamps on the ground begins at 9 degrees with nought and has caught up with today's curve at 5; lamp glass and halos come as today. Rain takes the sun away first, over ten seconds, then the program changes.

**Shadow.** Near map: 48 m wide, its middle 14 m before the eye, 4.7 cm a point, with everything that moves. Far map: 350 m wide, 34 cm a point, still things only; above 20 m over the ground it grows with the height up to 1,500 m, for then nothing is near. Which of them, the point decides (5 steps [C]): decided in the corner, a triangle across the border would read nonsense. One read with comparison, smoothed by the chip. The corner moves the place 5 cm along its normal against freckles. Beyond the far map the sun counts times the square of the shade; cars and people outside the near map have a dark patch.

**Lamps.** One map seen from above, 256 x 256 points of 1 m round the eye, fixed to the world: colour as root, up to 4; alpha: up to which height it lights, 64 m at most. The processor puts it together (`night.md`, 2) and sends 256 KB a picture, three textures in turn. Boards, screens and shop windows light the street in it, which they do nowhere today.
- The light is carried 2 m into the houses, so that a wall reads what falls on the pavement before it; no shift in the shader.
- On smooth walls the points of 1 m show as faint upright bands [S]; a pattern hides them, plain walls need two points more of softening when the map is put together.
- Street, bridge deck and underground are three layers. The layer belongs to the draw: `cook` sorts by it beside the family. Rooms have a lamp share of 0 and their own light in the corners.
- **No real lamp in any shader**, against the lead's decision g: a single headlight is 32 to 42 steps, A +.38 to .53, about 2 to 2.6 Mcycles at night, and front, cut and wet pass their limits; even a ball of light without a direction is 16 steps and 1 Mcycle [C, E]. Instead: headlights of his car, his torch and the six nearest cars are a fan of mesh on the road that brightens what lies there (blend: colour of the target, one), with the sharp edge they have today, one read and only where they lie. Blasts, sirens and shots are stamped into the map, up to 32 m high. Bodies get all of that from the processor with its direction.

**Haze, exposure, tone.** How much haze: at every point, from its depth. Its colour towards the sun: from the corner. Exposure: one number a picture from hour, weather and a ray upwards, eased over a second. Tone: all three channels are divided by one plus the brightest, so a hue stays what it is. The table of the last step (32 x 32 x 32) undoes that and applies what `FS_POST` does today, so phone and PC look alike until step 5 changes both; the processor fills it from some twenty numbers when they move. It gets 8 bits in sRGB, not the 10 of `colour_water.md`: the alpha is needed for the wet, and this format carries four samples everywhere. Against bands half a step of noise lies in sky, clouds and far haze.

**Ground.** The tile, and one soft picture (brightness, puddles) against repetition. Covers, trenches, patches and cracks return as marks. In rain: darker, puddles where the soft picture is low, the town and the sky in them, stronger at a slant.
**Signs in the wet.** After all solid things the boards that face the eye within 120 m are drawn again upside down at the road, 1.3 times as tall, from a page three sizes smaller, shaken by ripples; lamps, signals, head and tail lights as tall soft sprites. Blend: alpha of the target, one; no test of the depth. Cars and people have alpha 0 and so hide them. Rivers write their alpha too: bridge lamps make long columns.

**Fronts.** One tile is two bays by two floors in true colours, eight styles in three or four kinds of wall, with feet and crowns of their own. Its alpha means glass and nothing else, and the colour of the frame goes on beneath the glass: there are never two masks that could disagree and draw a line round a window. The corner holds only how the colour of the house differs from the tile's. Behind the glass the number of the window chooses one of twelve rooms, lit or not against `uHomes` and `uOffice`, how strong and how warm. The higher one looks up, the more sky is mirrored, the lower, the more street. Narrow windows come in every second bay, not every third, so that two bays are enough. Far off windows go together in groups of 2, 4, 8, as today, and their light is multiplied with the mean of the room pictures; without that the far houses were a fifth brighter at night [S].
**Shops.** Back wall and goods as two pictures that shift with the way one looks. **Glass towers** and **lacquer** mirror the town: a cube drawn from the bare boxes of the far city, big signs and sky at the eye's place, one side a picture and only when he has moved 2 m or the light has changed. So paint shows the real street, which it does not today. The houses in it carry the mean of their lit windows: single ones made a car door sparkle [S].

**Sky.** Clouds lie in a sheet that drifts by shifting where it is read, so nothing ticks when it is drawn anew. It is made in pieces by the long shader, which may cost ten times what it does today. Sun, moon and stars are sprites; one ray of the processor hides the glare of the sun.
**Water.** Four waves lift the mesh, the same table for eye and boat (`colour_water.md`, 4); two layers of short waves; colour by depth in the corner, from the map of depths made at the start; the town mirrored; the path of the sun; foam within 8 m of anything solid. Bed, rings of rain and the look under water come with step 6.
**Smoke, marks, halos, rain.** As `actors.md` 3 and `night.md` 4 say: one read each, light from the processor, smoke thin at the ground and near the eye because there is no depth to ask, halos added after the tone.

**Where a face is too large for its corners.** Light on a flat face is the same all over it, so corners give it exactly. Both ways were compared in the lab with the looks of the speed test: in the street by day 3.4 of 100 points differ by more than 8 of 255, nearly all of them leaves [S]. What is not even across a face, and what is done:
| What | Where it would show | Done |
|---|---|---|
| lamps | every street: with lamp light from the corners the road of Times Square goes dark [S] | read at every point |
| amount of haze | long roads, river, hills | at every point |
| colour of haze towards the sun | roads and water at a low sun; the error is largest near by, where haze is under 5 % | left |
| mirrored ray, ray into a shop, place in a map | fronts of 60 m, water | handed over with its length, which changes evenly on a plane and so is exact; made a direction at the point |
| how steeply one looks at a window | tall fronts near by: the border between street and sky in the panes lies wrong | left, it is a soft change |
| dirt at walls and kerbs | pavements 60 m long | `slim` cuts a strip |

**What is lost, what shall be better, and which picture decides** (always beside today's LOW, at 14:00, 19:20, 22:00 and in rain; the third column is an aim, nobody has seen it yet)
| Part | Lost against today's LOW | Shall be better | Picture |
|---|---|---|---|
| ground | trenches and covers at their exact place, traffic painted on roads seen from the air (both return as marks) | signs mirrored at their place; no crawling grain | street, `wall`, `raintimes` |
| fronts, shops | reveals that follow the sun, single sashes, side walls of shops | steady far off; rooms lit one by one stay | `lofts`, `parkave`, `sidenight` |
| leaves | single leaves beyond 12 m | crowns that hold still, light through them as now | `skate`, `cpark` |
| cars | flakes, waves of the lacquer, creases sharp to the point | the real street in the paint | `midtown`, chase |
| people | folds and weave beyond 6 m | lit from the right side after dark | `times`, `portraits` |
| night | highlights of single lamps | boards and shops colour the street; three hues and more on the ground of Times Square | `times`, `sidenight` |
| sky | grain in the clouds | clouds with bodies | `noon`, `quayeve` |
| far city | fire escapes and cornices beyond 90 m | calm, no shimmer | `fromtop`, `airsouth`, Mud Bowl |
| water | two of the small waves | clear colour by depth; the true skyline | `beach`, `quayeve`, `bridge` |
| whole picture | glow round bright things (rims and halos stand in), darkening in corners by the screen, grain | 80 to 100 % of the lines with four samples, text always sharp | all |

## 6. The far city
| Form | From, to | Made of | Triangles a block [E] |
|---|---|---|---|
| near tile | 0 to 90 m | today's mesh in pieces of 8 m, not 16; bars, ladders, gratings and rails as cut-out pictures from 12 m on | see 7 |
| full boxes | 90 to 500 m | each house a box with its front, colour, height; cornice as a strip; tanks, stair heads, set-backs; trees as cards | 300 to 600 |
| bare boxes | beyond | neighbours of like height joined; nothing under 3 m; trees as one low body | 80 to 150 |
| towers over 150 m, bridges, gas works | everywhere | boxes at every distance, some 40 of them | 100 to 400 |
- Today a far block has 1,437 triangles at its finest and all of it 1.7 million [C]; it is drawn 8 to 25 times finer than the rule for LOW asks.
- Both box forms are built at the start for all 348 blocks, the shores and the city beyond, by a small builder of their own from the same plan (`plan`, `raise`), in one pair of buffers and some ten calls. Same tile, same colour, same shade as the near tile, so the brightness does not jump. Changes fade over .7 s by samples, as today (`SWAP`).
- The world keeps building tiles within 150 m, for walls one can touch must be there; their mesh is made and sent only within 110 m and thrown away beyond 150.
- **No pictures of blocks now.** They would take the Mud Bowl from about 135 to 70 thousand triangles, .65 Mcycles at 10 cycles, for two passes a picture, a store of 28 MB and three changes to hide. Asked again if parcel 2 says that triangles there are the limit.
- Haze hides nothing by itself any more once step 5 clears the air; so the boxes must stand up to a clear noon.

## 7. Triangles: people, cars, trees, houses
Before: counted at the size of the phone's picture, main pass, thousands (street, Times Square, chase, Mud Bowl on the phone [M], the others in the lab [C]). After: [E], shapes and distances of `actors.md` 3.
| Place | before | of it houses to 40 / 150 / 500 m / beyond | cars | plants | things | people | **after** |
|---|---|---|---|---|---|---|---|
| street, day | 440 | 95 / 52 / 41 / 60 | 47 | 32 | 58 | 18 | **130** |
| Times Square | 400 | 57 / 20 / 13 / 52 | 188 | 8 | 13 | 17 | **110** |
| chase | 378 | 37 / 25 / 10 / 81 | 105 | 14 | 53 | 9 | **105** |
| Mud Bowl | 1,075 | 27 / 25 / 38 / 658 | 23 | 120 | 0 | 4, crowd 85 | **135** |
| title | 608 | 3 / 1 / 23 / 469 | 6 | 76 | 0 | 1 | **65** |
| rain | 359 | 31 / 20 / 13 / 128 | 94 | 27 | 25 | 9 | **90** |
| driving fast | 280 | 35 / 14 / 9 / 72 | 85 | 29 | 16 | 10 | **80** |
| river | 355 | 21 / 8 / 3 / 199 | 0 | 112 | 1 | 0 | **45** |

The first number of the houses also holds whatever moves and is built anew for each picture.
- **Houses near by**, which no study looks at (`lab sizes skate` [C]): in the street the near tiles send 177 thousand triangles within 150 m, trees with them. 56 of them stand beyond 90 m and become boxes. Within 40 m 77 are sent, but only 24 lie in his view in the form that their distance asks for: a piece of 16 m next to him goes out whole and in its finest form. So pieces of 8 m. A quarter of all is metal, stairs, rails and ladders; they become cut-out pictures. Together 60 instead of 177. Times Square and midtown send 44 and 35 today.
- **Cars:** 7,000 triangles to 8 m, 2,000 to 20, 600 to 45, 150 to 120, 60 beyond. In Times Square that is the largest saving, 188 to 50.
- People: 1,800 triangles to 5 m, 700 to 15, 300 to 30, 120 to 60; beyond, and in the stands from 25 m, flat pictures. By the processor to 21 m, farther off by `folkTex`. One short program for all; faces are a page of 64 heads, so that no second program is needed.
- Street trees: 120 cards to 12 m, 45 to 30, then portraits. Rain keeps its 5,000 drops, now of one triangle each: 1,400, as `actors.md` has it, looked like a drizzle [S]. Closed bodies leave out their backs (all backs together are worth 11 ms today [M]).
- The radar's 26 to 34 thousand triangles become a small picture that is drawn again when he has moved 1 m or turned 2 degrees.

## 8. Levels
`R.tier` stays 0 for all three, so the game code sees LOW and nothing in it changes; the level is a number of the phone's renderer alone.
| | WEAK | LOW | STRONG |
|---|---|---|---|
| meant for | Helio G99, Dimensity 6300 at 60; Helio G85, Snapdragon 680 at 30 | the owner's phone | chips twice as quick as his |
| may cost, Mcycles of his chip | 4 to 4.5 | 11 | 22 |
| lines: aim, never below (rungs of 100, 90, 80, 72, 65, 58 % of the window) | 576, 470 (window of 720) | 864, 630 (of 1080) | all, 780 |
| samples | 4 in the tile | 4 | 4 |
| near tile, full boxes to | 60, 300 m | 90, 500 | 130, 900 |
| parts smaller than so many points go | 5 | 4 | 2 |
| near shadow map | 512 over 40 m, every second picture | 1024 over 48 m | 2048 over 64 m |
| far shadow map | none, the shade of the corner | 1024 | 2048 |
| ground | tile | and the soft picture | and relief, slant 4 |
| wet ground | puddles, one colour of the sky | the town in it | the same, sharper |
| rooms behind windows | 24 of 64 points | 24 of 128 | and the town in the glass |
| lamp map | 128 points of 2 m, every second picture | 256 of 1 m | with four heights |
| in the wet | signs as plain cards, 24 streaks | signs with their picture, all streaks | the same |
| halos; glow | 60; none | 250; none | 250; from one small picture |
| the town, each side | 64, every fourth picture | 128 | 256 |
| sheet of clouds | 512 | 1024 | 2048 |
| cars change shape at | -, 8, 25, 80 m | 8, 20, 45, 120 | 15, 35, 80, 200 |
| people: best form to, flat from | 3 (one), 35 m | 5 (three), 60 | 8, 100 |
| street trees: many cards, fewer, then portraits | -, 15 m | 12, 30 | 25, 60 |
| rain, smoke | 2,500 drops, 150 puffs | 5,000, 300 | 14,000, 800 |
| water | 2 waves, 1 layer | 4, 2 | 6, 3 and the bed |
| tiles; signs | 6 MB; half size, 6x6 | 24 MB; 6x6 and 5x5 | 27 MB; 5x5 |
| memory (PSS) | under 500 MB | under 700 | under 900 |

People, cars, missions, places are the same in number at every level; only shapes and distances of shapes differ.
First start: the street of the title page at 80 and 58 % of the lines, ten pictures each, by fences: level and rung are known from that (`pacing.md`, 5). In play the rung changes, never the level.

## 9. Other chips
Needed: OpenGL ES 3.1. Everything else has a stand-in; the game asks at the start (`android/es.cpp`, `look`).
| May be missing or faulty | Stands in |
|---|---|
| `EXT_multisampled_render_to_texture` | one sample; what is cut out by `discard`; one rung more if the time is there |
| ASTC | ETC2, made from the same blocks at the first start and kept |
| `glDrawElementsBaseVertex` (ES 3.2) | an offset with `glBindVertexBuffer` |
| `EXT_texture_sRGB_decode` | a root in the last step, as sketched |
| stored programs (crash on Adreno 4xx, 5xx) | compiled at each start |
| `gl_InstanceID` (GE8320), reading the tile (Adreno), shading rate, timers, clip distances | never used |
| a target read too early (PowerVR) | small pictures are used one picture later |
| more than 13 textures at once (PowerVR) | at most five |
| invalidating (Adreno 4xx loses draws) | off there |

## 10. Where it is connected
- **`R.phone`, fixed for the whole run:** true on Android; on the PC and in the lab only with `GRIDLOCK_PHONE=1`. Until the gate OPTIONS has an entry on the phone, NEW PICTURE or OLD PICTURE, that holds from the next start, and the speed test says on its page and in its lines which of them it has measured. Fixed, so that corners, programs and textures never exist twice.
- **First cut, before anything new:** `Renderer::render` becomes `prepare` (environment, lamps, lists, choice of what is seen, sending), `shadows`, `drawPc`, `finish` (empties `halos`, `lights`, `bulbs`, `defN`). Then `phone ? drawPhone : drawPc`, and `shadows` in two forms.
- **Common to both:** all game code, `front.paint`, `see`, `play`, `pick`, `cast`, `hang`, `Veil`, `Cull`, `cook`, `brew`, `inst`, `light`, `halo`, `defRow`, `FrameU`. **Asked for the path:** `GpuMesh::commit`, `feed`, `share`, `layout` (which corner is sent), `init`, `resize`, `choose`, `warm`, the governor (a rung is a viewport), the speed test.
- `Chunk::fam` holds the program and the array: `famOf` gets a sister for the phone with 16 kinds. `see` and `play` work on them as they do on six.
- Three files beside `bench_looks.inc`, included after `struct Renderer`: `shared/phone_mesh.inc` (`slim`, the table material to tile), `phone_glsl.inc` (the texts, put together from pieces as `make.py` does), `phone.inc` (targets, maps, small jobs, `drawPhone`).
- Of the 22 traps in `seam.md` 6 these bite here: lists emptied inside `render` (1), `see` wipes `runs` (3), depth texts that `es.cpp` looks for (5), units of textures by name (6), soft edges only for the array `scene` (7), shared units and leaking blend (10, 12), tables of three by `tier` (15), programs finished in play if `warm` does not touch them (20).

## 11. Memory, MB
| | today | LOW [E] | WEAK [E] |
|---|---|---|---|
| targets of the picture | 112 [C] | 21 (100 % of the lines; 52 if the driver keeps four samples of depth) | 9 |
| shadow maps, roof | 14 [C] | 5 | 2 |
| town, clouds, boards, lamp maps, table | - | 10 | 3 |
| signs | 291 [M] | 38 | 10 |
| tiles, fronts, rooms, shops, faces (today: noise, wear, cloth) | 32 [C] | 24 | 6 |
| leaves, portraits | 29 [C] | 11 | 5 |
| letters | 14 [C] | 14 | 14 |
| near city | 33 to 120 [M] | 30 to 60 | 15 to 25 |
| far city | 128 [M] | 20 | 12 |
| cars, people, animals, things | 30 to 50 [E] | 20 to 35 | 15 to 25 |
| sent in every picture, three in turn | - | 5 | 4 |
| pictures of the window | 31 [C] | 31 | 14 |
| programs, lists of tiles, the driver itself | 60 to 75 [E] | 40 to 60 | 35 to 50 |
| own heap | 341 to 375 [M] | 220 to 260 | 200 to 240 |
| program, packs, system | 50 to 80 [M] | 50 to 80 | 50 to 80 |
| **sum** | **1,241 to 1,332** [M] | **540 to 675** | **395 to 500** |

The heap needs three small savings from `loading_memory.md` for that: voices read from their pack while they play (34), sounds as 16 bit numbers (20 to 35), the allocator asked to give back after loading (30 to 100). Without them LOW ends at 660 to 790.

## 12. The order of building
Each line is one commit or a few, builds, and leaves its test behind. Lines 1 and 2 are part 1 of step 2 in `../PHONE.md`, 3 to 6 part 2, 7 and 8 part 3, 9 and 10 part 4, 11 part 5, 12 and 13 part 6, 14 part 7, 15 part 8. After every one: `same.py` says that the PC picture is the same point for point at HIGH, MEDIUM and LOW, `mali.sh -m` that no program is over its limit, and the ten places (street, Times Square, midtown, `lofts`, `parkave`, `sidenight`, `cpark`, `quayeve`, `beach`, Mud Bowl) are looked at by day, dusk, night and in rain beside today's LOW.
| # | What | Test that stays | Pictures that decide |
|---|---|---|---|
| 1, built | `render` cut into four functions, nothing else | point for point, PC and OpenGL ES, all tours | - |
| 2, built | the bare path: switch, `slim`, everything with the program `plain`, main pass in the tile, last step, text | order and number of passes; every target cleared at its start and thrown away or kept as in section 2; corners within 1/256 m of the old ones; no GL error; memory | street, Mud Bowl |
| 3 | baking: `BAKE` in `FS_SCENE`, `lab bake`, the packer and its unpacker | mean of a tile is a half to 1 %; left edge meets right, top meets bottom; error of packing | sheet of tiles beside today's surfaces from 2, 10 and 40 m |
| 4 | solid, ground, land; both shadow maps; haze, exposure, tone | shadow of a post in the same place in both maps; brightness of a wall in sun and shade against today's | street, `parkave`, `cpark` |
| 5 | front, tower, shop | in 50 houses as many bays and floors as today; share of lit windows is `uHomes` to 3 %; no point beside a window darker or lighter than frame and wall | `lofts`, `parkave`, `sidenight` |
| 6 | cut, sway, tree | cover of a crown at 5, 20 and 60 m to 5 %; no flicker above today's | `skate`, `cpark` |
| 7 | lamp map, dusk and lamp, bodies lit by the processor, beams, halos, rims | light at 100 places against `lampsOn` to a quarter; no light in a court behind a house; time of the processor | `times`, `sidenight`, 19:00 to 20:30 in ten steps |
| 8 | wet, signs in the wet, rain | the mirror image of a sign stands under it to two points; none through a house | `raintimes`, `rainday` |
| 9 | the town, paint, panes, sky | north of the cube is north; never read in the picture that draws it; clouds do not jump when a piece is new | midtown, `noon`, `quayeve` |
| 10 | water | height drawn is height felt, to 1 cm | `beach`, `river`, `bridge` |
| 11 | both forms of far houses, near tile to 90 m | mean brightness of a block in two forms to 3 % by day, 6 % at night; triangles as in section 7 | `fromtop`, `airsouth`, Mud Bowl |
| 12 | cars, people, crowd, dents, trees, bars and rails in new shapes | outline before and after a change of shape: at most 3 % of its points; triangles | `portraits`, chase, street |
| 13 | smoke, marks, holes, tape look | as many as today, none through a wall by more than half a metre | Mud Bowl, a fire, a replay |
| 14 | levels, measurement at the first start, rungs | half an hour on made-up phones in a second (`pacing.md`, 6) | the street on every rung |
| 15 | memory: signs, leaves, portraits packed; what the phone no longer uses is not made; the three savings of the heap | limits by item | every page of signs at 100 and 200 % |
| | **Gate: parcel 2** | | |

If parcel 1 says that corners are the dearest part, 11 and 12 come before 5. Until GitHub's machines run again, tiles are baked by the lab into `work/` and never committed; afterwards the Android run bakes them before it packs the app and keeps them under a checksum of shader text, noise and list.

## 13. What is not known, and what was decided differently
**Asked of parcel 1** (`phone_parcel_1.md`; the words are those of the test "what each piece costs")
| Question | Told by | If the answer is bad |
|---|---|---|
| What does a corner cost? | `still`, `plain_still`, `rich_still`, `x2`, `x4`, `to150` | saves `still` under 1 ms in the street, corners hang on memory: 11 and 12 come first, WEAK gets 480 lines |
| Sums, texture reads or handed-over numbers: which is the limit? | `tex`, `tex2`, `above`, `haze`, `corner` against the simple look | if reads: no soft picture on the ground, rooms only within 40 m |
| 16 against 32 bits | `full`, `rich_full` | then nothing is gained by care with them |
| One sample against four | `one` | one sample and all lines on his phone |
| Lamps one by one, 2, 4, 8, against the map | `lamps2`, `lamps4`, `lamps8`, `above` | confirms or refutes "no real lamp" |
| Mirror and highlight | `gloss` | the town only in cars and towers |
| A last pass of its own, 32 or 64 bits | `post`, `wide` | decides whether STRONG may have a glow |
| Packed or not, ASTC or ETC2 | `rgba`, `etc`, `rich_rgba` | - |
| One colour for two or four points | `pairs`, `fours` | a rung for warm phones, if it is much |
| Memory; warmth | textures and buffers in the line `memory`, the whole only with a cable; his hand | - |

**Only parcel 2 or a second phone can tell:** what a small pass costs by itself; whether sending 256 KB of lamp light a picture makes the driver wait; whether the driver gives memory to four samples of depth that never leave the tile; Adreno and PowerVR as a whole; how long 49 short programs take to compile.
**The least sure numbers here:** the price of a triangle (6 to 18 cycles), and with it WEAK; the triangles after, for no shape of them exists yet; 4.9 Mcycles x A, which rests on one shader in four places and on today's overlap.
**The least sure looks:** fronts of two repeated bays on long houses, and boxes from 90 m on; one height for each point of the lamp map where boards of 40 m hang over lamps of 8 m.

**Decided differently**
| From | It said | Here | Why |
|---|---|---|---|
| the lead, g | two real lamps in the shader | none; beams as mesh on the road, blasts in the map | 2 to 2.6 Mcycles for one |
| the lead, f | shadow map chosen in the corner | at the point | a triangle across the border would read nonsense; 5 steps |
| `colour_water.md` | 10 bits into the table | 8 bits in sRGB | alpha is needed for the wet |
| `seam.md`, sketches a to c | haze from the corner | amount at the point, colour from the corner | long roads |
| `farcity.md` | pictures of blocks beyond 1,400 m | not now | .65 Mcycles for two passes and 28 MB |
| `farcity.md` | boxes from 150 m | from 90 m | 56 thousand triangles of the street lie between [C] |
| `materials.md` | glass by a rectangle, alpha says how much of the wall's colour | alpha is the glass, colours are true | one mask instead of two, so no line round windows; 138 steps instead of 185 [C] |
| `pacing.md` | a target for every rung | one target, smaller viewport | 20 to 30 MB |
| `night.md` | read the map 1.5 m before the wall | the map carries light 2 m into the wall | no shift that depends on the eye |

**Measured for lines 1 and 2 of section 12** (28 December, in the lab, all tiles of the city [C])
- Near tiles: up to 255,879 corners, 1,153,596 indices and 222 pieces; up to 211 m wide, 443 m high, 138 m deep; their largest triangle measures 244 m, so 1/256 m in ranges of 255 m holds every one of them. Tiles of the shore, the park and beyond the river are 313 to 374 m wide and need two ranges.
- Far form: 2.5 million corners and 12 million indices without the hills, 128 MB as they are. Triangles over 250 m exist only in the water (378, up to 3,400 m), the last ridge (126, up to 560 m) and the outer city (468, up to 760 m); those take coarser steps.
- The whole part of uv: signs 0 to 12 (the page), leaves up to 1,188 either way (for single cards it only says which one is mirrored; the parameter chooses the picture), fences 0 to 71.
- The game has no photo view. Soft focus exists in the replay, after his death, in tear gas and in scenes with talk; the test covers replay, death and telescope.

**How line 2 is to be built** (decided 28 December before writing it; what is built by then is said in the commits)
| Part | Decided | Why |
|---|---|---|
| switch | one flag that `cook` and `GpuMesh` know too, `R.phone` is another name for it; set in `Game::init` before anything is built: `GRIDLOCK_PHONE=1`, on Android the kept option or the words `new`, `old` of the speed test. `choose`, `judge` and the timers do nothing on this path | the corners are made long before the first picture |
| place | 3 x 16 bit from an origin on the same grid, steps of a power of two of a metre, each axis for itself; pieces are put together into ranges of at most 65,536 corners and 255 m; each piece carries its base and its origin | `share` can go on joining neighbours into one call where the origin is the same |
| index | the order and the numbers of `cook` stay, only the corners are numbered anew within their range | levels, `see` and the joining of runs work as they do |
| bodies made anew for each picture | places as three floats, the second stream as everywhere: 28 bytes | they stand all over the city; 16 bits would need a range for each |
| the crowd | keeps the order of its corners | `folkTex` is read by `gl_VertexID` |
| things in many copies | three rows, tint as four halves, four bytes for dent or moments: 60 bytes, not 80 | the lamp light of 12 bytes comes with line 7 |
| families | on this path `cook` sorts by kinds of its own: thing, wall, ground, sign, leaf, tree, pane | one program each |
| rungs | the size of a detail is reckoned from .8 of the window's lines, whatever the rung | a rung must change nothing but the size of the picture |

**The corner as it is built** (part 2a, 28 December; all [C], `lab phone` prints it for every kind of tile; "near" is every tile of the map at once, he has those within 150 to 230 m)
| Kind of mesh | Corners, thousands | MB before: corners + indices | MB now | of it |
|---|---|---|---|---|
| blocks, near (348) | 29,098 | 888 + 529 | 669 + 264 | 66 % |
| shores, ends, bridge, near (94) | 2,536 | 77 + 49 | 58 + 24 | 66 % |
| park, near (16) | 1,646 | 50 + 41 | 38 + 20 | 64 % |
| New Jersey, near (80) | 5,800 | 177 + 123 | 133 + 61 | 65 % |
| hills, near (170) | 801 | 24.4 + 23.2 | 18.5 + 11.6 | 63 % |
| the city from afar (538) | 1,430 | 43.6 + 31.4 | 33.3 + 15.7 | 65 % |
| city beyond, water, ridges, massifs (119) | 1,083 | 33.0 + 14.5 | 24.8 + 7.2 | 67 % |
| hills from afar (170, only when he comes near) | 671 | 20.5 + 9.2 | 15.4 + 4.6 | 67 % |
| things in copies (1,308) | 993 | 30.3 + 24.8 | 22.5 + 12.4 | 63 % |
| crowd, both sets | 17 | .5 + .2 | .4 + .1 | 67 % |
| all that moves, a picture: Times Square, dry and in rain | 62, 80 | 1.9 + .9, 2.5 + 1.1 | 1.7 + .4, 2.1 + .6 | 76 % |
- Every place is within half a step, every direction, uv, colour and byte within one; of 325 thousand places on the borders of tiles none has moved away from its neighbour of the same look. Where a tile near by lies beside one from afar nothing opens either, in height or across the border; along it 4,401 of 14,667 places differ by up to 8 mm. .5 % of the corners near by are there twice, .9 % from afar.
- Five tiles near by have parts higher or longer than a range; 38 of their pieces are cut, and 22 of towers from afar. A near tile drawn whole takes 15 % more calls than today (3,902 for all of them, not 3,382).
- `slim` takes 38 to 50 % of the time of `cook`, 5 to 8 ms for a block (measured on the lab's machine with `busy()`, -O1). Bodies: 1 to 3 ms a picture on one thread.

| Came out differently | Here | Why |
|---|---|---|
| measures of uv | three, not two. No bit more; the corner takes `aUV*(aN.w<-.1?1.:aN.w>.6?256.:32.)`, for before OpenGL 4.2 a nought of two bits is a third | with the tile sizes of `materials.md` 584 triangles near by and 856 from afar repeat 65 to 486 times: steel, wood, shutters, and from afar roads, stone and lawns |
| material, layer, parameter | all three corners of a triangle say what the last one says; where that differs a corner is made twice | today these bytes are `flat`. Handed over smoothly, a triangle between two layers would show all that lie between them. 19 thousand triangles near by, where grass meets rock |
| things in copies | their own middle is the origin, so `uAt` is not nought | the lamps of the fair and pieces of the river are built in the place where they stand, up to 1.5 km from their zero, and would have been 23 mm off |
| steps from afar | 1/64 m along the ground for hills and the city beyond too, 1/256 in height | they touch the city, and different steps open cracks. With 1/256 along the ground all of it would be 2,700 ranges and 3,700 calls; with 1/128 in height 4,925 of 14,667 places that a tile has in both looks would come apart by up to 4 mm where one look lies beside the other |
| bodies made anew | nothing says how far paint comes forward: 28 bytes have no room for it | only signs would need it (762 triangles in all 21 places of `lab cost` together), and they are a draw of their own: one uniform |

**The first picture** (part 2b, 29 December). `GRIDLOCK_PHONE=1` draws the whole game by the way of section 1, on the PC and in the lab, and in the app NEW PICTURE in OPTIONS does: `shared/phone.inc` (targets, light of the moment, drawing), `phone_glsl.inc` (five programs in ten forms), `phone_mesh.inc`. Beside today's LOW [S]: `phone/first-picture.jpg`. Nobody has timed it on a phone.

| Missing in it | Brought by |
|---|---|
| patterns: brick, joints, planks, cracks, folds of clothes, faces (one plain colour of skin), dirt; the lines of the mountain road, which `FS_SCENE` paints without a triangle | line 3, then 4, 5, 12 |
| the cars that `FS_SCENE` paints on roads beyond 230 m for one who looks from the air, with their lights and those of the street at night: there the avenues are empty | line 13, as marks (section 5) |
| every shadow, by day and by moonlight; shade in streets, courts and under roofs. So sunlit streets and pavements are lighter than today | line 4 |
| bars of windows, rooms, shops one can look into, what glass towers mirror. A window is a dark field or a lit one now | line 5 |
| leaves that stir; trees beyond 52 m, whose cards are left out (`drawn()`), so from the air the woods are bare colour; crowns that have burnt | lines 6 and 12, part 2c |
| lamps one by one, headlights, sirens, halos, light of boards and shops on the street; moving pictures on the video boards, each of which has one colour. All lamps of the town together are one glow near the ground | line 7 |
| wet streets, puddles, signs in the wet, falling rain | line 8 |
| lacquer that mirrors, chrome, panes, clouds, sun, moon, stars | line 9 |
| waves, foam, whatever water mirrors: it has the mean brightness of the sky | line 10 |
| tiles melting into one another: the look of which there is more is there, and then the other; what gets thin before the camera is there or not | line 11 |
| the crowd in the stands and people far off; dents, mud, bent bodies | line 12, part 2c |
| smoke, fire, marks, bullet holes, sparks, dark patches under feet and cars, tape look and soft focus of the replay | line 13 |

| Program | Steps for a point (limit) | Steps for a corner: place + rest | Registers |
|---|---|---|---|
| plain: still, from afar and bodies, things in copies | 37 (60) | 49 + 101, 48 + 98, 61 + 125 | 32 |
| front: still, from afar | 160 (170) | 45 + 152, 38 + 149 | 32 |
| cut: still, from afar and bodies, things in copies | 70 (110) | 47 + 160, 40 + 157, 59 + 190 | 32 |
| sky; last | 40 (40); 39 (45) | 47 + 141; 15 + 15 | 32 |

None spills [C, G610]. The corners of `front` and `cut` are 22 and 30 steps over the 130 of section 3, those of what is cut out in copies 60: the one says where windows are, the other turns the back of a sign into bare metal and lets light through leaves; lines 5 and 6 write both anew.

**What the eight places of the speed test ask for**, 80 % of 2400 x 1080, mean of six pictures (`lab counts`) [C]
| Place: today, **now** | Triangles, thousands | of them in the main pass | Calls | in the main pass | Passes | KB sent for a picture | Buffers, MB | Textures and targets, MB |
|---|---|---|---|---|---|---|---|---|
| title view | 904, **600** | 878, **600** | 988, **734** | 942, **732** | 22, **2** | 657, **498** | 224, **174** | 485, **334** |
| Hell's Kitchen, day | 782, **436** | 483, **401** | 850, **554** | 635, **542** | 19, **2** | 1842, **1189** | 310, **231** | 485, **334** |
| Times Square, night | 711, **400** | 422, **370** | 825, **447** | 571, **434** | 20, **2** | 1861, **1121** | 269, **204** | 485, **334** |
| a street in rain | 627, **372** | 452, **342** | 882, **551** | 680, **539** | 23, **2** | 1109, **799** | 275, **208** | 485, **334** |
| driving fast | 476, **302** | 326, **272** | 721, **447** | 571, **434** | 23, **2** | 999, **745** | 245, **188** | 485, **334** |
| chased, three stars | 664, **370** | 409, **339** | 894, **479** | 586, **467** | 19, **2** | 1586, **911** | 259, **197** | 485, **334** |
| the Mud Bowl | 1453, **981** | 1401, **930** | 399, **282** | 374, **276** | 22, **2** | 1390, **586** | 261, **196** | 487, **334** |
| the river front | 511, **288** | 390, **258** | 319, **176** | 219, **164** | 23, **2** | 714, **538** | 241, **185** | 487, **334** |

- **Most of what is saved is what is not there yet.** Today's 20 other passes, shadow maps first, take 28 to 41 % of the triangles of a street; in the main pass alone there are 12 to 34 % fewer than today, for details are chosen for 80 % of the lines, and panes, far trees and the crowd are missing, and 15 to 26 % fewer calls. The street has 401 thousand triangles and 542 calls where section 1 wants 130 and 170: lines 11 and 12 have to bring that, and nothing before them will.
- Of the textures 291 MB are the 13 pages of signs (line 15), 21 MB the target with its depth at all the lines, 14 MB leaves. Of the buffers 109 MB are the far city, 13 to 60 MB the near one.
- Bytes of a picture: the bodies, and 60 for each piece; 4 KB more while the evening changes the colours of the last pass.

**The processor's part** (`lab cost` at LOW, 21 places, the middle one of 90 pictures; on the lab's machine and without a driver, so what half the calls save there is not in it) [measured there, counted with callgrind]
- The game's own drawing code takes .8 to 2.7 ms, 92 % of today's time on the mean, 85 to 98 % from place to place. Before the corners of bodies were given their paint once for each run of the same it was 108 %.
- Of 30.2 million instructions for a picture of Park Avenue (today 32.9) the bodies take half: 9.3 to build people and what they do, 6.6 to turn 30 thousand corners and 35 thousand triangles into the phone's form (`brew`, today 8.5). 6.6 go to what hides what (`Renderer::hang`), 2.0 to what is seen, 2.2 to the game itself. So line 12 is what helps the processor most, as it does with triangles.
- Longer than today: the first picture, which makes 76 things in copies, by 5 ms, for the phone's corners come on top of `cook()`; and the one in which the hour jumps, by 2 ms, for then the whole table of the last pass is made at once. The start of the game takes as long as today.

| Came out differently | Here | Why |
|---|---|---|
| far city | places in metres and indices of 32 bits, 28 bytes a corner, joined as today | the lead's decision: 43 calls instead of 447. Its places are rounded as `slim` would do it, so nothing opens beside a near tile; 87 % of today's bytes, not 65 |
| colours of materials | `Slimmer::TONE`: how light and how colourful the pattern of each material leaves it, measured with `lab tones` | without its pattern asphalt was a quarter too dark, brick a third too red, a lawn too green. The tiles of line 3 get a mean that changes nothing, and the numbers stay |
| what a corner of a wall with windows holds | bays and floors in uv, half the width and height of a window, home or office, a number for the house | what `FS_SCENE` works out for each point from its table of styles is the same all over a wall. In the program the table took 64 registers |
| `M_LAND` | its corner has the mean colour of what lies there, not the amounts | the same: 64 registers, and hills are drawn by `plain`. Line 4 makes two tiles and that colour of the same bytes |
| light of the lamps | one glow near the ground, `uGlow` | the city has to be readable at night before line 7 |
| the haze's side towards the sun | things in copies get it from the processor, one byte each | 18 steps less for each of their corners |
| the sky | a dome of 480 triangles with the colours of the hour in its corners, the glow round the sun at the point | the pictures for colours and clouds come with line 9 |
| lit windows from afar | go on and off in groups of 2, 4, 8, as in `FS_SCENE` | faded to their mean, the city at night was a grey wall |
| shape of the picture | that of the window, not of the rung | a rung is rounded to whole points and showed other triangles at its edges |
| last pass | from the middle of the first point to the middle of the last | nothing beyond the part that was drawn is read; at 100 % each point hits its own |

**The phone's side** (part 2d, 29 December). Nothing of it has been on a phone; the app itself has played it on Linux (`tools/phone/phone.sh`, six starts one after the other), and GitHub's emulator starts it with both pictures.
| What | How it is |
|---|---|
| the choice | OPTIONS, *Picture*: OLD PICTURE, which is the usual one, or NEW PICTURE. It is written down at once (`picture.txt` beside the saved game), holds from the next start, and the page says so. `Choice` in `gridlock.cpp` knows it before anything is made. At the cable the words `new` and `old` hold for one start |
| a start that does not get through | while the new one starts a second file says how far it is: the step of loading, the name of the shader, the first picture, the title. It goes away when he has come to a page of the menu or into the game, when he leaves by himself, or after half a minute on the title: from then on he can choose again. A start that finds it takes the old picture, says so on the title page and in OPTIONS, and the results of the speed test carry what stood there (`fell="..."`), so no cable is needed to learn why |
| what counts as that | the program dies in front of him while it loads or before he has done anything on the title page; a shader is refused; no target can be made, not even a small one with one sample; the first picture, drawn behind the loading picture and read back once, is one flat colour (`Pocket::wrong`). If the system ends the game while it lies behind another app, that does not count. Where nothing can be written down the new one is not tried at all |
| speed test | pages, lines (`picture=new`) and the copied text say which was measured. THE GAME AS IT IS also weighs the chip at full speed behind a load, as the looks do, for this picture leaves it time to spare. WHAT EACH PIECE COSTS puts thirteen others beside it: 100 and 58 % of the lines; nothing in the main pass; without the city near by, from afar, bodies, things in copies, what is cut out, the sky; corners without their points (a picture of eight by eight points); every solid triangle twice, the second time behind itself; one sample; without writing. `idle` says in how many pictures the chip had to wait for the processor in spite of the load: then the milliseconds are too many |
| not offered with it | the simple and the rich look, their pieces and SEE FOR YOURSELF, for they are made of the PC's renderer; asked for by word they are `lost`, and the rest is measured. Nor *Graphics*, which chooses a quality of that renderer |
| one target for all rungs | it is as large as the window, 1080 lines at most, whatever is drawn first. It used to hang on `R.scale`, which the speed test does not touch, so that every change of the lines there made a new one |
| governor | as it is; its last resort, `lite`, makes details 1.4 times as coarse here too |
| OpenGL ES 3.1 | `es.cpp` writes down what lies in every vertex array. A piece with a base of its own costs no question, five buffers moved when the base is another one than before, and nothing when it is not: 570 such pieces in three places, 23 changes, 155 moves [C]. Before it was fifteen questions and ten moves for each |
| start | on the lab's machine 3.5 to 7.4 s with the new picture, 11.3 to 30 with the old one [measured there, some twenty starts each]: 13 programs, not 34, and no pictures to judge the quality by. In GitHub's emulator, whose processor draws, 9.5 to 12.2 s and 85 to 170 [six and eight starts]. What it is on a phone nobody knows |

| Decided differently from the order | Why |
|---|---|
| "without bodies and cars" are two pieces | bodies are made anew in every picture and things in copies are not: line 12 wants to know them apart |
| a picture of eight by eight points for the corners alone, not triangles that are turned away | a driver may drop a call of which no side shows, and then nothing is measured |
| THE GAME AS IT IS weighs the new picture behind a load as well | it may be quicker than the processor makes it. A chip with time to spare slows down, and its milliseconds would be those of the processor |
| *Cost of a picture* in OPTIONS works on phones and on Windows | it never did, only on the Mac: whoever looks round with the new picture sees pictures a second, the slowest, the processor and the rung, and a picture of the screen has them in it |

Whose the triangles are, and how often a point is painted for each one that is seen [C, `lab counts`, 2400x1080 at 80 %; what the chip leaves out by itself is not in it]:
| Place | near by | from afar | bodies | in copies | cut out, counted a second time | paintings a point |
|---|---|---|---|---|---|---|
| title view | 28,000 | **558,000** | 18,000 | 7,000 | 58,000 | 1.3 |
| Hell's Kitchen, day | **172,000** | 80,000 | 39,000 | 111,000 | 56,000 | 1.7 |
| Times Square, night | 43,000 | 67,000 | 36,000 | **231,000** | 9,000 | 1.8 |
| a street in rain | 37,000 | **157,000** | 26,000 | 122,000 | 35,000 | 1.7 |
| driving fast | 32,000 | 101,000 | 24,000 | **110,000** | 21,000 | 1.7 |
| chased | 40,000 | 100,000 | 32,000 | **165,000** | 32,000 | 1.8 |
| the Mud Bowl | 95,000 | **779,000** | 20,000 | 35,000 | 103,000 | 2.7 |
| the river front | 12,000 | **217,000** | 19,000 | 9,000 | 10,000 | 1.4 |

The tests were tried with mistakes put into the sources, each found by its own part of the suite: a start that has died is not looked at (`bench`), a target for every rung (`phone`), a piece that is not given back (`pieces`), a call that keeps the base of the one before it (`bare`). `phone.sh` finds the first two as well, and the fifth of its starts one that had been made in earnest: who left from the title at once was told at the next start that the new picture had not got through.

**What part 2c has to know**
- **Whatever is drawn belongs to one of the pieces** (`Pocket::Less`): `suite pieces` holds that near + from afar + bodies + copies + sky are all triangles and all calls of the main pass. The crowd and the trees from afar need a place there, and what is cut out has its programs in `Pocket::single()` as well.
- `phone.sh` holds the paused picture before the screen was taken away against the one after, point for point. What moves by the clock of the program and not by that of the game breaks it.
- The first picture is read back once at the start. Whoever lets it begin black has to lift that in `Game::proof()`.
- On OpenGL ES 3.1 a base moves the places 0 to 4 of a vertex array and no others (`Shape` in `es.cpp`). What is drawn with a base has its corners there, and there only.
- **Two passes are a promise the suite holds** (`suite phone`): whatever turns to another target between them is a third. What has to be drawn into a texture goes before the main pass, as one small job.
- `Slimmer::coat()` keeps the paint of the corner before, and `slimBody()` works it out once for a whole run. What asks for more than the eight bytes of colour, light and material and for its `Lie` (fronts and the ground of the hills do) has to say so where `dress()` returns; `suite phone` makes every corner once more by itself and finds it.
- Bodies are one box each, and have no rings of shadow maps: line 4 decides whether `brew()` has to sort them by map again.
- The whole suite with `GRIDLOCK_PHONE=1 LAB_SEE=1` keeps every limit but for these: `ground` (it looks for patterns, line 4), `fair` (the crowd is not made, 2c), and one of `zoo` that Low breaks without the switch too, and did before: two cats 36 m from a shot run two metres and stop. `bench` and `looks` are about the PC's renderer and play with that whatever is said; `pieces` is the speed test with this one.
- `Kin` (`kinOf`, `drawn`, `sortOf`) is the list of what is drawn and by which program; what is not `drawn()` is thrown away when the mesh is cooked, so it costs nothing. The crowd, trees from afar and panes begin there.
- **Trees from afar:** `Flora::init` skips `sit()`, which draws the old corners (`GVtx`) into the portraits; it has to read `Slim`, or be given the meshes before `press()`. `R.port` is not made.
- **The crowd:** `slimCrowd` is ready and tested, `Extras::due()` and `make()` do nothing on this path, `folkTex` is not made. A piece has 60 bytes (`InstP`), three of them free; two moments and how much of the second need six.
- **What gets thin, and tiles that change:** `pick(.., SOLID)` and `nearFirst` choose the one of which there is more. A mask of samples (`glSampleMaski`) works in the tile; without the extension there is one sample, and it has to stay as it is.
- Cut-outs write their cover into the alpha of the picture. Nobody reads that alpha before line 8, which then has to blend it away (one, zero; zero, zero).
- `uStep` and `uAt` belong to the range and change with its base. 65,535 is a corner like all others: never switch on primitive restart.
- `Ink` reads the noise from its unit (`TU_NOISE`) and trusts the renderer to have bound it. So does nobody else.
- A sampler or number called like one in the list of `makeProg` (`uLeaf`, `uRoof` ..) is set to a unit there.
- `M_GLOW` burns by itself with 1.5 that stands in no byte; `own()` adds it. How rough something is has no place, but for the back of signs and for who is left out first of the trees from afar.
- Some 350 triangles a picture, where a sleeve ends at a hand, and 150 of each crowd name two materials and stay so, for there no corner can be made twice. `plain` does not see it; line 12 has to keep them apart.
- The far places are rounded to `World::steps`, the ridges to 1/8 m: whoever makes new far houses keeps to it, or hairlines open.

**Afterwards, not now:** `Renderer::swift` (short corners) for the game's own materials on the PC: it would save corners there too, but doubles the programs a PC compiles at the start. The lamp map and the far boxes for LOW and MEDIUM on the PC. Pictures of blocks. A real lamp and a glow for STRONG. Relief close by. The crowd as pictures at every distance.
