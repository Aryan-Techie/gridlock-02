# The seam between game and renderer

28 December 2026, for step 2 of `docs/PHONE.md`. Read in the code of the branch `phone`; nothing was built, run or timed for it.
**[R]** read in the code. **[M]** measured on the phone earlier, from `docs/reports/phone*`. **[C]** concluded. **[G]** guess. Functions are named, not lines.

## In short
1. [R] The seam is there and narrow. `Game::draw` fills public lists of the one `static Renderer R`, calls `R.render(v, focus, ground, fb, pw, ph)` once, then `front.paint` writes text and buttons into the same `fb` at full size.
2. [C] A second renderer fits as a branch **inside** `Renderer::render`: the first part (light, choice of what is seen, sending) stays common, everything from the walls' depth to the last pass is replaced. Game code does not change.
3. [C] All buffers can stay as they are: one corner format of 32 bytes, one instance format of 80 bytes, index ranges by family and level.
4. [C] What cannot stay is whatever reads the picture back: soft smoke, bullet holes, halos, occlusion, reflections, exposure, glow, depth of field. Part 5 has a cheap form of each.
5. [C] Of the 34 programs 17 are not needed by such a renderer: five for mirrors, twelve for passes behind the main one.
6. [C] Worst trap: `render` also empties `lights`, `bulbs`, `halos` and `defN`. A second path that forgets one grows with every picture.

## 1. What the game hands over in a picture
Order in `Game::draw` [R]: `R.choose` if the quality was changed; `R.resize`; `insts` and `lights` emptied; `W.draw`; `lanternLights`; `fires.show`; `Kit::westLive`; `player`; `life`; `fauna`; `police`; `drawRiders`; `cars`; `traffic.drawSignals`; `harbor`; `missions`; `fairground`; `crunch`; `stands`; `also` (tests); `fx.emitQuads` last, because the others leave shades and torches with it; `R.render`; `front.paint`.

| List | Filled by | Format | Size | Emptied by | Used by |
|---|---|---|---|---|---|
| `statics` | `World::draw`: near or far mesh of **every** tile, far mesh of each `Massif`. No test of distance or view here | `const GpuMesh *` | some 600 to 800 [C, counted from `listTiles`] | `World::draw` | `hang`, `see`, `cast` |
| `glassy` | `World::draw`: `Tile::glass` of live tiles | same | live tiles only, within 150 to 230 m | `World::draw` | `see` for the panes |
| `fades` | `World::draw`: near and far mesh changing places | mesh, share, `rest` | none, or a few for .7 s | `World::draw` | main pass with a sample mask; `render` takes them out of the plain list |
| `insts` | `R.inst`, 80 calls in the code: props, trees, cars and their parts, weapons, boats, animals, stalls, rides. `R.folk`: the crowd (`Extras::show`) | `Inst`: mesh, mat4, tint, row in `defs`, `thin`, `casts`, moments | hundreds to a few thousand [G] | `Game::draw` | `sortInsts`, `pick` |
| `moving` | the first mesh by `Game::draw` through `MB b` (hero, police, riders, signals, birds, ships); `Garage::draw` adds people in cars, `Life::draw` its lots, `Fauna::draw` one | `const Mesh *`, corners in world places, built anew each picture | near people at most 88 and 26 police, 320 far ones, 28 animals | `Game::draw` | `brew` makes the one `GpuMesh dyn` of it |
| `defs`, `defN` | `R.defRow`, three callers: cars, bikes and boats, one in the player's code | 85 `vec4` a row: 84 nodes, then half size and height | at most 80 rows, then -1: not bent | `render` | texture `defTex`, `bend` in `VS_SCENE` |
| `lights` | `R.light`, 39 calls: windows and lanterns of tiles, headlights, sirens, fire, shots | `Light`: place, colour, reach, direction, cone | open; `gridLights` keeps 480 | `Game::draw` and `render` | `airLights` (15 best), `gridLights` (96 x 96 cells of 7 m, 16 each, 7 of them read at LOW) |
| `bulbs` | `R.lamp`: lamp posts within 210 m, and emitters of kind 6 at any distance | `vec3` | tens to hundreds [G] | `lampLights` | become `lights` (within 185 m) and `halos` inside `render` |
| `halos` | `R.halo`, 13 calls, and `lampLights` | `Halo`, 48 bytes | as many as lamps | `render`, last thing | instanced quads |
| `parts` | only `Fx::emitQuads`: contact shadows, marks, burnt ground, holes, then all else sorted from far to near | `PartV`, 36 bytes, six corners a quad, world places | at most 5,200 particles, 5,000 marks, 48 holes; seen up to 45 to 170 m | `emitQuads` | one `glDrawArrays`; 17 kinds told apart in the shader |
| `holes` | `Fx::holesIn` | two `vec4` a hole | 48 | `holesIn` | `uHole[96]` of the particle shader |
| `pud` | `Kit::puddles`, once at the start | place, radius, squeeze | 16 reach the shader | never | frame block, mirrors |
| `rip`, `ship` | `Fx::ripple`, `Fx::sim`; `Harbor::draw` | 8 `vec4` each | 8 rings, 4 ships | written over | frame block |
| `wood` | `Flora::sit`, once | 6 `vec4` | | never | cards of trees |
| `burntAt`, `burntK` | `Fires::show` | crowns that burn | 8 | `Fires::show` | families BASE and CUT, `depthCut` |
| `statVer` | `World::draw` | counts changes of the still city | | | kept shadow maps and roof |
| weather, hour | global `gEnv`, clock `gTime` | | | | `environment` |
| camera | `View` | eye, at, fov, roll, up, dof, focus, vhs, fade, sat | | | `render`. `live`, `keep`, `low` are read by game code, which turns them into `thin` |
| `focus`, `ground` | arguments: the player's place, height of the land below the eye | | | | shadow map 0; the wide maps in the hills |
| text | `front.paint`: `Ink`, `UI`, `Chart` (radar, map) | own corners, own programs and atlases | | their own `flush` | straight into `fb` at `pw` x `ph` |
| sky | nobody; `FS_SKY` makes it from the frame block | one triangle | | | |

`thin` (0 to 4 samples left out) and `casts` (into how many shadow maps) are members of `R` that a caller sets before `inst` and must put back [R].

**The frame block** `FrameU`, 1,264 bytes, binding 0 [R]:

| Entry | Written by |
|---|---|
| `pal[18]`, `sunT` (w: time), `sunC` (w: exposure), `sky`, `moon`, `envA`, `envB`, `fog`, `pud`, `rip`, `ship` | `environment()` from `gEnv`, `gTime`, `R.pud`, `R.rip`, `R.ship` |
| `grid` | `gridLights()` |
| `sh[4]`, `rainM`, `rainP` | `render` |

Game code writes no entry directly. [C] The phone can use the block as it is; new values go behind its end.

**Size of a whole picture** [M, flat colours, full distance]: street 593 calls and 440 thousand triangles, Times Square 506 and 400, chase 514 and 378, Mud Bowl 335 and 1,075.

## 2. The present picture at LOW, pass by pass
[R] LOW is `R.tier == 0`: maps of 1024, no mirror, no beams, no shine on dry asphalt, 5,000 drops. W x H is the scaled size. Last column, for the phone: **same**, **other** form, **no**.

| # | Pass | Target | Cleared | Programs | State | Reads | Phone |
|---|---|---|---|---|---|---|---|
| 0 | sending | textures `lDat`, `lIdx` (288 KB a picture), `defTex`; buffers `dyn`, `ivb`, `ubo`, `partVb` | | | | | same; `lIdx` goes if lamps come from a map seen from above |
| 1 | map 0, every picture | `smTex` layer 0, 1024², depth 16 | depth | `depth`, `depthCut` | LEQUAL, offset 1.6/2, depth clamp; WALL culled; GROUND and PANE never cast | leaves, signs, portraits (cut-outs); `defTex`, crowd | same, short |
| 1b | map 1, every picture | `keepTex` when due, then `glBlitFramebuffer` into layer 1, then moving things on top | the kept one | same | same | | other: the copy goes out of the tile and back |
| 1c | maps 2, 3 | layers 2, 3 | when due | same | still things only at LOW | | same, spread over pictures |
| 2 | roof | `roofTex` 512², depth 24 | wet, every 10 m | same, from above | | | same |
| 3 | mirror of puddles | `refl` | | | not at LOW | | no |
| 4 | walls' depth | `msFb`: 4 samples, RGBA16F and depth 32F | colour, depth | `depth` | offset 1/1, draw buffer none, culled | | no; try both ways |
| 5 | solid things, near to far | `msFb` | | `scene[]` in the order BASE, WALL, RICH, GROUND, CUT | WALL and GROUND culled, others two-sided. CUT: alpha to coverage, blend ONE/ZERO and alpha ZERO | `smTex`, lamps, all pattern textures, signs, portraits, crowd | other: short shaders, same draws |
| 6 | `fades`, then `thin` things | `msFb` | | the same five for each group | `GL_SAMPLE_MASK` | | same with four samples |
| 7 | sky | `msFb` | | `sky` | depth not written | noise | other: small picture |
| 8 | half depth | `zT`, half, R32F | no | `linz` | no depth test | `msDep`, sample 0 | **no**: it cuts the main pass in two |
| 9 | panes | `msFb`, taken up again | | `scene[FM_PANE]` | SRC_ALPHA over; alpha scaled down; depth not written | as 5 | same order, short |
| 10 | `parts` | `msFb` | | `part` | ONE, ONE_MINUS_SRC_ALPHA | `zT`; shadow maps; lamps in the corner shader | other, part 5 |
| 11 | rain | `msFb` | | `rainP`, drops from their number alone | as 10 | `roofTex`, lamps in the corner shader | same, simpler light |
| 12 | occlusion and blur, with the shafts of the sun | `aoT` RG16F, `aoB` RG8, half | no | `ao`, `blur` | | `zT` | no; contact shadows are in `parts`, corners per vertex |
| 13 | halos | `airT`, half, R11G11B10F | colour | `haloP` | ONE, ONE | `zT`, eight reads a corner | other: sprites in the main pass |
| 14 | four samples to one | `hdr` RGBA16F | no | `resolve` | | `msCol`, `airT`, `aoB` | no: the tile does it |
| 15 | reflections, when wet or near a river | `halfT` with smaller copies, `ssrT`, `refl`, `hdr` again | no | `half`, `ssr`, `ssrAvg`, `ssrMix` | last one DST_ALPHA, ONE_MINUS_SRC_ALPHA | `msCol`, `hdr`, `zT` | no: small picture of sky and town |
| 16 | exposure | `eyeT`, 1 x 1, kept | no | `meter` | blend by alpha over time | `hdr`, `zT` | other: a number from the processor |
| 17 | glow | `bloom[5]` | no | `down` x 5, `up` x 4 | ONE, ONE | `hdr` | no at LOW: sprites. STRONG: a small one |
| 18 | last pass | window, `pw` x `ph` | no | `post`: exposure, tone, glow, shafts, saturation, contrast, vignette, grain, fade; depth of field and tape look when wanted | | `hdr`, `bloom[0]`, `aoB`, `zT`, `msDep`, `eyeT` | other: a copy with stretch and fade |
| 19 | text | window | no | `ui`, `ink`, `plan` | SRC_ALPHA over, scissor for the radar | own atlases, `noise` | same, in one pass with 18 |

- [C] Least number of passes for the phone: shadow maps when due, main pass, window. The window has neither samples nor depth (`eglChooseConfig` asks for depth 0), so the city cannot be drawn into it directly.
- [R] No target is ever declared unwanted; only `Fresh` in `shared/bench.inc` does it, as a trial.
- [C] **Waste found:** near a river in dry weather pass 15 runs at LOW and finds nothing. `M_RIVER` writes its strength times `step(.5,float(hi))`, which is 0 at LOW, and the ground is only a mirror when wet or `hi`. `render` asks `river && !lite` and not the tier. It costs the old picture four targets and a set of smaller copies on every built-in graphics chip too.
- [C] At 1920 x 864 the targets of `resize` take about 110 MB, 80 of them the four samples. The new main pass needs about 7 MB for its colour; depth and samples stay in the tile if the driver plays along.

## 3. What of the buffers can be used unchanged
| Thing | Form [R] | With other shaders [C] |
|---|---|---|
| `GVtx`, 32 bytes, attributes 0 to 4 | place 3 float; normal 10-10-10-2; uv 2 float; colour 4 bytes; material, roughness, own light, parameter 4 bytes | unchanged. All go through `cook` or `brew`, so a smaller format later is a change in few places |
| `InstV`, 80 bytes, attributes 5 to 9, divisor 1 | three rows of the matrix; tint (w > 0 colours, w < 0 burnt, above 1 mud); row in `defs` + 1, two moments, share | unchanged. ES 3.1 has `glBindVertexBuffer`: one call a batch instead of five pointers |
| still things | the same shader with constants from `still()` in 5 to 9 | unchanged, or a program without them |
| `Chunk` | family, middle, half size, first and number of indices for 4 levels, ring | unchanged. Families are the unit of a draw |
| levels | parts under 6, 15 and 40 cm go; chosen by `px`, `crude`, `coarse` | unchanged; the phone wants its own `px` |
| `share()` | the far city in one pair of buffers, neighbours joined into one call | unchanged; 128 MB [M], goes with the far pictures |
| `wall`, `Veil` | big walls on the processor, a picture of 320 x 192 | unchanged |
| `caster` | simpler mesh for the shadow | unchanged |
| bent bodies | `bend`: nine texel reads a corner, folds for normals; `vB`, `vK` for the paint | `bend` in the corner shader unchanged, in the shadow too, else they part. The fold lines in the point shader can go |
| crowd | `folkTex` RGBA16I, 1024 wide, a layer a moment; address is `gl_VertexID` | works if the shader keeps `act()` and nobody renumbers the corners |
| trees | cards of `M_TREE` turned in `VS_SCENE` by `uEye`, `uTo`, `uReach`, `uWood`; pictures `port` | unchanged; the portraits hold normals, not colours, so light is needed |
| `dyn` | all people, sent whole each picture | unchanged at first; step 3 takes people out |
| textures | signs (`atlas`, sRGB, 291 MB [M]), `leaf`, `port`, `folkTex`, `words` | needed. `noise` also by `Ink`. `wear`, `wave`, `cloth` go when patterns are baked |

[C] **The hard part is the materials, not the buffers.** 37 values of `Mat`, each with a parameter of its own meaning, are described nowhere but in `FS_SCENE`. A house front is one quad of `M_FACADE` or `M_CURTAIN`: without its code there are no windows. Shop interiors, screens, water, bed of the lake, cloth, skin and faces are the same. Each needs a short twin or a baked pattern. A list of all 37 with "baked, short, dropped to plain colour" should be the first page of the design.

## 4. Where a second renderer is connected
[C] One switch, say `R.phone`, set by `Window::run` on Android, by an option and by a word of the speed test. It is asked in:

| Place | What changes |
|---|---|
| `Renderer::init` | which programs and textures are made. Both paths need `depth`, `depthCut`, `ui` |
| `Renderer::resize` | which targets are made. `W` and `H` must be set in both. It returns early when the size is the same, so a change of path must reset `W` |
| `Renderer::choose` | the levels, and that nothing is compiled while playing; today it makes six programs anew between LOW and MEDIUM |
| `Renderer::render` | common part, then one of two pictures, then common end |
| `Game::warm` | nothing if it goes through `render`; what the new path keeps from picture to picture must be reset there like `cs`, `roofAt`, `lastEye` |
| governor, OPTIONS, speed test | meaning of `scale` and `lite`; names; `omit` |

Proposed cut of `render`, without moving a line of game code:
```
Shot s = prepare(v, focus, ground);   // matrices, environment, lampLights, airLights, gridLights, sortInsts, choice of maps,
                                      // dyn.flow, rainM, hang, pick, sending of iv, defs, fr, parts; near-to-far list
shadows(s);                           // passes 1 and 2
phone ? drawPhone(s, v, fb, w, h) : drawPc(s, v, fb, w, h);
finish();                             // halos.clear(), clockStop()
```
- **Common:** `see`, `play`, `pick`, `cast`, `still`, `solidSides`, `level`, `burnt`, `trees`, `Veil`, `Cull`, `cook`, `brew`, `GpuMesh`, `inst`, `light`, `halo`, `defRow`.
- **Replaced:** passes 3 to 18 with their programs. **Untouched:** all game code, `front.paint`, `Ink`, `UI`, `Chart`.
- [C] No class of its own: the lists are members of `R`, and game code names `R.` on about 300 lines. Shaders and `drawPhone` can still live in a file of their own, included after `struct Renderer`, as `bench_looks.inc` is.
- [C] First step without risk: only the cut into four functions, pictures of the PC the same to the last point.

### GL called outside section 2 [R]
| Where | When | What |
|---|---|---|
| `Atlas::finish`, `UI` letters, `Atlas::words` | start | sign pages (with `glFinish` a page), letters, words |
| `Flora::sit` | start | own frame buffers with four samples, `glBlitFramebuffer`, 9 layers of `port`; sets depth, blend, cull and clear colour |
| `GpuMesh::upload` in cars, props, weapons, animals, boats, stalls, rides | start, some at first sight | buffers |
| `World::stream` with `commit`, `feed`, `free` | in play, before the picture | tiles, 1.5 MB a picture at most |
| `World::init` with `GpuMesh::share` | start | the far city |
| `Extras::make`, `Extras::upload` | **in the middle of `Game::draw`**, first time near the fair | crowd texture in slices, buffers |
| `UI::flush`, `Ink::flush`, `Chart::render` | each picture | bind `fb`, blend on and off, draw |
| `Ink::init`, `Ink::bake`, `Chart::init`, `Chart` route | start; the route when it changes | atlas, buffers |
| `Game::judge` | first start | `glFinish` |
| `Window` of each system | loading | frame buffer 0 |
| `shared/bench.inc`, `bench_looks.inc` | speed test | swaps programs, textures, formats, even `glBindFramebuffer` itself |

[C] None of these needs to change. `Chart` uses `glMultiDrawArrays`, which `es.cpp` turns into one call a piece: calls of the radar on the phone that no count of the renderer shows.

`android/es.cpp` lies under all of it and rewrites shader texts [R]: every shader gets `highp` as its default, so 16 bit numbers must be written as `mediump` at each variable. It finds places by their text; see trap 5.

## 5. The target design and what it lacks
One main pass, samples and depth stay in the tile, colours finished in the material shader.

| Effect | Needs today | Cheap form |
|---|---|---|
| soft smoke, billows | `behind()` reads `zT` | fade by height over the ground (`vP.y`, partly there) and close to the eye. This phone lists `GL_ARM_shader_framebuffer_fetch_depth_stencil`, which gives the depth in the tile [M: list of extensions]; how it goes with four samples must be looked up. Others: only the fade |
| bullet holes | `stands()` and `behind()` search the wall in the depth, because the drawn wall has a relief that the solid one lacks | quad on the known place and normal (`Hole::p`, `n`), with polygon offset. Holes on reliefs may float or sink by centimetres; the depth in the tile repairs that where it exists |
| marks, burnt ground, foam, contact shadows | nothing but the lift `len * .0006` | same; draw after solid things, before panes; short shader each, since they cover many points |
| halos | `zT` | sprite in the main pass, tested against the depth as a whole: moved towards the eye by about half a metre, as `far` in `VS_HALO` does. Half hidden lamps show half a halo, which is fine |
| glow of signs, windows, fire | `bloom` | wider sprite at signs and lamps; own light rolls off to white in the tone curve |
| haze | nothing; computed at each point | per corner, or per point with the colour from the sky picture |
| beams, shafts of sun | `zT` | beams are off at LOW already; shafts: a sprite round the sun, hidden by one ray of the processor (`World::ray`) |
| wet ground, puddles, water | alpha of the target, then `ssr` | small picture of sky and town, stretched downwards; lamps as long sprites mirrored at the ground, tested against depth |
| glass and paint | `envAt`, computed per point | the same small picture; sharp fronts lost |
| shade in corners | `ao` | per corner in `cook`, or from the known distance to walls that `M_SIDEWALK` and `M_FACADE` carry; contact shadows stay |
| exposure | `eyeT` from `hdr` | from hour and weather (`sunC.w` has it), eased on the processor; a ray upwards for "under a roof" |
| depth of field | `zT`, `msDep` | camera of replay, title, scenes and after death only. A slightly blurred last copy, or none |
| tape look, fade, vignette | `post` | in the last copy; the picture is there |
| sharpening, grain | `post` | sharpening is off at LOW already |
| meshes changing places, thin things | sample mask | works with samples that stay in the tile [G, to be tried]; else points left out by a pattern |
| leaves, signs, fences | alpha to coverage | same; with one sample `discard` |

[C] **The largest change after the materials:** what leaves the material shader is a finished colour, not light. Panes, smoke, haze over smoke and additive sprites are then blended in screen colours. Values above 1 are gone, so bright things behind smoke and glass look flatter, and additive light must be weaker. Every kind of `parts` has to be looked at again by day and night.
[C] `glClear` once, `glInvalidateFramebuffer` for depth at the end, nothing bound in between.

## 6. Traps
**Order and housekeeping** [R]
1. `lights.clear()`, `bulbs.clear()` (in `lampLights`), `halos.clear()` at the very end, `defN = 0`: all inside `render`.
2. `environment` before `airLights` and `gridLights` (both use `envB.y`). `airLights` before `gridLights`, which dims `lights` in place. Shadow maps chosen before `dyn.flow` (rings in `brew`). `sortInsts` before `pick`. Every `pick` before `iv` is sent.
3. `see` writes the member `runs`; the next `see` wipes it. Always `see`, then `play`. `see(view, {}, ...)` is used on purpose to empty it.
4. `cast` also calls `see`.

**Shaders** [R]
5. `es.cpp` looks for exact texts: `gl_Position=uVP*w;` in depth shaders to replace the depth clamp, `vec3 Ng=normalize(` for the mirror. This phone has neither depth clamp nor clip distances in its list [M]. A new depth shader without that text loses shadows of things nearer to the sun.
6. `makeProg` gives samplers their unit by **name** from a table. A new name not in it reads unit 0, the noise.
7. `opaque` turns on alpha to coverage only when it is handed the array `scene` itself (`pr == scene`). With another array leaves become solid cards.
8. Paint and signs (`M_PAINT`, `M_SIGN`) win over their surface by 5e-7 of the depth. With 24 bits that is some four steps, with 16 none. [C] Near .16 and far 9,600: 24 bits are the least; a step is about 9 cm at 500 m and 1.5 m at 2 km.
9. `VS_SCENE` turns colours to linear light and darkens the bright ones; `m == 33` (earth) is left out. The atlas is sRGB. Tone at the end needs the same.

**State that leaks** [R]
10. Units TU_A to TU_E are shared: TU_E is roof, then occlusion; TU_C colour, then depth of the samples; TU_D glow, reflections, air. TU_REFL holds the noise when there is no mirror. `Ink` needs `noise` in TU_NOISE and does not bind it.
11. Attributes 5 to 9 without an array keep the last constants: call `still()` first.
12. CUT leaves blending on with ONE/ZERO only to force alpha to 0. Alpha of the target is a message to pass 15, not cover.
13. Front faces are turned for the mirror and put back only by the next `solidSides`. The clear colour of the air pass is the one of the main pass.

**Game code that asks the renderer** [R]
14. `Life::draw` and `Fauna::draw` read `R.W / R.H`, `Fx::holesIn` reads `R.H`, `Hud::live` reads `nearZ` and `farZ`, the replay camera reads `R.sun`.
15. `R.q().near`, `.crowd`, `.wood` and `R.tier` are read in some 20 places outside: number of people, shapes, trees, flames. A level WEAK needs a row in `QUALITY` and must not be `tier < 0` (tables of three in `Fx` and `Front`).
16. `Extras` builds other bodies when `tier` passes 0: a change of level in play starts that anew.

**Quality and speed** [R]
17. Two governors. `Renderer::pace` still runs on Android with `budget = 1e9`. Where a chip has a timer (this phone has none in its list) it raises `R.scale` to 1 on the title page, where `Governor` does not step.
18. `resize` throws all targets away and makes them anew at each step of the governor, in play. Better: one size, smaller viewport.
19. `judge` may choose MEDIUM on a phone whose title takes under 5 ms, when nobody has chosen. With a quicker renderer that will happen.
20. `warm` finishes programs by drawing one thing of each family. A new program or state it does not touch is finished in play.

**Drawn twice** [R]
21. Walls (depth, then colour); both meshes of a pair in `fades`; trees while model and card change places; moving people near by in map 0, map 1 and the picture; map 1 each picture by copy and again.

**Only in one path** [R]
22. LOW leaves out: mirrored puddles, beams, dry shine, eight soft reads, waves that stand up, mirror of the screen in rivers. `lite` is a fifth state besides the levels: coarser meshes, no reflections near rivers. `MIRROR` programs (`low[]`) are compiled at LOW and never used.

## 7. Not looked at
How `FS_SCENE` treats each material; the count of `insts`, `lights`, `halos` in real places (the lab can print them); how drivers other than this one treat samples in the tile; the window code of Windows and macOS beyond their GL calls.
