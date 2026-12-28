# Studies for the phone version

28 December 2026, read at commit 8bf6db1. Thirteen papers for the steps of `../../PHONE.md`, written in a few minutes each by reading code, reports and public pages. **Nothing in them was built, run or measured.** Each says at every line whether it was measured earlier, read in the code, computed, estimated or guessed. They are a start for whoever does the step, not a decision: `../phone_renderer.md` decides about the renderer, and numbers from malioc and from the phone go before every estimate here.

| Paper | For | What to take from it first | State |
|---|---|---|---|
| `seam.md` | step 2, all parts | what the game hands to the renderer, every pass at LOW, where a second renderer is put beside the first, 22 traps | complete |
| `materials.md` | step 2, part 2 | all 37 materials: which become a tile, a page of their own, or stay computed; 178 small pictures, about 24 MB; the game's own shader bakes them | complete |
| `night.md` | step 2, parts 3 and 4 | one map of all lamp light seen from above, bodies lit by the processor, signs mirrored in wet streets without reading the screen, ten pictures that decide | complete |
| `farcity.md` | step 2, part 5 | far houses as boxes first (nine tenths of the gain), pictures only beyond 1,400 m | complete |
| `actors.md` | step 2, part 6 | what people, cars, trees and smoke are made of today, what nobody sees on a small screen | complete |
| `chips.md` | step 2, parts 1 and 7 | Adreno, PowerVR, old Mali: known faults of drivers, speed of weak chips | complete, but the extensions by chip are from memory: the public list could not be opened from here |
| `loading_memory.md` | step 2 part 8, step 3 | the start step by step, six programs that LOW never uses, every texture, what the own heap holds, measures by gain | complete |
| `pacing.md` | step 2 part 7, step 3 | why the governor cannot tell the graphics chip from the processor, a clock and fixed steps of resolution instead, warmth | complete |
| `processor.md` | step 3 | one picture of the drawing thread in order, twelve savings with their risk | complete |
| `controls.md` | step 4 | every button of today in millimetres, what jumps under the thumb, a layout for walking and driving | complete |
| `screen.md` | step 4 | every text and row in millimetres, menus for thumbs, what the lab can check by itself | complete |
| `colour_water.md` | steps 5 and 6 | the three places where blue dies on its way to the screen, start values for five hours, water by depth, one set of waves for eye and boat | complete |
| `port_faults.md` | step 3, some at once | ten faults of the Android part found by reading, with a test and a repair for each | complete as a list, none repaired |

## Checked again in the code
These carry other conclusions, so they were looked up a second time and are right:
- `Window::picture` hands the governor the plain time from the start of the picture to the end of `game.draw`, waiting included. `every` and `least` are set once, after loading, from the beat of the screen at that moment.
- `gwPump` lets go of the lock before `takeWindow`, and `app.mine` is set after it: `onWindowGone` can return too early (`port_faults.md`, 8).
- `low[]` and `air` are compiled at LOW and never used there. `judge` draws seven whole pictures at every start as long as nobody has chosen a quality.
- `opaque` turns on soft edges of cut-outs only for the array `scene` itself.
- `LOD_SIZE` ends at .4 m; `Veil` takes a wall only above .003 of its distance squared.
- `FS_POST` multiplies bright points by 1.035, 1.0, .945.
- LET GO lies 44 units from OPEN, inside its touch area (`Touch::layout`).
- The street numbers of the processor in `../phone_measurements.md` are milliseconds, not millions of cycles (they add up with the row "street" of `../phone/flat-colours-55-percent.txt` only that way). Corrected there.

## Sketches
`sketches/`: three pairs of shaders for what stands still, to count with, not to use: `a` a tile and light from the corners' normals; `b` with sun, one shadow read, haze and tone; `c` with the map of lamp light as well. `bash tools/shaders/mali.sh docs/reports/phone_studies/sketches` counts them: 36, 59 and 92 steps a point, 39 for the place of a corner, 15 to 127 for the rest of it, 32 registers each.

`sketches/phone/`: the 43 programs of the design (one is for shadow maps) `../phone_renderer.md`, one pair for each, written by `sketches/make.py` from the parts they share. They compile for three Mali chips and with a second compiler, none needs more than 32 registers, none spills; `../phone/sketch-costs.txt` has the counts. All but three have drawn a made-up street, quay and meadow once, `../phone/picture-sketches.jpg`; the program that did it was thrown away.
