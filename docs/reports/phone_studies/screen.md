# What lies on the screen of the phone, apart from the touch buttons

Study of 28 December 2026, read only. Nothing was built, run or measured, no phone was at hand.
Marks: **[source]** somebody published it (list at the end), **[code]** read in the code, **[computed]** worked out from the code and the size of the phone, **[guess]** neither.

## In short
1. The layer is a canvas 720 units high on every screen (`Ink::begin`). It never asks how large the screen is in the hand. On the owner's phone one unit is 0.097 mm. [code, computed]
2. Nearly all reading text is 13 to 19 units: small letters 0.67 to 0.97 mm high. At 30 cm fluent reading begins at 1.05 mm. Only subtitles (22) and the names in OPTIONS (21) pass, just. [computed, source]
3. Rows in menus are 2.6 mm (shop), 3.8 mm (OPTIONS) and 4.9 mm (pause) high and touch each other. Studies and guidelines ask for 7 to 9.6 mm. [computed, source]
4. Nothing asks Android for the camera hole or the round corners. With the hole in the middle of the short side, "PLAY" on the title and "STATS" in the pause menu begin under it. [code; place of the hole is a guess]
5. No page can be scrolled, and a swipe counts as a tap where it ends: it changes an option. [code]
6. The layer is cheap in calls and bytes. What costs is blending over the whole screen in menus and on the map. In play it covers little. [code, computed]

## Basis of the millimetres
| Quantity | Value | From |
|---|---|---|
| Owner's screen | 6.7 inches, 2400x1080, 393 points an inch, 155.2 x 69.8 mm | computed |
| Canvas | 1600 x 720 units, 1 unit = 0.0970 mm = 1.5 points | code, computed |
| Letters | `FN_BODY` is Roboto Condensed Bold: capitals 0.71, small letters 0.53 of the size | font table in `platform.cpp`; the two shares are known figures of Roboto, not read here |
| Readable, running text | small letters 1.05 mm = 0.2 degrees at 30 cm | source 1 |
| Readable, figures and capitals | 1.4 mm = 16 minutes of arc at least, 1.9 mm = 22 minutes good | source 2 names 22; 16 is from memory |
| To hit | 9 mm (Android, 48 dp, 8 dp apart), 44 pt = 7 mm (Apple), 9.2 to 9.6 mm (study with thumbs) | sources 3, 4, 5 |

In units on this phone: running text from **21**, better 24 to 26; figures from **20**, better 27; things to hit from **93**, never under 72.

## 1. Sizes
All sizes: units from the code, millimetres computed for the owner's phone. "Small" is the height of a small letter, "cap" that of a capital or figure.

### In play (`Hud`, `Chart::radar`)
| Element, function | Units | Now | Wanted | Verdict |
|---|---|---|---|---|
| Radar, `Front::paint` calls `Chart::radar(98, 98, 70)` | 140 across | 13.6 mm | 17 to 20 | small; as a button it is good |
| Signs on the radar, `blip` | 13 to 18 | 1.3 to 1.7 mm | 2.0 to 2.5 | too small |
| North sign | 11.5 | cap 0.8 | 1.4 | unreadable, needed little |
| Money, `corner` | 37 | cap 2.6 | 1.9 | good |
| Clock | 25 | cap 1.6 | 1.9 | just |
| Rounds in the weapon / the rest | 25 / 15 | cap 1.7 / 1.0 | 1.9 | just / too small |
| Weapon sticker | 64 | 6.2 mm | 9 to hit | area to hit is 100 x 104 units = 9.7 x 10 mm, good |
| Health, armour | 156 x 11.5 | 15.1 x 1.1 mm | 1.5 high | thin |
| Breath, loading | 4 high | 0.4 mm | 1.0 | too thin |
| Stars | 25 | 2.4 mm | 3.0 | just |
| Task, `task` | 18 | small 0.9 | 1.05 to 1.3 | too small |
| Advice, `tip` | 18, caps 13.3 | small 0.9 | 1.05 to 1.3 | too small |
| Talk, `talk` | 22 | small 1.1 | 1.3 | just passes, the most read text of all |
| "Next" while they talk | 17, cap 13 | small 0.9 | 1.05 | too small, but any tap goes on |
| Street sign, `place` | 19 | cap 1.2 | 1.4 | too small |
| Station / song, `topCentre` | 23 / 15 | cap 1.5 / 1.0 | 1.4 | song too small |
| Toast | 15 | cap 1.0 | 1.4 | too small |
| Speed, `dial` | 35 | cap 2.4 | 1.9 | good |
| Figures round the dial, "MPH" | 14.5, 10.5 | cap 0.9, 0.7 | 1.4 | unreadable, not needed |
| Speech bubbles, `bubbles` | 15 to 20 | small 0.8 to 1.0 | 1.05 | too small |
| Circle of weapons, `carried` | 17, lines 13 | cap 1.2, small 0.7 | 1.4, 1.05 | lines unreadable |
| "SAVED" | 12.5 | cap 0.8 | 1.4 | unreadable |

### Pages (`Front`, `Chart::big`, `Hud::counter`)
| Element, function | Units | Now | Wanted | Verdict |
|---|---|---|---|---|
| Entries of title and pause, `column` | 36 | cap 2.5 | 1.9 | good to read |
| the same to hit | 260 x 50, no gap | 25 x 4.9 mm | 9, gap 1.3 | too low |
| Small print under them | 17 | small 0.9 | 1.05 | too small |
| Names in OPTIONS, `options` | 21 | small 1.1 | 1.05 to 1.3 | just |
| Values | 17 capitals | cap 1.15 | 1.4 | too small |
| Rows of OPTIONS, 11 on the title | about 39 high, no gap | 3.8 mm | 9 | far too low |
| Arrows of a value | 12 | 1.2 mm | 3 | too small |
| Tabs of CONTROLS, `keys` | 50 x 44, every 52 | 4.9 x 4.3 mm | 9 | too small |
| Text of CONTROLS | 16.5 down to 11 | small 0.85 to 0.56 | 1.05 | too small, and shrinks by itself |
| STATS | 18, 15 | small 0.9, 0.8 | 1.05 | too small |
| "Back" | 84 x 36 | 8.1 x 3.5 mm | 9 | low; the round cross in the corner reaches 8.5 mm and saves it |
| Map: legend / line at the foot | 15.5 / 17 | small 0.8 / 0.9 | 1.05 | too small |
| Map: signs | 15, hit within 30 | 1.5 mm, 5.8 mm | 9 to hit | drawn too small |
| Shop, `counter`: rows | 326 x 27, 13 of them | 31.6 x 2.6 mm | 9 | the worst of all; the second tap buys |
| Shop: text | 18, 16 | small 0.9, 0.8 | 1.05 | too small |

On other screens the same units are other sizes, because the canvas follows the height only (computed):
| Screen | One unit | Body text of 18 | Row of 39 | Canvas wide |
|---|---|---|---|---|
| 6.7 in, 20:9 | 0.097 mm | small 0.92 mm | 3.8 mm | 1600 |
| 6.1 in, 21:9 | 0.085 | 0.80 | 3.3 | 1680 |
| 5.0 in, 16:9 | 0.086 | 0.82 | 3.4 | 1280 |
| 7.6 in, folds, 6:5 | 0.172 | 1.63 | 6.7 | 865 |
| 10.1 in tablet, 16:10 | 0.189 | 1.79 | 7.4 | 1152 |

So the small phone suffers most, the tablet hardly at all. On the square one the trouble is width: a page needs `bx` 392 plus its box.

## 2. What fingers cannot hit or read well
| Where | What | Mark |
|---|---|---|
| `Touch::up`, all pages | `front.click = front.press`: no matter how far the finger went, lifting it is a click. A swipe over OPTIONS changes the option it ends on. Only the map asks how far (`Chart::steer`, 14 units) | code |
| `Front::steer` | the wheel goes to the map only: no page scrolls. So `options` presses 11 rows into the height and `keys` shrinks its letters to 11 units | code |
| `Front::steer`, OPTIONS | a tap left of the middle of the value steps back, right of it forward. The name is left of it: a tap on the name steps back. Nothing shows that | code |
| `Front::option` | a row acts at once, also "Graphics" and "Speed test"; ten options are switches or steps, none is a slider | code |
| `Front::column` | "QUIT" touches "OPTIONS"; only the second question saves the game | code |
| `Hud::counter` | rows of 2.6 mm; the keys at the foot (`W S`, `E`, `F`) are caps of 12 units; the description is drawn as it is, without `fingerWords`: the sniper rifle speaks of the right button and SHIFT although the table has a sentence for it | code |
| `Chart::big` | no button for "find me" (key R only) and none for zoom with one finger; legend and cross share the right edge | code |
| `Front::keys` | eleven tabs of 5 mm side by side, no words | code |
| Two ways back | the cross (`Touch::layout`), "ESC Back" in the page (`Front::draw`), and Android's own gesture | code |

Words that speak of keys. `fingerWords` replaces 26 whole sentences, letter by letter; one changed comma and the old text is back. Not in its table and still shown to fingers (code):
- "[Q] Fists up; at the last moment it is a parry. Keep [J] down for a heavy blow"
- "The wheel zooms. Walk away or press E when you have seen enough."
- "Too far to walk? Stand next to any car and press [F]", "Press F to get in", "Press Z: watch the dailies", "[E] Grab the bumper", "E: the flying chairs, $4."
- "The save file cannot be written on this computer." (`Front::note`), "Mouse speed" (`Front::options`)
Their caps are drawn with other words (`Ink::mark`: F is GO, E is TAP, Z is TAPE), but J, K, L, B, X, V, H, SHIFT and TAB stay letters.

## 3. What the layer costs
| Matter | Number | Mark |
|---|---|---|
| Corner of a figure (`Ink::V`) | 48 bytes; a square is 6 of them without an index: 288 bytes | code |
| A letter with a shadow below it | 2 squares, 576 bytes | code |
| Letters | one texture 2048 x 2048, one byte a point, four sizes: 5.6 MB | code, and the project's list of textures |
| Uploads | the whole of it anew with `glBufferData` each time `Ink::flush` runs: once before the radar, once at the end; the way (`routing`) every picture as well while there is a goal | code |
| Calls | two or three for the letters; the radar one per run of parts, because `glMultiDrawArrays` becomes a loop in `es.cpp` | code |
| Triangles left out with the test "menus" (writing, buttons, radar) | 33 thousand of 567 (street), 98 thousand corners of 1,012 | the project's counters of the phone |
| Its time | without it 1.4 ms less, with an error of 2.7: not to be told from nothing | the project's table of the phone |
| Pass "window" alone (last step with all writing) | 3.1 Mcycles of 92.8, 109 thousand groups of four partly covered points | the project's counters |

`brew` has nothing to do with this layer: it cooks the city.

Points blended, in screens of 2.6 million points (computed):
| Page | Large pieces | Together |
|---|---|---|
| Walking | shades, plates, radar with 6 layers on 2 % of the screen | about 0.2 |
| Title | side 0.62, foot 0.21, brushes of the name 0.1 | about 1.0 |
| Pause | whole 1.0, side 0.75 | 1.8 |
| Pause, OPTIONS | the same and the plate 0.4 with its rows 0.25 | 2.4 |
| Map | water 1.0, streets 1 to 2, sides 0.26, head and foot 0.32 | 2.6 to 3.6 |
| Busted, wiped out | bar 0.2, stripes, sprays | 0.6 |

### How it is best drawn on this chip
1. World into its small target; then **one** pass on the window: stretch the world, letters and buttons after it, nothing else bound in between. `Ink::flush` and `Chart::render` bind the same target, so it is so already; the pass counter of the speed test must go on saying it.
2. The pass must not read the old window back: clear or `glInvalidateFramebuffer` first, no depth, one sample. The letters smooth their own edges. [source 6: writing and world in one pass]
3. Where a page covers all, draw no world: OPTIONS, STATS, CONTROLS and the map over one still, darkened picture. That saves the whole city, not just the letters.
4. An index buffer and shorter corners (places and texture places in 16 bits, the same `vK`, `vD` for a whole square): from 288 to about 108 bytes a square. One buffer for the frame with three parts in turn instead of `glBufferData` two or three times.
5. The solid pieces first and without blending: dial, radar disc, map water, plates at 0.88 and more made solid.
6. The radar: draw its map into a small texture of its own (256 x 256) every second or third picture, turned in the last step; that takes most of the 33 thousand triangles away.
7. `FS_INK` holds eight kinds of shape behind one `if` and carries 16 numbers per point. Three programs (letters, boxes, the rest) are a try for `malioc`; no number is known here.
8. The one-byte texture stays. `GL_COMPRESSED_R11_EAC` would halve 5.6 MB and is not worth soft edges.

## 4. Proposal
**One scale.** `Ink::begin` gets a third number, millimetres to a point, asked from Android once for each screen (`DisplayMetrics.xdpi`, checked against the density class). The canvas is then `720 / k` high with `k = clamp(0.130 / unit, 1, 1.6)`: owner's phone k 1.34, canvas 1194 x 537, one unit 0.130 mm; tablets and folds keep k 1. In OPTIONS "Size of writing" 90, 100, 120, 140 %.

| Use | Size of the letters | Units at k 1.34 |
|---|---|---|
| Smallest text of all | 2.0 mm (small 1.05) | 16 |
| Tasks, advice, names in pages | 2.5 mm (small 1.3) | 19 |
| Talk | 2.8 mm (small 1.5) | 22 |
| Figures for a glance: money, speed, rounds, time left | cap 1.9 to 2.6 mm | 21 to 28 |
| Row or button in a page | 9 mm high, 1 mm apart, never under 7.5 | 69 and 8 |
| Finger rests or slips | a tap moves less than 2.5 mm | 19 |

What is 18 and more today is right with that alone. To be raised besides: `dial` 14.5 and 10.5 (leave the figures out), `topCentre` 12.5 to 15, rounds 15, N 11.5 (a mark without a letter), "SAVED" 12.5, `carried` 13, `keys` 11 to 16.5, "Back" 15, legend 15.5, `optValue` 17.

**Edges.** `gwEdges(l, t, r, b)`: the hole and the round corners from `WindowInsets.getDisplayCutout` and `getRoundedCorner` (Android 12). `Ink` gets `L`, `T`, `R`, `B`, and whoever writes `ink.W - 28` or `x = 28` today uses them: `corner`, `dial`, `altitude`, `place`, `score`, `notes`, `task`, `tip`, `credits`, `column`, `header`, `summary`, `big`, `radar`, `Touch::layout`. The world and dark plates go on to the edge. Where nothing is known: 4 mm at the short sides, 3 at the long ones. The picture can be turned by half, so ask again after every turn.

**In play**, millimetres on 155 x 70:
```
[radar 18] [task, advice: 45 wide]   [countdown, station]   [clock, money][weapon 9]
[street name below]                                         [health 24 x 1.6, stars 3]
                      nothing in the middle but hits and prices
( left thumb )              [talk: 70 wide, 2 lines]            ( right thumb )
                            [speed, solid, 14 wide]
```
- Free for thumbs: a quarter circle of 45 mm at both lower corners. No text begins or ends there. [guess, the study of the buttons decides]
- One message at a time in the left column: task first, advice after it; a toast never over a countdown. Every text stands at least 1 second and 60 ms a letter.
- 16:9 and small (111 x 62 mm): column 34 wide, talk 50, task is folded to its flag after 6 seconds and opens with a tap.
- Square (148 x 124): the thumbs' circles lie low, so the column gets 40 wide, the talk goes above the speed, pages get two columns less.
- The film bars of `live` stay; `talk` then stands inside them, clear of the edge that Android uses.

**Title and pause.** Six fields, 2 rows of 3, each 44 x 15 mm with 2 mm between, sign and word: RESUME, MAP, CONTROLS, STATS, OPTIONS, and QUIT at the far end in another colour. The question before quitting is a field of its own with two buttons 40 mm apart, not a changed word in the same row. The task and the cash stand above.

**OPTIONS.** Left four tabs 30 x 11 mm: PICTURE, SOUND, TOUCH, THE CITY. Right rows of 10 mm, five to a page, the rest by scrolling with a visible bar and run-out. Switch: the whole row. Choice: `<` and `>` 10 mm each with the value between; a tap on the name does nothing but show one sentence of help. Sliders (size, opacity, look speed) 45 mm long, 10 mm high to touch, the value above the finger. Speed test and "cost of a picture" at the foot of PICTURE.

**Shop.** Rows of 10 mm in a scrolled list, right the picture, two buttons: BUY with the price 30 x 13 mm, LEAVE 22 x 11 mm.

**Map.** Legend folded to a button of 9 mm; round buttons at the right thumb: find me, closer, farther; signs 2.5 mm, caught within 5 mm; the name stands above the finger, not under it.

**Texts.** The table goes by places, not by sentences: tips carry signs (`{fire}`, `{aim}`, `{enter}`) that become a key, a pad button or a small picture of the round button. Then no sentence can be forgotten. Until then the seven above join `fingerWords`, and `counter` sends its text through it. "Mouse speed" becomes "Look speed", "this computer" "this phone", "White keys can be tapped" goes when no key is drawn any more.

## 5. What the lab can check by itself
`Ink::text`, `icon`, `key`, `plate`, `Front::spots`, `Hud::rows` and `Touch::pad` write into a list while a test asks for it: kind, box, size, words, how solid. Then no picture is needed and one state takes milliseconds.

| Test | Limit |
|---|---|
| Size of every text that stands longer than half a second | small letters 1.0 mm, figures 1.4 mm |
| Everything to hit (`spots`, `rows`, `pad`) | 7.5 mm at least, 9 for what is used often, 1 mm apart |
| Text over text, text over button | none, but by name (rounds on the sticker) |
| Text and buttons against hole and corners | 1 mm clear; hole of 5 mm at 6 mm from the short side, left and right, middle and corner |
| Text against the edge | 3 mm |
| Text wider than its plate, cut or shrunk by `fit` under 80 % | none |
| A swipe over every page, slow and fast | changes nothing, scrolls where there is more |
| Every entry reached with taps alone, and back | all |
| Words of keys: every string that `Hud::set` gets with `gTouch` on | no `[X]`, press, key, mouse, wheel, computer |
| Left sides of `fingerWords` | each occurs in the game |
| Squares, bytes, flushes, screens blended, per state | squares 700, 1 pass, 0.3 screens in play |

Screens: 2400x1080 at 6.7 in, 2520x1080 at 6.1, 1280x720 at 5.0, 2176x1812 at 7.6; a tablet as the fifth.
States: walking with gun, task, advice, armour and five stars; car with station, countdown, place and speed; board with a long combo; swimming; parachute; talk with the longest line of all; circle of weapons; shop; each page; the title with a saved game; passed, busted, wiped out; replay; map with a pin.
By eye, few: pictures as OpenGL ES at 2400x1080 (`LAB_ES=1`), day, night and rain, shown at the true size of 155 mm.
Only the owner can say: what he reads at a glance while driving, and where his thumbs lie.

## Sources
1. Legge and Bigelow 2011, Does print size matter for reading?: fluent from 0.2 to 2 degrees of small-letter height. https://pmc.ncbi.nlm.nih.gov/articles/PMC3428264
2. Ophthalmic and Physiological Optics 2023, letters set to 22 minutes of arc to meet ISO 9241-303. https://link.springer.com/10.1111/opo.13170 The standard itself was not readable.
3. Android, touch target size: 48 dp, about 9 mm, 8 dp apart. https://support.google.com/accessibility/android/answer/7101858
4. Apple, designing for games: text 17 pt, at least 11; buttons 44 x 44 pt. https://developer.apple.com/design/human-interface-guidelines/designing-for-games
5. Parhi, Karlson, Bederson 2006, thumbs: 9.2 mm for single targets, 9.6 for rows of them. https://dx.doi.org/10.1145/1152215.1152260
6. Arm, best practices for mobile, 2025: world and writing in one pass. https://www.vulkan.org/user/pages/09.events/vulkanised-2025/T18-Pete-Harris-Arm-MobileBestPractices.pdf
7. Android's checker warns under 11 sp. https://googlesamples.github.io/android-custom-lint-rules/checks/SmallSp.md.html
These were read as excerpts of a search, not in full.
