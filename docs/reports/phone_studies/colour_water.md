# Colour and water: where the picture stands, and a design for steps 5 and 6

Study of 28 December 2026. Nothing was built, drawn or timed for it. Marks: **[code]** read in `gridlock.cpp`. **[seen]** seen on or measured in the six pictures of `docs/pictures`. **[calc]** numbers of the code sent by hand through its own formulas, for one flat point: without meter, glow, vignette. **[concl]** concluded. **[guess]**. Colours of light are linear, colours on the screen are 0 to 255.

## In short
1. **The blue is in the table and dies on the way to the screen.** Three places kill it: the warm tint of bright points in `FS_POST`, the curve `aces` that works on each channel alone, and the warm factors in `ambient()`. Repair these three first, then the table. More saturation at the end would only make orange more orange.
2. Rain is a thick beige-white fog (54 % at 500 m), night loses half its colour by a rule, 17:00 is already coloured like evening.
3. The river has two greys: its body is mixed with two thirds of silt, and it mirrors the lowest band of the sky, which is grey. The second part repairs itself with the sky.
4. The waves one sees and the waves a boat feels are two different sets of waves. One table of waves has to feed both.

## 1. Where the colours come from
| Station | Function | What it does [code] |
|---|---|---|
| palette | table `SKY`, 8 rows by height of the sun, 16 colours; `environment()` blends two rows, `uPal` carries them | sky, haze, light from above and below, clouds, sun, exposure `ex` |
| hours | `Env::orb` | 13:00 = 64 degrees, 17:00 = 31, 18:00 = 20, 19:00 = 9, 19:45 = 0, 20:30 = -7, 21:30 = -17 [calc] |
| shade | `ambient()` | by day sky light times 1.42 / 1.33 / 1.20, and low in a street once more times 1.08 / .96 / .82 |
| haze | `hazeAmt`, `hazeCol`, `fogged` | about .17 to .22 per km, plus a veil of 5 to 10 % that is complete after some 400 m |
| materials | `desat(alb, x)` | 21 places, x from .55 to .92, mostly .75 to .88 |
| exposure | `uExp` (.84 noon, .94 at 17:00, 1.95 night), then `FS_METER` | pulls every picture 42 % of the way (night 30 %) to the same middle grey .185 (night .074), by .55 stops at most by day |
| curve | `aces` in `FS_POST` | each channel alone, then gamma 2.2 |
| grade | `FS_POST` | saturation `uSat` .97; at night dark points keep 45 %; S of 24 %; bright points times 1.035 / 1.0 / .945; blacks lifted by .012 / .008 / .004; corners up to 25 % darker |

### What is left of a blue on its way [calc]
| Point | in the table | after `aces` | on the screen now |
|---|---|---|---|
| haze away from the sun, noon | 171 189 212, sat .19 | 195 206 217, sat .10 | **209 212 210, sat .02** |
| haze away from the sun, 17:00 | 163 174 196, sat .17 | 189 197 210, sat .10 | **202 203 204, sat .01** |
| horizon, noon | 219 226 235, blue | 220 222 225 | **234 228 217, beige** |
| sky at 15 degrees, noon | 129 165 212, sat .39 | 156 190 217, sat .28 | 166 196 210, sat .21 |
| zenith, noon | 72 113 174 | 72 134 197 | 72 136 195: stays blue |

The factor .945 on blue costs a bright point 5 % of its blue and gives 3.5 % red. A pale blue has no more than that to lose. So whatever is bright and pale blue ends as grey or beige: horizon, haze, far city, bright water. The zenith is dark enough to escape.

### What makes it dull, hour by hour
| When | Cause | Function |
|---|---|---|
| **Noon** | horizon and haze grey, see above | `FS_POST`, `aces` |
| | shade in a street is as warm as the sun: light on a wall in shade .93 / .82 / .67, on the screen hue 35, sun-lit concrete hue 36. No warm against cool, so no feeling of sun [calc] | `ambient()` |
| | pale blue half-way up: .42 .58 .86, light by itself | `SKY`, row 62 |
| **Late afternoon** | 17:00 still has the sun 31 degrees high, but the row for 30 already has a beige haze (.74 .66 .56) and horizon. Then come 21 % of it at 1 km and 34 % at 2 km | `SKY` row 30, `fogged` |
| | sun-lit skin gets hue 35, sat .39: yellow [calc] | sun .95 to 1.10 in blue, tint |
| **Dusk** | the side away from the sun is grey-pink (209 186 193), shade has no colour (113 106 114) | row 0, `aces`, `ambient()` |
| **Night** | a point at a brightness of .1 keeps 53 % of its colour, at .05 only 45 % | `FS_POST` |
| | the air is brown: haze .050 .036 .029, light from below .082 .062 .048; zenith nearly black | `SKY` row -18 |
| | moonlight made grey on purpose, for grey and green things would turn violet | `environment()` |
| **Rain** | everything goes 92 % to one grey, as bright as the clear sky: horizon 228 223 214, haze 221 216 208, beige-white. Fog 31 % at 200 m, 54 % at 500 m, 75 % at 1 km. The sun keeps 3 % | `environment()`, `uFog` |
| **Always** | the meter makes a bright view darker and a dark one brighter, so noon and shade look alike | `FS_METER` |

### Seen in the pictures
| Picture | OKLab colourfulness, mean | Share of grey points (below .03) | What one sees |
|---|---|---|---|
| empire-tower, 17:00 | .029 | 48 % | sky on the right 212 205 197, far city 192 169 151: a beige veil over everything |
| harbor-regatta, 17:00 | .033 | 58 % | horizon 216 210 204; water near 84 109 139 is blue already; the wake looks like dirty paper (135 129 119) |
| knuckle-mountain, 17:12 | .042 | 46 % | the forest is colourful, sky at the right 202 199 194, far city 187 170 162, bay 198 191 183 |
| times-square, 21:30 | .037 | 58 % | signs strong, the ground and the sky (60 55 72) brown-grey |
| crunch-night, 21:02 | .047 | 31 % | good: a blue night sky (45 53 92), because its row is nearer -9 than -18 |
| wannago-falls, 15:00 | .057 | 18 % | the best of the six: near things, little haze. The brook is grey (155 155 158) |

The figures on the screen and the bar below were left out as far as boxes allow. **There is no picture of noon, dusk or rain in the folder**: those rows are calculated, not seen.

**Must stay:** adapting eye, glare that is the lens's doing, leaves lit through, sodium lamps, autumn colours, the zenith.

## 2. Design of the colours
### Order of repair
1. `FS_POST`: tint, night rule and lifted blacks go; the curve keeps the hue. 2. `ambient()`: the factors become one grey factor with the same brightness; warmth only from below (`PA_DOWN`) and from sun-lit walls (`PA_SIDE`). 3. The table. 4. Haze. 5. Only then `desat`: most places to .92 to 1.0, asphalt and concrete stay. 6. The grade NATURAL / VIVID.

### The curve
`x` = light times exposure. First contrast 1.10 round .18. `m` = brightest channel. Up to .60 nothing changes, above it `t = 1 - .16 / (m - .20)`. A: all channels times `t/m`, the hue stays. B: each channel through the same curve, as today. Result: 70 % A + 30 % B, so that fire still goes over yellow to white. Then towards white by `1 - 1 / (.10 (m-t) + 1)`. The same idea, a shoulder on the brightest channel, is published by Khronos, start .76, desaturation .15, no shift of hue ([PBR Neutral](https://raw.githubusercontent.com/KhronosGroup/ToneMapping/main/PBR_Neutral/README.md)). Ours starts lower, because sun, sky and neon are brighter than goods in a shop window.

### Start values (linear) [calc: tried by hand, never drawn]
| | noon | late afternoon (20 degrees) | dusk (0 degrees) | night | rain by day |
|---|---|---|---|---|---|
| exposure | 1.02 | 1.05 | 1.25 | 2.1 | 1.15 |
| sun or moon | 2.70 2.34 1.90 | 2.85 1.90 1.02 | 1.45 .50 .15 | .030 .042 .070 | .05 .05 .05 |
| light from above | .46 .68 1.00 | .40 .54 .82 | .27 .30 .52 | .042 .058 .115 | .50 .60 .70 |
| light from below | .40 .37 .33 | .34 .26 .19 | .20 .13 .14 | .055 .044 .046 | .27 .29 .31 |
| zenith | .035 .140 .46 | .033 .125 .42 | .028 .060 .25 | .004 .0085 .034 | .17 .215 .27 |
| half-way, sun side | .110 .300 .70 | .27 .34 .56 | .70 .27 .27 | .012 .018 .055 | .25 .31 .375 |
| half-way, away | .095 .27 .66 | .095 .25 .60 | .13 .15 .40 | .010 .016 .052 | the same |
| horizon, sun side | .44 .62 .86 | .98 .70 .42 | 1.25 .40 .09 | .052 .038 .052 | .36 .43 .50 |
| horizon, away | .36 .56 .84 | .38 .50 .74 | .42 .25 .42 | .034 .032 .062 | the same |
| haze, sun side | .40 .57 .82 | .72 .56 .42 | .74 .30 .17 | .034 .029 .048 | .32 .39 .46 |
| haze, away | .32 .50 .78 | .31 .42 .66 | .26 .21 .38 | .026 .027 .050 | the same |
| cloud, lit / shaded | 1.15 1.13 1.10 / .42 .52 .68 | 1.25 .98 .72 / .36 .40 .58 | 1.40 .55 .33 / .24 .18 .34 | .026 .027 .050 / .010 .012 .027 | .34 .41 .48 / .19 .235 .28 |
| haze per km + veil | .10 + .02 | .13 + .03 | .16 + .04 | .10 + .02 | .45 + .08 |

What the screen would show with VIVID [calc]:
| | noon | late | dusk | night | rain |
|---|---|---|---|---|---|
| zenith | 38 101 203 | 38 97 197 | 46 71 167 | 22 35 80 | 118 137 157 |
| horizon away from the sun | 150 195 239 | 161 191 234 | 205 149 205 | 73 70 104 | 173 193 212 |
| haze away from the sun | 143 187 237 | 148 178 230 | 158 138 198 | 63 64 93 | 163 185 204 |
| concrete in sun / shade | 229 220 208 / 96 110 126 | 231 201 168 / 91 98 113 | 205 134 118 / 81 78 100 | 60 66 87 / 45 48 63 | 117 125 131 |
| light skin in sun / shade | 236 183 146 / 111 92 85 | 237 165 119 / 105 82 76 | 220 112 82 / 93 65 67 | 70 55 59 | 132 105 90 |

- Skin at dusk in the last sun is too orange (sat .63). The cap below has to hold it. The night row is for the open; under lamps the lamps decide.
- The row for 30 degrees becomes a copy of noon with a slightly warmer sun (2.75 2.15 1.55). Gold begins at 20 degrees (18:00), pink at 5.
- Sky: keep `skyCol`; the horizon band (now 0 to .26) narrower, .0 to .18, so that more of the picture is blue. Clouds: `lit` already comes from two looks at the noise. Give the heaps a flat, blue-grey base, a bright rim on the sun side and a clear edge; the cloud's shade must never be darker than the zenith is bright by noon.
- Rain: 55 to 65 % of today's brightness of the sky, blue-grey, darker above than at the horizon; fog a third to a half of today's; strong colours stay strong because wet things are darker and more saturated. That gives depth without grey.
- Night: `.45` in the night rule becomes `.85`; the glow of the city is a low band (`PA_HOR`), not the colour of all air.
- Meter: 42 % becomes 25 %, limit .35 stops, target .20 at noon, .15 at dusk, .085 at night. The hour must be felt.

### One grade, one table
- Input: light in 10 bits per channel as `c / (1 + brightest)`, which the material shader writes. The four samples may be averaged in that form; `FS_RESOLVE` weighs them the same way already [code].
- Table: 32 x 32 x 32, RGBA8, 128 KB, one filtered read in the last step, then a grain of half a step against bands. It holds: undoing the input, exposure, curve, grade, gamma. If 3D textures filter badly on a chip: a strip of 1024 x 32, two reads ([layout as in Unity's User LUT](https://docs.unity3d.com/2018.3/Documentation/Manual/PostProcessing-UserLut.html)). Interpolation is needed or steps show ([GPU Gems 2, ch. 24](https://developer.nvidia.com/gpugems/GPUGems2/gpugems2_chapter24.html)).
- The processor fills it from about 20 numbers (sun height, rain, fog, NATURAL or VIVID). It is worked out anew only when these have moved, an eighth of it per picture, into a second table, then exchanged. No jump, no hitch. PC uses the same table, so both look alike.
- The numbers are blended, never two finished pictures.

**In OKLab, in this order:** chroma times `1 + g`, `g` = .22 VIVID, 0 NATURAL; full below chroma .10, gone at .26, so signs do not clip; less in the dark (lightness .10 to .28) or noise gets coloured. *Skin*: hue 25 to 85 degrees with chroma .02 to .20 gets only 15 % of it, and chroma there is capped at .115. *Green*: hue 110 to 145 capped at .14 (no neon grass). *Shade* half a step towards blue, *sun* nothing. *Blacks*: 0 stays 0; the darkest 2 % at 4 to 10 of 255. NATURAL keeps palette, water and curve; it only drops the gain and halves the shift in the shade.

## 3. The water today
**Read in the code**
| Part | What is there |
|---|---|
| `M_RIVER` (branch 27) | rivers, bay, pond, lake, brook, pool; paints 0x24403e, 0x2a4a50, 0x31473c |
| body | `mix(alb, (.066 .075 .062), .66)`: two thirds silt. Result .050 .067 .057, then light, on the screen **51 62 54 at noon, 43 48 41 at 17:00** [calc]. The comment says it: "the river is grey-green" |
| mirror | `envOpen`: a low skyline and the sky's lowest band; far away F is large, so most of the river is that band: grey-beige |
| waves | `makeWaves`: 512 x 512, a tile of 24 m, thousands of waves, slopes, their variance and height. `river` lays it three times (24, 14.6, 73 m), each turned; `bite` adds gusts and slicks; one more layer of 4.1 m close by |
| standing up | a shift of the look-up (three rounds, not LOW); the mesh itself is flat, quads of 200 m far off |
| glitter | highlight widened by the variance inside the pixel: calm, no sparks |
| light through crests | there, but tiny: .007 .015 .010 |
| shore | distance to three straight lines (x = -478, -1270, 1908). Foam only there: **piers, moored ships, hulls and the tip of the island have none** |
| depth | rivers: a box, bed at -9, surface at -2.2; colour knows no depth. Lake, brook, pool: the mesh carries the depth in `uv.x`, `lakeBed` shows the bed by `exp(-1.1 d)`, `sunNet` its net of light, a wet rim |
| `M_WATER` (branch 10) | basins and fountains: tiles, net of light, rings; clear and good |
| wakes | big ships: `ships()` in the shader equals `wakeAt()` for boats. Small boats: `Fx::wake` lays patches (`foam`) and drops |
| under water | no own look was found by a quick search; the scene `swim` exists. To be checked |

**Waves felt** [code]: `swellAt` is three sines (about 14, 9.6 and 4.3 m long, .050 m high, .7 and .45 of it), times 1 + 1.3 rain, plus the wakes. Four points of a hull and moored boats ride on it. The drawn `river` has other lengths, directions and heights, perhaps two to three times higher [guess]. Only the wakes agree.

**Seen:** regatta: near water blue and lively, good shapes, no repetition visible, but dark (little light from inside), and the foam is brownish and torn. From the mountain: river 155 160 164, bay 198 191 183, grey to beige. The falls are fine, the brook under them is a grey mirror.

**Good, must stay:** `makeWaves`, gusts and slicks, widened glitter, wakes equal for eye and boat, `lakeBed`, `sunNet`, rings of rain, no meshes of foam everywhere.
**Grey-green because:** 1. silt in the body; 2. the mirrored band is grey (section 1); 3. crest light is weak and foam is lit like asphalt; 4. no depth, so no turquoise at any shore.

## 4. Design of the water
### Colour by depth (all levels)
`T = exp(-2 d k)`, k = .62 / .17 / .12 per metre; `body = (bed * .8 T + deep * (1 - T)) * light`; light = .60 sky from above + .55 sun times its height. Red goes first, as in real water, whose least absorption lies in the blue ([Pope and Fry 1997 and others, overview](https://uw.pressbooks.pub/ocean285/chapter/absorption/)); the numbers are chosen for looks.

| Place | deep (linear) | bed | clear depth |
|---|---|---|---|
| Hudson, East River, bay | .004 .034 .068 | sand and stone .30 .27 .20 | to 4 m |
| lake | .004 .040 .052 | gravel as now, a third brighter | to 5 m |
| brook, pool, pond | .006 .045 .045 | as now | to the ground |
| fountains, pools | as now | tiles | to the ground |

Calculated on the screen, VIVID, Hudson looked down into / far away with sky in it:
| depth | noon | late | night |
|---|---|---|---|
| .6 m | 114 150 137 / 118 164 196 | 89 109 100 / 109 140 176 | 20 32 45 / 41 47 75 |
| 1.2 m | 72 139 134 / 97 158 195 | 58 102 99 / 97 137 176 | 14 30 43 / 39 46 74 |
| 2.5 m | 0 120 129 / 81 149 193 | 14 88 96 / 87 132 175 | 8 26 41 / 38 44 74 |
| 7 m | 0 82 115 / 80 133 188 | 0 62 87 / 86 123 172 | 8 19 35 / 38 42 72 |

Red falls to 0 below 2 m: raise `deep` red to about .010 so that nothing is clipped. Rain takes away the sun part and roughens the mirror; the body stays teal.

### How depth is known without reading the screen
- Lake, brook and pool have it in the mesh already. Rivers get the same two numbers per corner: `uv.x` depth, `uv.y` metres to the nearest solid at the water line.
- At a natural bank `d = .15 + .20 * metres`, at a quay wall `d = 3 + .15 * metres`, never more than 6.8. It is a depth for the eye; swimming and boats keep `RIVERBED`.
- Source: at start one map of the water, 4 m a cell (MEDIUM and HIGH 2 m): distance to banks, piers, walls, moored hulls, from the same calls that build the piers. West river 792 x 6,000 m: 0.3 million cells, two bytes each, 0.6 MB at 4 m, 2.4 MB at 2 m [calc]. The phone reads it only while meshes are made (corners every 4 m within 40 m of a solid, 25 m elsewhere); PC may read it per pixel. The gulls' distance to the water, which uses the same three lines, can take it too.
- The water stays opaque and paints its bed itself: no blending, no copy of the screen, hidden points are thrown away early.
- Moving hulls: a collar, a flat ring of some 24 triangles round the water line with its own foam, not a loop per point. `ships()` stays for the wakes of the four nearest ships, on the phone worked out per corner.

### Waves: one table for eye and boat
`SEA[6]` = direction, length, height, sharpness: 31 m .055, 19 m .050, 12.7 m .040, 8.3 m .028, 5.3 m .016, 3.4 m .009 (metres; start values), all within 35 degrees of the wind except one; speed from the length (`sqrt(9.8 k)`), all times 1 + 1.3 rain and the same slow gusts.
- C++ and shader take the same six rows from the `Frame` block; `swellAt` sums rows 1 to 5, the corners of the near mesh are lifted by rows 1 to 4, the slope of all six is added in the pixel. Total height is close to the present swell, so boats need little new tuning. Tests of the boats must pass again.
- Whatever is shorter than 3 m is only slope, from the picture of `makeWaves` with its long waves filtered out. No boat notices it.
- Against repetition: two layers whose sizes have no common multiple (24 and 9.1 m), turned by 37 degrees, gusts and slicks per corner, and from the air only the variance, no picture.
- A test: the height drawn at 100 points, worked out as the shader does, equals `swellAt` to 1 cm (short row left out).

### The three levels
| | phone | MEDIUM | HIGH |
|---|---|---|---|
| mesh near the eye | 2 to 8 m cells to 120 m, 4 waves; WEAK 2 waves | 1.5 m, 4 waves | 1 m, 6 waves |
| short waves | 1 read (WEAK) or 2 of one 256 x 256 picture, two channels, packed (EAC RG11, 64 KB + mips) | 3 reads | as now, with the shift |
| roughness inside the pixel | formula by distance, not a third channel | from the picture | from the picture |
| mirror | 1 read of the small sky-and-town picture, blurred by roughness | `envOpen` + screen reflections | the same |
| colour by depth | per corner | per pixel | per pixel |
| bed | 1 read of a baked sand picture, only nearer than 30 m and shallower than 3 m; its third channel is the net of light baked from `sunNet`, moved by two shifts | `lakeBed` | `lakeBed` + `sunNet`, also in ponds and at beaches |
| foam | 1 read, only within 8 m of a solid or in a wake | lace as now | lace + threads |
| rain | rings baked in one 128 x 128 picture, eight phases, 1 read instead of a wave layer | `dropRings` | `dropRings` |
| sun's shade | 1 read of the shadow map near by, none far off | as now | as now |
| **reads per point** | **open water 3 to 4, shore 5 to 6** | about 12 | today 20 or more with the shift and wakes [calc, by counting] |

Today LOW needs some 12 reads for open water (4 gusts, 3 to 4 waves, 3 foam, shadow) [calc, by counting].

### Parts
- **Glitter**: keep the widened highlight; on the phone the same formula with the variance from distance, cap 14 stays. Path colour = sun colour, so gold at 18:00, orange-pink at 19:40. A sun disc may never clip more than 1 % of the picture.
- **Crests**: `sun * (.010 .15 .12) * crest squared * (looking towards the sun) to the 3rd * (1 - F)`, ten times today's, only on rows 2 to 5 and boat wakes.
- **Foam**: white with a breath of blue (.86 .90 .93) times (.75 sky + .55 sun), at most 60 % cover, soft edges, breaks into lace and dies in 4 to 6 s. Shore: two lines that run in and out by 1 m every 5 to 7 s. Piles and piers: a ring of .4 m. Never brown.
- **Night**: body nearly black-blue, sky mirror, lamps and signs as long columns: on the phone from the small picture stretched upright, plus the nearest four lamps; windows of the skyline as warm streaks. Moon: the glitter path again, silver.
- **Rain**: rings, no sun, mirror softer, waves up; distance 30 % haze, not white.
- **Falls**: white core, blue-green edges, foam round the foot, mist that takes the sun's colour.
- **Under water**: haze of its own, colour of `deep` lit by the depth of the eye, sight 14 m in the lake, 9 m in the river; the surface from below is bright with the sun's round window; light rays as 4 to 6 soft cones from the net picture (phone 2); bubbles; sound already muffled? to be checked. A line where the camera cuts the surface.

## 5. Limits for the suite
Measured on lab pictures of 640 x 360 without the HUD, averaged from larger ones. Colour space OKLab (C = chroma). Today = the six pictures, taken with the HUD boxed out.
| Limit | Today | Hold |
|---|---|---|
| mean C, dry day outdoors | .029 to .057 | at least .055, at most .110 |
| grey points (C < .03), dry day | 18 to 58 % | at most 35 %; street canyons 45 % |
| mean C night with signs / rain | .037 / no picture | at least .055 / .025 |
| too strong: C > .25 | not measured | at most 3 % by day, 8 % in Times Square |
| burnt: all three at least 250 | 0 to 1.3 % (one channel) | at most 1 %; one channel at most 5 % by day, 8 % at night |
| crushed: all three at most 4 | 0 % | at most 1 % by day, 6 % at night |
| sky at 40 degrees, noon | 212 205 197 (17:00) | hue 205 to 222, C at least .10 |
| far city at 2 km, noon | hue 26 (17:00) | hue 200 to 228, C .02 to .08 |
| light skin, sun / shade | hue 35 / 22 [calc] | HSV hue 14 to 30 / 8 to 28, saturation .22 to .55, C at most .115 |
| grass, sun | hue 54 to 70 [calc] | hue 62 to 105, saturation at most .68 |
| sun against shade on the same grey wall | 1 degree of hue apart [calc] | shade bluer: b* in OKLab lower by .025 or more |
| river from 20 m, noon | 155 160 164 (17:12) | hue 195 to 218, C at least .05 |
| shallow against deep, lake | not measured | C or hue differ by .03 or 12 degrees |
| smoothness of time | not measured | two pictures one game minute apart differ by at most 1 of 255 in the mean |
| water flicker | not measured | as the present flicker test, not above today |

How: patches are boxes fixed in the list of scenes; skin and wall patches from `portraits` and `wall`, where nothing moves. Each limit runs for NATURAL and VIVID, at LOW and HIGH, and for the phone's renderer.

### Eight pairs, before and after (places of `tools/lab/scenes.txt`)
| | Place | Hour | Shows |
|---|---|---|---|
| 1 | `noon` (on the Hudson) | 12.5 | blue sky, deep clean water |
| 2 | `fromtop` | 17.2 | haze, far city, forest, river, lake at once |
| 3 | `sixth` | 13 | warm sun against blue shade in a street |
| 4 | `airsouth` | 15 | city from the air without the veil |
| 5 | `quayeve` | 18.7 | gold, glitter, foam at the quay |
| 6 | `times` | 21.5 | neon, blue night, skin |
| 7 | `raintimes`, by day `rainday` | 21.5 / 15 | rain cool and colourful |
| 8 | `beach` with `lakeview` | 12 / 16.5 | turquoise to blue, bed, net of light |

## 6. Order, risks, open questions
1. A picture list first: these places at 12.5, 17.5, 19.7, 22 and in rain, HIGH and LOW, and the limits measured on them. The table of "today" above is thin.
2. Then curve and tint alone, looked at; then `ambient`; then the table; then water. One commit each. Every sign, lamp and window was tuned to the present curve: they will need a pass of their own.
3. Unsure: how neon looks with 70 % kept hue; blue shade on grey streets may feel cold (then 50 % of it); skin at dusk; whether 1024 x 32 or 3D is quicker on the phone; whether the picture of sky and town from step 2.4 is sharp enough for lamps in the water.
4. Nothing here is a claim of speed. malioc has to count the phone's water shader; the owner's phone decides.

About the reference: its developers wanted water one can see into, and its PC version used simulated waves that also moved boats ([PC Gamer](https://pcgamer.com/why-you-should-be-excited-about-just-cause-3), [wccftech](https://wccftech.com/just-cause-3-waveworks-detailed-nvidia-no-solution-can-achieve-this-realism/)). Only that mood, clear water and one sea for eye and boat, is taken over.
