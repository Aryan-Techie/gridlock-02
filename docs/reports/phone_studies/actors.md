# People, cars, animals, trees, smoke, fire, rain and marks on the phone

Study by reading, 28 December 2026, for `docs/PHONE.md` step 2, part 6. Nothing was built, drawn or timed for it.
**[M]** measured, in the reports. **[R]** read in the code. **[E]** estimated, the way is given. **[G]** guess.
All distances are for LOW on the measured phone: 1920 x 864 points, `fov` 1.0. One metre at the distance d is 785/d points high [E]. One point is .08 mm on 6.7 inches, about the finest a good eye sees at 30 cm [E].

## 0. The answer first
1. **Cars and leaves are the expensive kinds, not people.** Cars: 188 of 400 thousand triangles in Times Square, 22.8 ms of 87 [M]. A street tree lays about eight cards over every point of its crown [E]. People: 18 thousand triangles in the street [M], less than their spread in time [M].
2. **The near meshes are several times too fine.** `lod[0]` of a car goes on to 18 m; there its triangles are about one point large [E]. The chip works in groups of 2 x 2 points, so most of the work is thrown away. New meshes save more than fewer cars.
3. **Faces, folds, seams, dirt and flakes count within 6 m, hardly within 12, never beyond 15.** At 15 m a head is 13 points high, one millimetre [E]. One short shader for every body, a second one with the fine things for the nearest one to three bodies only.
4. **Flat pictures pay only for the crowd in the stands (from 25 m), people beyond 60 m and trees beyond 20 m.** For cars a body of 60 triangles is as cheap as a picture and never jumps.
5. **Hidden costs that are not triangles:** rain runs its corner shader, with the lamp loop, 30,000 times a picture [R]; smoke needs the main pass to be broken for the depth [R]; bullet holes read the depth up to ten times at each corner [R]; both sides of everything except walls and roads are drawn [R], worth 11 ms [M, "backs"].

## 1. How it is drawn today
`Quality::near` is .60 on LOW: metres in the code are divided by .6, so best shapes end nearer.

| Kind | Levels: triangles and distance on LOW | How it moves | Material and family | Cap |
|---|---|---|---|---|
| People near: `Life::draw`, `drawPerson` | 0: about 5,000 [E], head 2,100 [reports], to 5 m, at most 7. 1: about 1,500 [E1], to 12.6 m, at most 30. 2: about 500 [E1] | `personSkel`/`walkSkel` give joints, `Skin::tube` and `limb` lay the skin round them, on the processor, new every picture, sent whole (`R.moving`, `R.dyn`) | `M_CLOTH`, `M_SKIN`: `P_BASE` | 88 (`NPC_N`), 135 m |
| People far: `Snap::far` | 2 to 28 m, then `drawFar`: about 170, counted in the code [R]: coat, four sticks, hat | same | `P_BASE` | share .62 |
| Crowd: `Extras::show`, `R.folk` | CLOSE to 7.8 m, MIDDLE to 29 m (on LOW both the 500 form), AWAY 170 | graphics chip: `folkTex` holds place and normal of every corner in 42 moments, `act()` blends two. Six bodies, the colour of the top from the tint | `P_BASE` | 1,360 seats, about 820 taken on LOW [E2] |
| Cars: `Garage::draw`, `CarArt`, `CarBuild` | `lod[0]` some 15,000 to 30,000 [E3] to 18 m; `lod[1]` a quarter or less; `mids` in one call from 36 m; `far` (`silhouette`) from 84 m | matrix; bent: 84 points of a grid in `uDef` (`defRow`), eight reads and four folds at every corner (`bend`) | body `M_CARPAINT` and others `P_BASE`; panes, on `lod[1]` painted solid, `P_PANE`; lamps `M_LENS`, `M_GLOW` | 72 real ones, 420 m, more from `farTraffic` |
| One near car | 8 to 12 calls: body, glass, stripes, four wheels, wheel, plates, driver; with a door open or bent one for each part | | | |
| Bikes: `BikeArt` | three levels in up to `BP_N` parts | matrices of the parts | `P_BASE` | |
| Animals: `Menagerie`, `zoo::Tailor` | about 3,000 / 1,100 / 350 [reports]; by distance over size: a dog of one metre 7, 20 and at most 72 m | skin on one or two bones, on the processor | `M_FUR`: `P_BASE`, eleven patterns | 28 |
| Street trees: `Kit::tree`, `PR_TREE_*` | 290 cards of 4 triangles and about 450 for the wood [R]; farther off some leaves go (`cook`, 74 and 51 % stay) | `M_LEAF` sways in the corner shader | `P_CUT`, discard and soft edge by samples | in the tiles |
| Trees of the hills: `Flora` | 104 to 132 cards to 18 m, 44 to 55 larger ones to 52 m, then `M_TREE`, one card | same | `P_CUT` | some 50,000 |
| Smoke, dust, fire, sparks, blast, foam: `Fx::emitQuads` | two triangles each, sorted, six corners of 32 bytes | on the processor | `FS_PART`, one shader for 17 kinds | 5,200; smoke columns 70, flames 110 on LOW; 120 m |
| Marks, burnt ground, shadows under feet and cars | two triangles each | world places | `FS_PART` 7, 13, 8 | 5,000 marks to 95 m |
| Bullet holes | two triangles each | `holesIn` | `FS_PART` 14 | 48, 55 m |
| Rain | 5,000 drops, 10,000 triangles | `VS_RAIN` from the number alone | `FS_RAIN` | 15 m |

[E1] `events.md`: corners and moments of the six bodies take 2 MB at LOW and 3.6 MB else; a corner takes 8 bytes a moment and 32 more. That gives about 370 corners for the 500 form and 1,050 for level 1. [E2] seats counted from `Stand` (two stands of 8 and 4 rows, .56 m a seat, less the aisles), times `Stands::full`. [E3] the suite allows 3,000 to 60,000; 118 thousand within 40 m in Times Square divided by four to eight cars.

**Thousands of triangles in the main pass and calls, flat colours, exact [M]** (0 to 40 m / 40 to 150 / beyond)

| Kind | street | Times Square | chase | Mud Bowl |
|---|---|---|---|---|
| people | 8 / 10 / 0 | 8 / 9 / 0 | 5 / 4 / 0 | 0 / 4 / 0, crowd not counted |
| cars | 33 / 5 / 9, 48 calls | 118 / 54 / 16, 89 calls | 63 / 35 / 7, 88 calls | 11 / 11 / 1, 40 calls |
| plants | 11 / 10 / 11, 77 calls | 1 / 1 / 6, 50 calls | 0 / 3 / 11, 45 calls | 0 / 8 / 112, 40 calls |
| things on the pavement | 6 / 28 / 24 | 8 / 5 / 0 | 8 / 40 / 5 | 0 |
| whole picture | 440 | 400 | 378 | 1,075 |

**The crowd is in none of these rows** [R]: `Stands::draw` never asks `R.unseen`. In the Mud Bowl some 85 thousand triangles are left over when all parts are added up [E]; at 170 each that is 500 people in view. When the far city has become pictures, the crowd is the largest item there.
Usually near [E from the table]: street 12 to 15 people within 40 m and 30 to 60 beyond, 3 to 5 cars near; Times Square the same people, 6 to 10 cars near and 15 to 25 to 150 m; Mud Bowl ten cars (`derby::CARS`) with dents, 500 guests in view, hardly anybody else.

## 2. What matters close up, and what nobody sees
Size on the screen [E]:

| | 3 m | 6 m | 15 m | 30 m | 60 m |
|---|---|---|---|---|---|
| person 1.75 m, points high | 458 | 229 | 92 | 46 | 23 |
| head .24 m | 63 | 31 | 13 | 6 | 3 |
| eye .03 m | 8 | 4 | 1.6 | - | - |
| car 4.8 x 1.4 m | - | 630 x 183 | 250 x 73 | 125 x 37 | 63 x 18 |
| number plate .31 m | - | 40 | 16 | 8 | - |

| Thing | Matters | To | Lost on 6.7 inches |
|---|---|---|---|
| Face (`visage`) | eyes, brows, mouth, beard, talking | 6 m; as three dark spots to 12 | lids, lashes, wrinkles, glint beyond 3 m; everything beyond 15 |
| Cloth | colour, light and dark side, dark hollows, hem, print on the back | to 8 m | weave, stitches, ribs, fibres; `hi` already leaves folds out on LOW [R] |
| Hair | outline and colour, one soft sheen | 5 m | strands |
| Paint | **the bright line of the horizon and the sky on roof and bonnet**, colour, dark sills | reflection to 60 m, it is what makes a car a car | flakes, lacquer waves, two lobes, streaks of rain |
| Car glass | dark, bright at a slant, sky moving over it | to 60 m | seats and drivers beyond 12 m |
| Lamps | bright spot, halo, red wash on the road | as far as one sees | prisms beyond 4 m |
| Dirt, dents | how much, brown sills; the bent outline | dirt 25 m, dents 40 m | scuffs and cracks beyond 6 m |
| Fur | two tones and pattern | 6 m | hairs |
| Leaves | ragged edge, light through the crown, two greens | edge to 20 m, light always | single leaves beyond 8 m |
| Smoke | outline, one bright side, soft at the ground | always | three layers of noise |

## 3. Proposal for the phone
Distances in metres at `fov` 1 on LOW; choose by size on the screen, with a tenth of slack both ways. All [E], to be looked at in the lab before believing it.

| Kind | Shapes: triangles to distance | Colour and light | Moves |
|---|---|---|---|
| People | 1,800 to 5, at most 3 of them, with face and hands; 700 to 15; 300 to 30; 120 to 60; then a flat picture | corner colour times a clothes tile (`materials.md`), light from corners' normals by one short formula, lamp light one value a body from the processor (`night.md`), dark blob below | on the processor to 21 m as today, beyond by the graphics chip from ready-made moments, as `Extras` does |
| Crowd in the stands | 170 to 12; 60 to 25; then flat pictures: six bodies, eight moments, one direction, for seats all look to the ring | tint for the top | ready-made moments |
| Cars | 7,000 to 8, 2,000 to 20, 600 to 45, 150 to 120, 60 beyond | corner colour, one read of the small picture of sky and town by the mirrored ray, stronger at a slant; one tile for dirt and mud within 25 m; panes dark with the same read; lamps glow by corner | wheels are pieces of their own to 45 m, then part of the body. Dents (`bend`) only where there are any, and within 40 m |
| Bikes, riders | 2,500 to 8, 700 to 25, 200 beyond | as cars and people | as today |
| Animals | 900, 300, 100, by size over distance | corner colour times a coat tile | as today, few of them |
| Street trees | wood 200; leaves: 120 cards to 12, 45 larger ones to 30, then two or three crossed portraits | denser leaf pictures, so that three layers cover what eight do now; shade from inside the crown stays in the corners | sway to 30 m |
| Trees of the hills | 40 to 15, 12 to 35, then one portrait | the same | the same |
| Things on the pavement | parts under 6 cm end at 8 m, under 15 at 20, small things altogether at 60; lamps, trees and kiosks stay | tile times corner | |
| Smoke, dust, fire | half as many puffs, 1.5 times as large; at most 60 in view of a column | one sheet of eight puffs, 512 points; one read; soft at the ground by height, soft at the eye by nearness, no depth read; its light from hour and place, reckoned on the processor | as today |
| Rain | 1,400 drops nearer than 12 m, each one triangle; streaks on the last step in heavy rain | one value for all drops, brighter ones near a lamp by a read of the lamp map in the corner shader | from the number alone, as today |
| Marks, burnt ground, blobs | runs of one tyre joined to strips; blobs one quad a body | one read of a small sheet, pulled forward by polygon offset, before the panes | - |
| Bullet holes | the known place and normal, a quad on it | the same sheet | - |

Two shaders for bodies: a short one for all, and a second with folds, face and flakes for the nearest one to three bodies only. The change between them happens where a body is under 200 points high.

## 4. Budget, thousands of triangles in the main pass
Before: measured, `phone/distance-flat-colours.txt`. After: the table above times how many of each kind stand in each ring of distance. [E]

| Kind | street | Times Square | chase | Mud Bowl |
|---|---|---|---|---|
| people | 18 to 8 | 17 to 8 | 9 to 4 | 4 to 2 |
| crowd | - | - | - | about 85 to 3 |
| cars | 47 to 18 | 188 to 50 | 105 to 35 | 23 to 12 |
| plants without the far city | 32 to 12 | 2 to 1 | 4 to 2 | 26 to 8 |
| things | 58 to 18 | 13 to 6 | 53 to 16 | - |
| **together** | **155 to 56** | **220 to 65** | **171 to 57** | **138 to 25** |

Title, rain, fast drive and river were never counted by kind; the lab can count them without a phone. Rain also falls from 10,000 triangles to 1,400.
With the houses as in `farcity.md` a street would then have about 200 thousand triangles instead of 440. At today's 17 to 18 cycles a triangle that is 3.5 instead of 7.7 Mcycles; smaller corners lower the price of each one further.

## 5. Traps, and tests without a phone
- The four bytes of a corner mean something else on `M_FACADE`, `M_LAND`, `M_CLOTH`, `M_FUR`, the head of `M_SKIN`, `M_TREE`, `M_SIGN` (`materials.md`, 2). A short shader that takes them for a colour paints green faces.
- `c[3]` 0 means: the colour comes from the piece (`tint`), 255: from the corner.
- The bent body must be the same in the shadow and in the picture (`defRow` for both).
- Soft edges of cut-outs are only turned on for the array `scene` itself (`opaque`). Without them leaves are solid cards.
- Panes are drawn after everything solid. On far cars they are solid and dark already; keep that, it spares the blending.
- Everything except walls and roads is drawn from both sides today. Closed bodies (cars from 20 m, people, things) can leave out their backs; hair cards, leaves, skirts, flags and open doors cannot.
- `Stands::draw` does not ask `R.unseen`, so the crowd is missing in every table of the speed test.
- Tests: triangles and calls by kind and ring as limits in the suite; each body at the distance of each change drawn in both shapes and compared, at most 3 % of its points different by more than 24 of 255; a walk past a parked car, a crowd and a tree, picture by picture, for jumps; the pictures `portraits`, `crafts`, `extras` and `looks` with the phone's renderer beside the present one.
