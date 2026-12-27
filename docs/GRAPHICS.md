# Graphics: how it hangs together, and how to work on it

**New direction since 27 December 2026** (`PHONE.md`, steps 2, 5 and 6): the phone gets a renderer of its own; colours become strong and clean, and water clear and blue instead of grey-green. What stands below describes the game as it is, not where it goes.

State: 27 December 2026. The four areas of 23 December (light, city, actors, speed) are merged; their reports `reports/gfx_*.md` keep the reasons, the measurements on the GTX 1650 and designs that are not built yet.

## A picture, step by step (`Renderer::render`)
Shadow maps (four, for sun or moon; the wide ones are kept and only moving things are drawn again), the roof that keeps rain out, the mirror of the puddles, depth of the big walls first, the main view with four samples a pixel, depth in half size, reflections found on the screen, bullet holes and burnt ground, light in the air and halos round lamps, occlusion, glow, tone and sharpening, then the HUD (`Ink`).
- One shader for solid things (`FS_SCENE`) in families: `P_BASE P_GROUND P_WALL P_RICH P_CUT P_PANE`. A surface says what it is by its material `M_*` and one parameter; the shader draws the rest, so there are hardly any textures. `lab what x y z yaw pitch` says what a wall is made of.
- What shines sees the street through `envAt` (house fronts, only where the map has houses), `envOpen` (sky over a low skyline, water and piers) and the reflections of the screen.
- Lamps stand in a grid on the ground (`gridLights`, 480 at most). `R.light`, `R.halo`.
- On phones the same shaders go through `android/es.cpp`; `tools/shaders/es_check.sh` compiles all of them for OpenGL ES.

## The three qualities (table `QUALITY`, `R.tier`)
| | LOW | MEDIUM | HIGH |
|---|---|---|---|
| for | built-in graphics, phones | average machines | gaming PCs |
| shadow maps | 1024, four reads | 2048 | 3072 |
| mirrored street in puddles, beams of light, shine of dry asphalt | no | yes | yes |
| best shapes of cars and people | nearer by 40 % | as made | farther by 60 % |
| rain, people far off | a third, .62 | all | all |
| trees keep their best shape to | 18 m | 32 m | 44 m |

Low is still the whole game. Whatever costs much gets a column here.

## The twelve effects the owner asked for (25 December)
| Effect | Where one finds it | Where it is still missing |
|---|---|---|
| grain | asphalt, brick, stone, concrete, earth, sand, wood, cloth, hair, skin, dust on cars | insides of cars, furniture |
| relief | the same surfaces, as a slope for every pixel; folds of cloth, lids and lips, gravel, fallen leaves | bark from close by |
| matt and shiny parts | wheel tracks and oil on roads, wet and dry, lacquer under dust, leather beside wool | |
| shade in corners | on the screen (`ao`, 2 to 4 steps by quality) and under everything that stands on the ground (`Fx`, contact shadows) | |
| soft shadows | four maps, softer with the distance; four reads at LOW | shadows of lamps: only what `lampGlow` knows |
| light through thin things | leaves, needles, everything of cloth that hangs out of doors (`HUNG`: awnings, tents, umbrellas, canopies, pennants, the washing), water at the crest of a wave | flags with a picture on them |
| mirrors in water | rivers, lake, puddles, wet roads; at MEDIUM and HIGH puddles mirror the street itself | |
| light on the bed of the water | the lake, its brook and the pool of the falls (`lakeBed`), the fountains and pools (`sunNet`) | the ponds of the park |
| bright rims | lacquer, glass, hair, wool against the light (`fuzz`) | |
| dusty air | haze by hour and weather, beams under lamps and between houses | |
| glow | lamps, signs, sun, fire | |
| tones like film | exposure that adapts, highlights that roll off, a slight grade by the hour | |

**The net of light** (`sunNet`) is no picture that is moved about. Six ripples lie on the water; it asks how much the light that passes through them has come together where it meets the bed, which is one over the determinant of the map from the surface to the bed. So the lines run together and part again as they do in a pool. 24 sines for a point of shallow water near by, none elsewhere; it fades before a line gets as fine as a pixel.

## Limits
13 ms graphics and 6 ms processor on a GTX 1650 Max-Q at 950 lines, 60 MB more memory than `baseline`, no longer start. **Nothing since 23 December, 18:00 was timed on a graphics card.** Without one there are only stand-ins: triangles and calls (`lab cost`, `lab passes`), memory (`lab sizes`), and the rule that a new thing says what it adds per point of the picture.

## How to see what one does
- `LAB_GLSL=gridlock.cpp` takes the shader texts from the file: a change of a shader is seen in seconds, without a build.
- `LAB_PICS=dir bash tools/lab/lab.sh tour [hour] [rain] [names]`: nineteen stops from the player's own camera. `see [places]`: fixed places from `tools/lab/scenes.txt`, or a file of one's own (`LAB_SCENES`). `cars folk plants portraits crafts wakes zoo burn holes blasts armory` show one thing from close by.
- `LAB_TIER=0|1|2`, `LAB_ES=1` (as a phone draws it), `LAB_SIZE=1280x720`.
- By day, in the evening, at night, in rain, at Low. Before and after beside each other: `tools/dev/sheet.py`, `tools/dev/crop.py`.
- `python3 tools/shaders/glsl_check.py gridlock.cpp` before every commit: it also finds a `//` that swallows the rest of a line.

## Never again
Glowing or dotted outlines round windows, specks on roads, shimmer, heavy traffic, showers of loose tyres. A pattern has to fade to its mean **before** it gets as fine as the pixels (at four pixels, not at two), and it needs numbers small enough to be exact (`paneUV`): most of what flickered broke one of these two.
