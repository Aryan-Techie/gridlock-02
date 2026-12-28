# All materials of the game, and how each can be baked for the phone

Study of 28 December 2026 for step 2, part 2 of `docs/PHONE.md`. Nothing was built, drawn or timed for it.
How sure a line is: **[R]** read in the code, **[C]** computed from what was read, **[E]** estimated, **[G]** guess.

## 1. The answer in short
1. There are 37 materials (`enum Mat`). 23 become *a tile that repeats, times the colour of the corners*. 5 need pages of their own (fronts, curtain walls, panes with a room, shops, faces). 3 are pictures already and only need packing (signs, leaves, trees from afar). 2 need nothing but the corner colour (plain, glow). 4 stay computed (river, fountain, clear panes, screens; the screens outside the main pass). [E]
2. All branches of the big shader that only describe a surface end in the same few variables (`alb rough metal spec clear bh bk lean ao N`) just before the line `// ---- lighting`. So the game's own shader can bake: a variant `#define BAKE` that stops there and writes colour and relief. [R] Only shop, screen, river, fountain, pane, `M_WINDOW` and the glass of fronts leave with light already in them. [R]
3. 178 small pictures are enough: **24 MB packed as ASTC 6x6, 27 to 54 MB as ETC2**, 6 MB for the weakest level; relief as a second set 3.4 MB more. [C from the list in 6] Today textures take 498 MB, signs alone 291. [measured, other report]
4. Bake at **build time**, in the lab, not on the phone. Then no phone ever compiles the old shaders, the look is the same everywhere, and every tile can be looked at before it ships. [reasons in 5]
5. House fronts: one layer is two bays by two floors of one style. `windows()` cuts a front into base, middle and crown instead of the shader doing it. What stands in a window, and whether it is lit, comes from a hash of the window's number and a second small picture. [E: 3 reads a point with the shadow]
6. Every tile is stored so that its mean is one: corner colour times one. Then the far city, the weakest level and a missing tile all have the right colour without any texture. The small copies of a tile fade to the mean by themselves, which is the best remedy against shimmer. [E]

## 2. How a surface says today what it is [R]
- `S(colour, M_, rough, emis, param)` gives a `Finish`; `MB::vert` writes it into `Vtx`: `c[0..2]` colour, `c[3]` 255 or 0 (0: the instance brings the colour), `m[0]` material, `m[1]` rough, `m[2]` glow, `m[3]` parameter.
- `MB::quad`, `box`, `slab` lay uv **in metres** along the edges; `quadUV` gives its own. So a tile needs no new uv on nearly all things: uv divided by the size of the tile, which the vertex shader can do.
- The ground ignores uv and uses the place in the world (`vP.xz`). That also works for a tile, again in the vertex shader. uv of asphalt is free except on the mountain road.
- Some materials carry **data instead of colour**: `M_FACADE` (style and bays, width of a bay, top floor, `compose()`), `M_LAND` (leaves, rock, mud, brightness in the colour; distance to gravel and track in uv), `M_CLOTH` (fabric, part, girth), `M_FUR`, the head of `M_SKIN`, `M_TREE`, `M_SIGN` (whole part of u is the page).
- Free today: the parameter of `M_BRICK`, `M_ASPHALT` (below .9), `M_PAVER`, `M_ROOF` (below .5), `M_RUBBER`, `M_GRIP`, `M_GLOW`. It can carry the number of a variant.
- Families (`famOf`): GROUND asphalt, paint, pavement, pavers. WALL brick, stone, window, front, curtain wall. RICH shop, fountain, river, screen, grass, rock, land, earth. CUT signs, leaves, fences, trees. PANE panes. BASE all others.

## 3. The big table
Points per metre on the phone: at 864 lines and the usual view (`fov` 1.0, 57 degrees [R]) a metre at distance d covers 790/d points [C]: 200 at 4 m, 79 at 10 m, 20 at 40 m. So 128 to 200 points a metre are enough for the ground, 80 for fronts, 40 for what is never nearer than 20 m.
"Uses" is how often the name stands in the code, not how much of the picture it covers.
"Soft" is the one large soft picture that all tiles share (section 4).

| Material (uses) | What it shows | What varies, and where it repeats today [R] | Baked as; size of the tile | Second picture; what goes into the corners | Lost, and how variety stays |
|---|---|---|---|---|---|
| **GROUND** | | | | | |
| `M_ASPHALT` (43) | roads, yards | world place. Noise at 73, 22, 4.3 and 1.5 m, `uWear` at 12 m; lanes, wheel tracks, oil, seams, trenches, covers, kerb dirt from the street grid worked out at every point; age by block; wet; from the air painted traffic | tile, 3 kinds: lane with tracks, old and cracked, plain yard. 7 x 7 m, 1024 | relief small, only wet and close by; shine in A. Corners: age of the block, dark kerb strip (a cut 1.2 m from the kerb) | exact place of trenches and covers: put them as marks on the ground. Needs uv along and across the lane from the builder. Traffic from the air: a strip that slides, read only above 18 m |
| `M_PAINT` (40) | lines, arrows, zebra | as asphalt, plus wear off the tops of the stones; pulled forward in the vertex shader | the asphalt tile again: its A (height of stones) says where paint is gone | nothing | hardly anything. No tile of its own |
| `M_SIDEWALK` (39) | flags of 1.52 m, joints, gum, cracks | world place. Flag by hash; noise at 14, 3.2, .8 m; dirt along houses if the parameter is above .5 (uv.y = way to the wall) | tile, 2 kinds. 4 x 4 flags = 6.08 m, 1024 | relief of joints. Corners: dirt at the wall (a cut 1.3 m from it) | the single new flag here and there: into kind B. Soft and block colour |
| `M_PAVER` (28) | six-sided pavers of .32 m | world place; stone by hash; noise at 17, 3.7, .7 m | tile. 10 by 6 rows = 3.20 x 3.33 m, 512 | relief of joints | little |
| **WALL** | | | | | |
| `M_BRICK` (61) | walls without windows; also what a front falls back to | uv. Brick .215 x .075 m; noise at 8 to 11 m, soot 3 x 29 m; patches 6.4 x 4.6 m, walled-up openings | tile, 2 kinds (clean; patched and sooty). 24 x 68 bricks = 5.16 x 5.10 m, 1024 | relief: worth it close by only. Corners: dark at foot and parapet | large patches repeat every 5 m: Soft, and kind by house (parameter is free) |
| `M_STONE` (342) | cut stone, concrete, granite, kerbs, ledges, trims | uv. Block .9 x .45 to 2.4 x 1.0 m by parameter; 209 of 312 written uses are 1; noise 7.7 m | tile, 3 kinds: large blocks 4.8 x 4 m, small blocks 3.6 x 3.6 m, smooth concrete 2.4 m; 512 | relief of joints. Shine in A | steps between block sizes: snapped to two. Small things (kerb, cap, sill) take the smooth one |
| `M_WINDOW` (27) | a real pane set in a frame, room behind | uv in cells of 3.1 x 3.3 m, light by hash and hour, mirror | the window picture of section 7, no front | corners: how dark it is under the lintel | parallax of the room; the man at the window becomes one of the pictures |
| `M_FACADE` (30) | a whole wall of windows on one quad: 8 styles | uv in bays of 1.0 to 5 m and floors of 3.4 m; bytes of `compose`; hash per window; hour (`uHomes`, `uOffice`); noise 3 to 20 m; sun in the reveals | **page of its own**: a layer is 2 bays x 2 floors, stretched to the bay; 512 (80 points a metre). About 44 layers | A: how much of the wall's colour it takes. Corners: wall colour, brighter upwards, soot | moving shade in the reveals, sashes one by one, bent glass. Variety: colour, kind, light, contents, crown, relief of real geometry (`relief()` stays) |
| `M_CURTAIN` (33) | glass towers, mullions 1.6 m, floors 3.9 m | uv, 6 tints by parameter, light by floor and room of 3 panes, mirror | **page**: 3 kinds of 4.8 x 3.9 m, 256 to 512; the tint goes into the corners | mostly the small mirror picture (part 4 of step 2) | depth of rooms; panes that lean each its own way: from Soft |
| **RICH** | | | | | |
| `M_SHOPWIN` (10) | 14 trades behind shop glass, a room 25.2 m wide with counter and goods | uv; 14 trades by uv, 4 variants for some; sun beam; mirror. The dearest branch by length | **page**: 22 rooms, each two pictures, back wall and what stands before it (A cut). 6.3 x 3.15 m, 512 x 256 | glow of lamps in A of the back wall | true perspective of side walls and ceiling. The shift between the two pictures keeps the depth |
| `M_SCREEN` (7) | 16 moving programmes | uv, time, shape of the screen; dots 5.5 cm | **stay computed, but not in the main pass**: a page of 8 small pictures for the 8 nearest screens, two of them drawn anew each picture | dots close by: small tile | sharpness close by (256 points a screen) |
| `M_WATER` (16) | fountain, pool | place, time, `uPud` | computed, short: two reads of a wave tile; floor tiles 2.6 m, 256 | nothing | the net of light: a tile that slides, two layers |
| `M_RIVER` (9) | river, harbour, lake | step 6 of the plan | computed, own shader | - | not judged here |
| `M_GRASS` (27) | lawn | place. Two turned reads of `uLeaf` 10, noise 48 to 1.4 m, bare earth, fallen leaves | tile, 2 kinds (green, worn). 4 m, 1024 | none. Corners: tone | litter by hash: into kind B. Soft carries dry patches |
| `M_ROCK` (18) | boulder (parameter > .5), cliffs | place from three sides, 6 to 12 reads | tile, 1 kind. 6 m, 1024, laid from the side the face looks to (chosen in the vertex shader) | relief is worth it here. Corners: moss on top | seams where faces turn; beds that run through a cliff |
| `M_EARTH` (6) | earth, sand, gravel, Mud Bowl | place; share of stones by parameter; ruts by roughness | tile, 3 kinds: earth, gravel, mud with ruts. 4, 4 and 9.2 m, 1024 | relief for mud. Shine in A for wet mud | the exact share of stones: blend of two kinds |
| `M_LAND` (6) | the hills: grass, leaves, rock, gravel, shore; from afar the roof of the wood | four weights in the colour, two distances in uv; up to 20 reads | no tile of its own: blend of **two** of grass, leaves, rock, earth, gravel, mud by the weights in the corners. Roof of the wood: its 80 m picture stays | corners as today | soft edges get simpler: height in A of the tiles decides who wins, so edges stay broken |
| **CUT** | | | | | |
| `M_SIGN` (50) | signs, posters, flags, text | page and place by uv | stays a page, but packed (section 8) | glow byte as today | nothing by day |
| `M_LEAF` (27) | twigs, hedges, plants | `uLeaf` 0 to 9, tint from the corners | stays, packed | shade from inside the crown is in the corners already | nothing |
| `M_FENCE` (6) | chain link, 8.5 cm | uv, computed | tile 1.36 m, 256, cut by A | none | nothing. Its small copies must keep their cover |
| `M_TREE` (5) | portrait of a tree | 9 layers `uPort`, blend of two | stays, packed | normals are in it | nothing |
| **PANE** `M_PANE` (19) | clear glass | mirror and highlight only | stays computed: one read of the mirror picture | - | - |
| **BASE** | | | | | |
| `M_PLAIN` (524) | everything smooth | colour only | **no tile**. Corner colour | - | nothing |
| `M_METAL` (690) | steel, paint on steel | uv: streaks 1.4 x .33 m; rust 2.7 m by (1 - parameter) | tile, 2 kinds: painted with rust in A, bare and brushed. 2.8 m, 512 | shine: 1 number from the corner | rust where today none is; small parts take no tile |
| `M_WOOD` (119) | 7 cuts by parameter: planks, staves, one piece, deck, pole, birch, bark | uv; boards .14 m; grain | tile, 5 kinds (staves = planks turned, pole = piece turned; the builder turns uv). 1.12 to 2.4 m, 512 | relief for bark and deck | every board its own: 8 boards a tile |
| `M_PLY` (21) | plywood, ramps | uv, sheet 1.22 m | tile 2.44 m, 512 | shine in A | scratches repeat |
| `M_ROOF` (42) | roofs, tarred felt, copper | uv; strips .95 x 7.3 m, patches 3.7 x 2.9 m, ponds 24 m | tile 7.6 m (8 strips), 512 | none. Ponds from Soft | patches repeat; seen from above only |
| `M_CORRUGATE` (29) | shutters, sheds | uv, wave .09 m | tile 1.44 m (16 waves), 256 | relief is its whole look: shade baked from above | sun from the side |
| `M_RUBBER` (45), `M_GRIP` (5) | tyres, grip tape | fine noise .5 and .11 m | one shared tile of grain, 1 m, 256, or none | - | nothing on a phone |
| `M_CLOTH` (173) | clothes (12 fabrics, 8 parts), hair, awnings | uv round and along the body; folds from `uCloth`; girth and squeeze by bytes; noise .15 to .7 m; burnt | tile by part and fabric: shirt, trousers, sleeve, skirt in 3 stuffs = 12, once round the body, 256. Awnings: 1 weave tile. Hair: 1 | folds only as baked shade. Corners: tint of the person | folds that move with the arm, stitching close by |
| `M_SKIN` (19) | skin; the head carries a face (`visage`) | colour; face from 7 bits, a seed, talking, blinking | skin: corner colour. **Faces: a page**, 64 heads of 128, each with eyes shut and mouth open | shine from the corner | not every passer-by is unique; main persons get 256 of their own |
| `M_FUR` (30) | coats of animals, eyes | uv round and along; 12 patterns; white by a threshold | tile, 8 kinds, once round the body, 256; A holds the noise for the white | none | nothing much |
| `M_CARPAINT` (84) | lacquer, dents, dust | instance colour; place on the undamaged body; flakes; folds where bent | corner colour times one *dirt* tile (A: streaks, mud) 2 m, 256; a *crumple* tile where bent | mirror picture is the look | flakes; folds sharp to the point |
| `M_LENS` (3) | lamp glass with prisms | place on body, .85 cm | prism tile .14 m, 128, or none | - | nothing beyond 3 m |
| `M_HULL` (3) | ship's plates, rust, water line | uv; plates 9 x 2.3 m, scuppers 6.7 m; height above water | tile 18 x 9.2 m, 512; weed line by height in the corners | none | rust runs repeat |
| `M_GLOW` (127) | neon, bulbs, brake lights | colour times glow byte | **no tile** | - | nothing |

## 4. What repeats, and how the city keeps its variety
1. **Corners.** Colour of the house, age of the block, dirt at foot and kerb, moss, dark under ledges. Costs no read. The colour already varies per house and thing today. [R]
2. **Two or three kinds** of the tiles that cover most of the picture: asphalt 3, flags 2, brick 2, grass 2. The kind comes from the block or the house, not from a hash at every point.
3. **Soft**: one picture of 256 points, packed, two channels. Read once with about 47 m (brightness, .8 to 1.2) and, only on LOW and STRONG, once with 31 m turned (hue, warm to cold). It replaces the 6 to 12 reads of `uNoise` at 14 to 73 m. On walls it can be read in the vertex shader. [E]
4. **Marks on the ground**: covers, patches, cracks, cellar doors, tree pits as quads of the mark system. The place of today's ones can be worked out by the same formula when a tile of the city is built.
5. Two tiles never lie at the same scale: 7.0, 6.08, 5.16, 4.8 m. So their repeats do not fall together.

## 5. How the tiles are made
**The shader part.** `FS_SCENE` with `#define BAKE`: same branches, then instead of light: picture 1 = `alb` divided by the corner colour's mean, picture 2 = slope from `bh*bk` and `lean`, shine from `rough`. Drawn on one flat quad with uv or `vP` in metres, four times too large and then averaged down in linear light. [E]
Three things have to be changed for baking, all small: [R that they are there, E that this is enough]
- **Repeat.** The noise is read at many scales that do not fit a tile (.0137 .021 .045 .07 .13 .23 .31 .67 1.3 a metre, one of them turned by .8/.6). `uNoise` repeats at every whole unit. So a scale k is replaced by the nearest one for which k times the tile's size is whole: `floor(k*T+.5)/T`. Scales below 1/T become a constant and move into Soft. The turned ones are not turned in the bake.
- **Hash per brick, flag, board.** The number goes through `mod(id, bricks per tile)` first. Rows that are shifted by half need an even number of rows.
- **Things that depend on hour, wetness, place in the city or the eye** get a fixed value: dry, day, middle of a lane, seen from straight ahead.
Relief is judged in the bake by the sun from above and the left at half strength, plus the hollows (`ao`), and goes into the colour. The second picture is only for STRONG and for rock, mud, joints close by.

| Where | For | Against |
|---|---|---|
| **At build time**, in the lab (software GL, already used by the suite) | best packing (slow search is fine); every tile looked at once; the phone neither compiles the old shaders (34 programs took 8.8 to 11 s, measured) nor draws nor packs; same look on every chip | the APK grows by about 24 MB with ASTC [C]; ETC2 for old phones has to come from somewhere (below); the build needs a baking step that runs again when a shader text changes |
| At the first start | small APK; exactly the format the phone wants | the old shaders must run on every phone, with their spilling and with each driver's faults; 56 million points with small copies [C], some seconds to draw and pack [G]; a failure shows at the worst moment; storage 24 to 54 MB anyway |
| At every start | nothing to store | the same cost every time; breaks the aim of 6 s for loading |

**Proposal.** Build time. The result is *not* committed (24 MB at every change), but made by the Android run on GitHub before the APK is put together, kept under a checksum of the shader text, noise and tile list. A small sheet of all tiles goes to the branch `pictures`, to be looked at. Time there: the lab draws a whole picture of the game in 5 to 15 s [R]; the tiles are about 45 such pictures' worth of points without light and shadows, so minutes, not hours [G].
**ETC2 for phones without ASTC.** Every chip with OpenGL ES 3.2 that matters here has ASTC [G; the owner's phone offers it, R]. For the few others: unpack the ASTC blocks on the processor at the first start and pack them again as ETC2, then keep that file. No second set in the APK. If our encoder writes only few kinds of ASTC blocks, its decoder is short too.

**The encoder of our own.**
- `shared/bench_looks.inc` already holds a beginning: grey ETC2 blocks with a search over the eight tables, and ASTC blocks of one colour only. [R] Neither is enough for tiles.
- ASTC 6x6 is needed with: one partition, two end colours, a grid of weights of 6x6 or 4x4, with and without A on a plane of its own. That is one or two block kinds. About 300 to 500 lines with range coding and a decoder to check itself. [G]
- ETC2: the two old modes, the smooth one, and A as EAC. Colour in ETC2 changes only twice in a block of 4x4, so three free values in RGB go wrong. Hence: *RGB is always a real colour, only A may hold something else.* This rule also suits ASTC. [known of the formats]
- Limit in the suite: mean error per tile, and that the mean of a tile stays at one within 1 %.
- Colour is stored as sRGB (`GL_COMPRESSED_SRGB8_ALPHA8_ASTC_6x6_KHR`), slopes and masks not. Sizes: 6x6 for all; 5x5 or 4x4 only where letters or thin twigs suffer.

## 6. List of tiles and what they weigh [C: all with small copies; the counts are E]
| Array | Layers | Points | ASTC 6x6 | ETC2 RGB / with A | What is in it |
|---|---|---|---|---|---|
| Ground and brick | 14 | 1024 | 8.4 MB | 9.3 / 18.7 | asphalt 3, flags 2, brick 2, grass 2, earth, gravel, mud, leaves, rock |
| Things, large | 14 | 512 | 2.1 | 2.3 / 4.7 | pavers, stone 3, metal 2, wood 5, plywood, roof, hull |
| Things, small | 31 | 256 | 1.2 | 1.3 / 2.6 | shutters, fence, grain, weave, hair, dirt, crumple, prisms, pool floor, net of light, LED dots; clothes 12; coats 8 |
| Fronts | 47 | 512 | 7.1 | 7.8 / 15.7 | middle floors 28, bases 6, crowns 6, with narrow windows 4, curtain walls 3 |
| What is in a window | 24 | 128 | .2 | .3 / .5 | curtains 6, shades 4, blinds 4, offices 4, rooms 4, television, somebody |
| Shops | 44 | 512 x 256 | 3.3 | 3.7 / 7.3 | 22 rooms, back and front |
| Faces | 3 | 1024 | 1.8 | 2.0 / 4.0 | 64 heads: at rest, mouth open, eyes shut |
| Soft | 1 | 256 | .04 | .04 / .08 | brightness and hue |
| **Sum** | **178** | | **24.2 MB** | **26.8 / 53.5** | unpacked it would be 214 MB |
| Relief, second set | 20 | 512 and 256 | 3.4 (5x5) | 5.2 (EAC RG) | ground, brick, stone, bark, deck |
| WEAK: one size smaller | 178 | | 6.2 | 6.8 / 13.7 | |
Kept from today, but packed: leaves 10 layers 3.3 MB (4x4; today 16), trees from afar 9 layers 7.7 to 12 MB (5x5, 4x4; today 48), signs 31 to 44 MB (6x6, 5x5; today 291 measured), waves 2.7.
With all of it textures would be about 75 to 90 MB instead of 498, without shadow maps and the targets of the picture. [C from E]
All arrays that stand for solid things can be bound once for the whole picture: at most five units for all materials. One shader reads `texture(array, vec3(uv*scale, layer))`; layer and scale come from a table of 37 lines in the vertex shader, chosen by material, parameter and variant. That makes most of today's branches disappear. [E]

## 7. House fronts, and their windows at night
**Today** one quad per front; at every point the shader finds bay and floor, reads the bytes of `compose()`, draws sill, lintel, frame, sashes, curtain, room, mirror and the shade of each. [R] It is the longest path of `P_WALL`; walls were 15.1 of 79 ms in the street (measured).
**Proposed**
1. `windows()` cuts the front where the shader does it today: base (0 to 3 floors), middle, crown (0 to 2 floors). At most three quads instead of one. Belts and corner stones become narrow quads or part of `relief()`, which already stands out of the lower floors.
2. uv is in bays and floors, not in metres: one bay = .5 of the tile, one floor = .5. The tile repeats in both directions by itself (`GL_REPEAT`), so no `fract`, no slopes to be told, no line at the edge.
3. The corner carries: wall colour, layer of the front, layer for narrow bays (every third), kind of house (home or office), seed of the house. All of it fits into the bytes that `M_FACADE` uses today. [E]
4. RGB of a layer is wall, trim and frames in the light of a dull day. A says how much of the wall's colour a point takes: wall 1, trim and frame 0. So one layer serves red, brown and yellow houses, and the limestone stays limestone.
5. Glass is not in A. Its rectangle is known per layer (table `WR` today: half width, sill, head), so the shader asks "am I inside" with the softened step it has already (`inside`), and beyond some 60 m takes the mean share. That keeps edges sharp and avoids the bright or dark line round windows which a mask between three meanings would make. **This is the place where the forbidden outlines could come back.**
6. Inside the glass: `id = floor(uv*2)`, one hash of id and seed. From it: which of the 24 contents, lit or not (compared with `uHomes` or `uOffice`, as today), how strong (`watt`), which colour (`bulb`). One read of the contents. Lit: picture times lamp colour. Dark: picture times light of the day, plus the mirror picture by angle.
7. From afar (bay below about 4 points): no single windows, but the mean of all: share lit times mean lamp colour. Today's code blends to groups of 2, 4, 8 windows on the way (`cs`, `lv`); this trick is cheap and must be kept, or the lights of the skyline flicker.
Count per point: front 1 read, contents 1 (only in glass), shadow 1, mirror 1 (only in dark glass, near). [E] Cycles: not known, malioc has to say.
**Curtain walls**: the same with a tile of mullions, tint from the corner, lit by rooms of three panes. By day they are nearly only mirror.
**`M_WINDOW`** (real panes in modelled frames): step 6 without a front, cells of 3.1 x 3.3 m as today.
**Shops**: two reads with uv shifted by how slanted one looks, times the depth of the picture (.4 m goods, 2.5 m counter, 6 m back wall): this gives the depth without a room being computed. A of the back picture is what glows. Trade and variant are known from uv (25.2 m a room), so the vertex shader can choose the layers if a pane does not cross two rooms. [R that uv says it, E the rest]
**Lost**: rooms with side walls that move, single blinds in the sun, reveals that show the hour. The baked reveal is lit from above and the left; where the sun stands on the other side it is wrong but not disturbing. [G]

## 8. Signs and text
- All print is in `uAtlas`: pages of 2048 x 2048, unpacked, with six sizes, 21.3 MB each [C]; 291 MB measured, so 13 pages. The page is the whole part of u. This scheme can stay as it is; a sign is a tile that does not repeat. [R]
- Packed 6x6: 31 MB, 5x5: 44, 4x4: 69 for all pages. [C] Thin letters are the hard case. So sort by content: posters and painted walls 6x6, small print 4x4, and only as large as they are ever seen.
- The pages are painted at the start by the game's own painter. If the painting needs no phone (it must not depend on saves or chance) they can be baked and packed at build time like the tiles, and the painting falls out of loading. To be checked: whether any page depends on the start. [not read]
- Letters of the screens (`uWords`) and of the HUD (`uFont`) are tables of their own and stay.
- A sign in the short shader is: one read, corner colour, glow byte. Its back stays plain metal.

## 9. What the shader reads already today, and what can stay
| Texture | What it is [R] | On the phone |
|---|---|---|
| `uNoise` 512, 16 bits x 4 | broad noise, grain, cracks; read up to 12 times a point | leaves the main shader. Stays for baking and the HUD (`Ink`), 8 bits and 256 points are enough there [G]. Soft takes its place |
| `uWear` 2048, 21 MB | cracks, tar, crazing, drips; 12 m | goes into asphalt and flags, then away |
| `uCloth` 256 x 8 | slope and hollows of folds, 4 parts | goes into the 12 clothes tiles, then away |
| `uLeaf` 512 x 12, 16 MB | 0 to 9 leaves and twigs, 10 grass from above, 11 stones as relief | 0 to 9 stay, packed 4x4. 10 and 11 go into the ground tiles |
| `uPort` 1024 x 9, 48 MB | portraits of trees (normal, light, cover), roof of the wood | stay, packed. Drawn by the game at the start (`Flora::sit`): this is baking in our own house already, and the pattern to follow |
| `uAtlas` | signs | stays, packed (section 8) |
| `uWave` 512, half floats | river | stays until step 6 |
| `uWords` | letters of screens | stays |
| `uLDat`, `uLIdx`, `uDef`, `uFolk` | lamps, dents, crowds: data, not pictures | not part of this study |

## 10. Order of work proposed
By weight in the street and at Times Square (measured, ms): walls 15.1 / 7.5, paint cloth metal 11.9 / 15.4, ground 11.1 / 14.7, leaves signs fences 9.2 / -.
1. **Bake road**: `BAKE` in `FS_SCENE`, command in the lab, list of tiles, sheet to look at. First three tiles only: asphalt, flags, brick. Unpacked. Compare by eye with today's picture from 2, 10 and 40 m.
2. **Encoder** with decoder and limits; the baking step on GitHub.
3. **One short shader** "tile times corner" with table in the vertex shader for GROUND, BASE, brick and stone. malioc: no spilling, at most 32 registers. Here most of the gain is.
4. **Fronts and windows**, by day, then at night. Times Square and the skyline are the tests.
5. Corners: dirt strips at kerbs and walls, uv along lanes, marks for covers and patches. Then second kinds and Soft. This step decides whether the city looks poor or rich.
6. Shops, then screens as a page of their own.
7. Hills, grass, rock, mud.
8. Clothes, faces, hair, coats, cars.
9. Signs, leaves and trees packed (needs only step 2, can go earlier; it is the largest gain in memory).
10. Relief as a second read for STRONG, if there are cycles left.
For the gate steps 1 to 5 are enough. [E]

## 11. Open, or unsure
- Whether 80 points a metre are sharp enough for fronts at the owner's 80 to 100 % of the lines. At 10 m yes [C], on the ground floor beside the player no; there are shops and real relief there.
- Whether a front of two bays looks monotonous on long houses. If so: four bays by two floors, fronts then 14 MB.
- How ASTC 6x6 treats joints of one or two points. If they smear: 5x5 for ground and brick, 12.0 instead of 8.4 MB.
- Roads are one large area for the shader. Whether the builder can give uv along and across the lane everywhere (crossings, the slanted avenue, bridges) was not read.
- Reads along slants (measured: 7.3 ms today) are needed for the ground, not for walls from afar. Two at most on the ground, one elsewhere: to be tried on the phone with `slant`.
- No cycles are given here, because none were computed.
