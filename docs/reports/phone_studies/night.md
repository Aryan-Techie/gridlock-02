# Night on the phone: lamps, signs, windows, headlights

Study of 28 December 2026 for step 2, parts 3 and 4 of `docs/PHONE.md`. Nothing was built, run or measured for it.
Marks: **[M]** measured, stands in a report. **[R]** read in the code. **[E]** estimated here. **[G]** guess.

## The answer in short
1. All light of lamps, signs, shops and cars goes into one small map seen from above: 256 x 256 points of 1 m, four bytes a point. The material shader reads it once.
2. The processor puts the map together, not the graphics chip. No pass, no change of target. It sends 256 KB a picture; today's lamp lists send about 318 KB [R].
3. In lit streets this read takes the place of the shadow read: the moon has about a tenth of the strength of a lamp there [R]. So night should cost about what the day costs [E].
4. Halos are sprites inside the main pass, tested against depth by the chip and faded by the processor. Signs carry their glow as a frame of triangles.
5. Wet streets: the ground writes how much it mirrors into the alpha of the picture, everything else writes zero. Signs and lamps are then drawn a second time upside down and added times that alpha. No screen read, no stencil, no second picture.
6. People and cars get colour and direction of their lamp light from the processor, one value a body. That is better than the map and costs no read.

## 1. How night light is made today

**The path [R].** Everybody calls `R.light(place, colour, reach, direction, cone)`. `lampLights` adds the street lamps. `gridLights` keeps the 480 best, writes them into a texture (3 x 480, 32 bit floats) and gives each cell of a grid of 96 x 96 cells of 7 m a list of the 16 strongest. `lampsOn` in the shader walks that list: 7 lamps at LOW, 16 above. Every lamp costs 2 or 3 float reads, two divisions, a cone, and a highlight if the surface is smooth. `lamps()` is the same without lacquer. `lampGlow` replaces lamps beyond 120 to 175 m by a pattern of cosines, pools every 26 m.
**Halos [R].** `R.halo` queues discs. `VS_HALO` asks the half-size depth picture eight times a disc how much of the lamp is hidden. They are added in a pass of their own together with the light in the air (`airLights`, the 15 strongest lights, `FS_AIR`). Neither the depth picture nor that pass will exist on the phone.
**Scale [R].** All lamp colours are multiplied by `uGain` (.94 / exposure, a fifth more at night). A lamp therefore looks the same at every exposure. The map can keep plain numbers and the shader multiplies once.

| Source | How many | Near in Times Square | Moves or changes | Reach, colour | Filled by | Marks |
|---|---|---|---|---|---|---|
| Street lamps (`PR_LAMP`, emitters of kind 6) | one each 24 m of kerb | about 50 within 125 m, 110 within 185 m [E] | fixed; go out when knocked over (`broken`); fade 18.6 to 20.4 h | 22 m, cone down, {2.5, 1.43, .60}, bulb at 7.7 m | tiles, `R.lamp`, `lampLights` | [R] |
| Lights of the fronts in Times Square | 4 a front, 9 fronts, 1 at the round drum, 5 at the narrow tower | about 30 | fixed, fixed colour | 26 to 34 m, warm, blue, pink, yellow | `wLamp` when the tile is built | [R] |
| Theatre marquees | 25 | about 15 | fixed | .9 of the front, {1.5, 1.15, .7} | `wLamp` | [R] |
| Boards and screens (`M_SIGN`, `M_SCREEN`) | a front of 70 x 30 m holds about 28, so 250 to 300 in all; about a third are video [E] | over 150 [E] | video moves all the time, 16 channels | **light nothing themselves** | `wSigns`, `wBoard` | [R] |
| Neon, lamp glass, screens of shops (`M_GLOW`) | many small ones | hundreds | fixed | light nothing; glow by brightness | meshes | [R] |
| Lit windows (`M_FACADE`, `M_CURTAIN`, `M_WINDOW`), shop windows (`M_SHOPWIN`) | thousands | all walls | share lit by the hour: homes up to .62, offices .55 to .10 at 3 h | light nothing; held below the glow | shader, hash per room | [R] |
| Head and tail lights | 12 nearest cars within 130 m; the first 3 with two lamps, 7 with tail light: 22 at most | 10 to 20 | every picture | 34 m, cone, {5.4, 4.7, 3.4}; tail 3 to 5 m red | vehicle drawing | [R] |
| Sirens | 5 cars at most | 0 to 5 | flash and change colour about 2 times a second | 17 m, red and blue, 5.0 | vehicle drawing | [R] |
| Signals | halos to 260 m, 14 real lights within 60 m | 14 | change with traffic | 9 m | `Traffic::drawSignals` | [R] |
| Shots, sparks, explosions (`Fx::shine`) | 24 at most | 0 to 5 | last .06 s (shot), .7 s (explosion) | shot 5.5 m {1.6, 1.0, .42}; explosion 32 m {13, 6.2, 2.2} | effects | [R] |
| Fire on the ground, burning cars | 4 at LOW, one a car | 0 to 2 | waver | 4.5 to 14 m orange | effects, vehicles | [R] |
| Lanterns (kind 5) | 12 nearest within 75 m, halos to 260 m | few | fixed | 13 m {1, .80, .52} | `lanternLights` | [R] |
| Fair, Mud Bowl, bridge, tolls | 10 to 40 each place | none | some turn or blink | 6 to 110 m | their own drawing | [R] |
| Moon | 1 | hidden by lamp light | slowly | {.122, .140, .176}, with shadow maps | `environment` | [R] |
| Sky and town glow | 1 | | hour, rain | up {.072, .074, .100}, down {.082, .062, .048}; in rain {.112, .098, .094} | `uPal` 8 and 9 | [R] |

**What it costs [M].** Leaving out the lamps saved 16.0 ±7.6 ms in Times Square and 4.3 ±.3 ms in the street (LOW, 1920 x 864). Leaving out the shadow reads saved 11.9 ±3.4 ms in Times Square at night: that is moonlight. Shadow maps cost 3.3 Mcycles in the street by day.
**What is wrong with it for the phone.** Long loop, 32 bit floats, and it helps to push the shader over its registers. And the brightest things of the place, boards, screens and shop windows, throw no light at all [R].
**Wet streets at LOW [R].** The mirror of puddles and the reflections found on the screen are off. Wet ground shows `envAt`: invented fronts with invented lit shops. No sign is ever mirrored at its place.

## 2. One map of lamp light

### The map
| Question | Proposal | Why |
|---|---|---|
| Size | 256 x 256 points of 1 m, eye in the middle, wraps round (the place in the world gives the point) | reaches 128 m, where `lampGlow` begins today. A pool is 8 to 10 m wide, a strip before a shop 3 m |
| Format | RGBA8. Colour as square root, range 0 to 4. Alpha: height up to which the light reaches, 0 to 64 m | one plain read, no extension; square root keeps the dark steps fine; a little noise when packing hides the rest |
| Second choice | RGB9_E5 plus a small second map for the height | no clipping, but a second read. Only if RGBA8 shows bands |
| Layers | three layers of one array: street, deck, below | see "what must not be lit" |
| Far | second map 128 x 128 points of 8 m, read at the corners of far tiles only | replaces `lampGlow`, no cost for each point |

```glsl
vec4 m = texture(uLampMap, vec3((vP.xz + N.xz*1.5)*uMapScale, vLevel));   // one read
vec3 lamp = m.rgb*m.rgb*uLampGain * clamp((m.a*64. - vP.y)*.35 + .5, 0., 1.) * (.62 + .38*N.y) * vShare;
```
- **Direction.** Unknown in the map, so three tricks replace it: read 1.5 m in front of the surface (a wall takes the light of the pavement before it, the side of a body facing a shop reads a brighter point), more light from above than from the side, less from below.
- **Height.** A lamp stops at 8 m, a shop at 4, a marquee at 7, boards reach 40 to 60. Where several meet, alpha is the mean weighted by brightness. Loss: orange light of lamps reaches a little too high where boards are near. If that shows: four heights (1, 6, 16, 36 m) as a 3D texture. Still one instruction, about double the texture time [E].
- **People, cars, things in the hand.** The processor knows the lamps of each 8 m cell. For each body within 60 m it adds them up once: a colour and a direction, eight numbers beside the matrix. Shader: `C*(.45+.55*max(dot(N,D),0.))`. No read, right side lit. A quarter of the bodies a picture, blended over .15 s.

### Who builds it and when
| Part | When | Work [E] |
|---|---|---|
| Fixed light, as floats, kept by the processor | a strip of 16 m when the eye has moved 16 m; whole tiles are prepared by the worker that builds them | 1,500 points a lamp, about 20 lamps a strip: under .1 ms on another core |
| Walls in the way | once a lamp: 64 rays round it in the collision world, light ends where the ray ends, soft over 1 m | 1 to 5 µs a ray, so .1 to .3 ms a lamp, on the worker; result kept with the tile |
| A lamp breaks, or comes back | its 44 x 44 m are summed again from the 5 to 10 lamps that reach there; dies in .2 s with two flickers | about .03 ms, once |
| Video boards | 16 channels: mean colour of each channel over time as a small table made at build time (3 KB). Their light is kept in four groups of channels and added ten times a second | about .1 ms a time on another core |
| Head and tail lights, sirens, fire, explosions | stamped each picture into a copy of the packed map: a car 34 x 14 m, 400 points | 20 cars: about .05 ms |
| Sending | the street layer each picture, 256 KB, three textures in turn so that the driver never waits or copies | the other layers only when they change |

- The place of the points is fixed in the world, so the map does not swim when the eye moves.
- Edges: light fades over the last 12 m, and the far map fades in.
- Everything is computed for the picture's `Snap`, so replays show it too.

### Moving light
- **Headlights** light the road, people and walls through the map: a soft fan, brightest 6 m ahead, with height 1.5 m (walls above stay dark). The hard edge of today's beam is lost.
- **Two real lamps** stay in the shader as plain uniforms, no list, no read. Lamp A: the player's own headlights, or a torch, or the nearest street lamp when on foot; it gives a highlight on paint, wet ground and skin. Lamp B: the strongest of explosion, siren, shot, fire. Both off by a uniform when none is near, so that a quiet picture does not pay for them.
- **Sirens**: stamp of 17 m in the map, changing red to blue, plus halo. On walls the light climbs to 8 m. That alone will carry the mood.
- **Shots** last .06 s: lamp B and the sprite of the flash. Not in the map.

### What must not be lit through
| Danger | Cure |
|---|---|
| Lamp behind a house lights the court | rays when the lamp is prepared (above) |
| Street light inside rooms | every corner of fixed things gets one byte: two bits for its layer, the rest its share (0 to 1). Rooms: share 0, and their own lamps baked into the corners. The worker computes it when the tile is built |
| Bridge deck lights the road or river below, elevated road likewise | layer "deck" for corners that belong to it; its lamps are stamped only there. Under the deck: layer "street", where the ray upwards of street lamps does not matter |
| Street light in subway, tunnels, sewers | layer "below" with its own lamps |
| Roofs | alpha: light of lamps ends at 8 m; roofs of low houses get share 0 except near boards |
| Bodies that walk from one to the other | the processor chooses the layer by the floor they stand on and blends .3 s |
| Open door of a shop | the shop's lamp puts a strip of light on the pavement; that is enough |

The free byte in the corner format has to be looked for; if there is none, the second byte of the shade that part 2 bakes for each corner can hold it. **Unsure.**

## 3. Signs, screens and windows as sources
**Finding them.** When a tile is built, walk the triangles with `M_SIGN`, `M_SCREEN`, `M_SHOPWIN`, `M_GLOW`, group them by 4 m and by facing (this is the worked-out design G3 in `reports/gfx_light.md`). Colour: the mean of the picture's place on its page, taken when the page is painted. Shop windows: a colour for each trade.
**Their stamp.** Light on the ground at distance d: brightness x area x cosine / (3.14 d² + area) (G3). As a picture: a half disc before the front, dark at the wall itself, strongest about half the height of the board away. A shop window: a strip 3 to 4 m deep. G3 found that real windows light a pavement 5 to 10 times more than their shown brightness says and used 6. The hand-placed `wLamp`s of the fronts go out on the phone when the boards themselves light, or both would add up.
**Lit windows of homes and offices** are too weak to stamp one by one. A wide, very soft warm patch at the foot of each front (.05 to .1), times the share of lit windows of this hour.

**Mirrored in wet ground, without reading the screen**
| Way | What it shows | Weak side | Use |
|---|---|---|---|
| A. Upside-down signs: the sign meshes a second time, mirrored at the road, blurred copy of the page (three or four steps smaller), stretched 1.2 to 1.5 times downwards, added times the alpha the ground wrote | real pictures of real signs at the right place, broken by puddles | a car between road and sign does not hide the mirror image; only right where the road is flat | **LOW and STRONG, the main way** |
| B. Streaks for lamps, signals, head and tail lights: the halo list a second time as tall soft sprites below the ground | the long lines everyone knows from wet cities | same | LOW, STRONG; WEAK the 24 nearest |
| C. The lamp map read where the mirrored ray meets the front (`envAt` already works out that point) | soft colour, no shape | none | damp ground, car paint; the only one at WEAK |
| D. One small picture of sky and town, 128 x 128, one sixth a picture | shapes far off, sky | near things in the wrong place | paint, glass, water (part 4 of the step) |

How A and B stay cheap and right:
- Colour target RGBA8. Solid materials write alpha 0; asphalt, paving, paint lines and puddles write mirror strength: `wet x puddle x (.04 + .96 (1 - V.y)^5)`. In dry nights a little at flat angles, as `FS`'s `mw` does today at higher tiers.
- Order: solid things, then upside-down signs and streaks with `glBlendFunc(GL_DST_ALPHA, GL_ONE)` and depth test off, then panes, smoke, halos. The tile keeps alpha, nothing is read back.
- What stands before the road has alpha 0, so cars and people hide the mirror image by themselves.
- Only boards that face the eye and lie in tiles that are seen; else a sign behind a house would shine through the road.
- Waves: the sprite's shader shifts its read by the same slow noise as the puddles, and rain rings shake it.

## 4. Halo and glow without a glow pass
| Point | Proposal |
|---|---|
| Shape | one quad, one read of a 64 x 64 one-channel picture: soft disc; for street lamps a weak star of six rays |
| Size | as today: 1.5 m for a street lamp, .7 signals, 1 m lanterns; wider in rain and fog (`mist`). Never under 3 points of radius: then fainter instead of smaller. Never over .15 of the picture's height |
| Against walls | normal depth test, quad pulled .4 m towards the eye. The disc is cut where a corner stands before it; the lamp is cut there as well, so it looks right |
| Against flicker | the processor asks its own coarse depth picture (`Veil`, used for choosing what is seen) whether the bulb is hidden and fades over .15 s. No depth read, no rays. Lamps that it cannot judge stay on and trust the depth test |
| Adding | after the tone curve, so blend `ONE, ONE_MINUS_SRC_COLOR`: it brightens but never burns out and keeps its hue |
| Signs, neon | a frame of triangles round each board, .8 to 1.5 m wide, colour of the board at the inner edge, black at the outer, fixed mesh, additive. Neon letters: soft light painted into the page behind the letters |
| Screens | the same frame, colour of the channel from the table |
| Beams of headlights in rain and fog | one flat cone sprite a lamp, 6 nearest, only with `mist` |
| How many | 110 lamps, 30 signals, 40 to 60 car lamps, 12 lanterns: 200 to 250 quads in one call; sign frames 2 to 4 thousand triangles |
| When too many | sorted by strength, the weakest fade out (as `airLights` does), none pops |

## 5. What it costs
Rough scale [E]: 1920 x 864 are 1.66 million points; with the measured 2.2 shaded points for each one seen, one cycle for a group of sixteen points is about .11 Mcycles a picture on two cores. The plan allows about 50 cycles a group. All numbers below are estimates and must be replaced by malioc.

| Part | Reads | Cycles a group | Mcycles a picture |
|---|---|---|---|
| **Today**, 7 lamps from the list | 2 + 14 to 21 float reads | 120 to 150 (from the measured 16 ms) | 14 to 17 |
| Lamp map with height and share | 1 | 4 to 6 | .5 to .7 |
| the same with four heights (3D) | 1, double time | 6 to 8 | .7 to .9 |
| Lamp of a body from the processor | 0 | 3 | instead of the map |
| One real lamp without highlight / with | 0 | 6 / 11 | .7 / 1.2 where it is on |
| Colour in damp ground from the map (C) | 1 | 6 | .2 (ground only) |
| Small picture of town (D) | 1 | 4 | .1 to .2 (paint, glass) |
| Upside-down signs and streaks | 1 | 4, on a third of the picture, 1.5 layers | .1 to .2 |
| Halos, 250 | 1 | 3, on about .1 to .2 of the picture | .02 to .05 |
| Sign frames | 0 | 1 to 2 | .02 |
| **Saved**: shadow read of the moon in lit streets | -1 | -4 to -8 | -.5 to -.9, and the shadow maps |

**Sum for Times Square in rain:** about 15 to 20 cycles a group more than an unlit look, 10 to 15 when the shadow read goes. **Processor:** less than today; the lists of `gridLights` fall away, about .2 to .3 ms of the new work lies on other cores [E].
**Memory:** three street textures and two layers, 1.3 MB; floats of the processor 2 to 4 MB.

**When the shadow read may go [R].** The sun is gone at 1.5 degrees below the horizon, the moon comes at 3. Between them nothing throws a shadow. That is the moment to change shaders, unseen. In the hills, on the river and at the Mud Bowl the moon keeps its shadows.

**Lost against the PC:** direction and highlights of all lamps but two; hard edge of headlight beams; light in the air between lamps; mirror images with cars in them; own highlights of lamps in paint (sprites and picture D stand in); wide glow over the picture.
**Better than the PC today:** boards, screens and shop windows light the street in their own colours. The same map could later serve LOW and MEDIUM on the PC.

| Level | What it gets |
|---|---|
| WEAK | map 128 x 128 of 2 m, sent every second picture; read for each point on the ground, at the corners on walls; no real lamps (explosion and siren in the map); 60 halos; streaks of 24 lamps; signs mirrored as plain coloured cards |
| LOW | all of the above, one real lamp, second only with sirens and explosions |
| STRONG | two real lamps with highlight, four heights, beams in rain |

## 6. Ten pictures that decide
| # | Place and moment | What to look for |
|---|---|---|
| 1 | Times Square, 21:30, rain, eye at walking height (place `times` of the speed test) | real sign colours in the road, streaks broken by puddles, three or more hues on the pavement, black sky not brown |
| 2 | the same, dry, people within 5 m before a shop window | faces lit from the window's side, readable, skin natural |
| 3 | Side street in midtown, 23:00, between two lamps | pools with dark between them that is still readable; no light through houses into the court |
| 4 | Drive down Broadway at 120 km/h, a film of 5 s | no pool, halo or streak pops; no swimming of the map; own headlights feel right |
| 5 | 19:00 to 20:30 in steps of 10 minutes, one street | lamps come up without a jump; change of the shadow read not seen |
| 6 | Bridge deck and the road below it, night | deck lamps light only the deck; towers still flooded; river has streaks |
| 7 | Stairs to the subway and a shop's room, looking in and out | no street light below or inside, no hard line at the door |
| 8 | Chase in a narrow street: two sirens, shots, an explosion, a burning car | red and blue climb the walls, explosion lights the street for a moment, nothing turns white |
| 9 | Mud Bowl and fair at night, then the dark hills | flood lights as pools, moon shadows still there, land not black |
| 10 | Roof over midtown and the promenade by the river, 22:00 | lit windows and strings of lamps to the horizon without shimmer, no seam between near and far map |

Each also with a lamp knocked over in 3, and at WEAK beside LOW. Beside them the same place from the PC at MEDIUM.
Helpful numbers from the picture [G]: median brightness .10 to .20, under 1 % clipped, under 15 % darker than .02, at least three hues with saturation above .4 on the ground in picture 1.

## Order of building
1. Map with street lamps only, read by the ground and walls; compare with today's picture in place 3. 2. Bodies lit by the processor. 3. Headlights and sirens as stamps, lamp B. 4. Boards, screens, shops as sources. 5. Halos and frames. 6. Alpha of the ground, upside-down signs, streaks. 7. Layers and shares for rooms, bridge, below. 8. WEAK.

## Unsure
- Whether sending 256 KB each picture costs time in the driver (ghost copies) although three textures take turns. The speed test should have it as a word of its own.
- Whether adding with the alpha of the target is as cheap with four samples on Adreno and old Mali as it is here.
- Number of boards and of near lamps: worked out from the builder's rules, not counted in the running game.
- Whether a free byte exists for layer and share.
- Whether one height in alpha is enough in Times Square; picture 1 and 8 decide.
