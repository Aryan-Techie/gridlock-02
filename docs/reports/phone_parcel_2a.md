# Parcel 2a for the owner's phone

Handed to the owner on 29 December 2026 with the app of commit b307057; the upper part is what he got, word for word. The lower part is for the lead.

---

**What this is for.** The new way of drawing has its first picture. It is bare, and that is on purpose: there are no shadows, no street lamps and headlights, no rain and wet streets, no smoke, no glass and reflections, no bricks and patterns on the walls, no crowd in the stands, no trees far away. All that comes next, one thing after the other. Before we build it on this picture, your phone has to say how quick the bare picture is. Everything else is the whole game, and nothing you have saved is changed. It takes about a quarter of an hour, and it takes the place of parcel 1 if you have not done that yet.

**1. Install the app** over the old one and start it: https://github.com/RudraO2/gridlock-02/actions/runs/52480558129. Sign in to GitHub, scroll down to *Artifacts*, tap **gridlock02**, open the zip file and tap the APK in it. At the bottom right of the title page it must say **BUILT DEC 29 2026**. If it says something else, or if Android refuses to install it, stop and tell me; do not remove the old app, that would delete what you have saved.

**2. Choose the new picture.** Open **OPTIONS**. Tap *Cost of a picture* until it says **SHOWN**, then *Picture* until it says **NEW PICTURE**. Go back, tap **QUIT**, and open the game again. Now the title page says **NEW PICTURE** at the bottom right. If the game closes by itself, open it once more: it then takes the old picture and says so. In that case leave out steps 3 and 4.

**3. Let the phone measure first, while it is cool.** Charger off, battery saver off, other apps closed. Open **OPTIONS**, **Speed test**, and tap **THE GAME AS IT IS**. When the page with the numbers stands there, tap DONE and then **WHAT EACH PIECE COSTS**. Do not touch the phone meanwhile; both together take about three minutes, and the picture looks odd in between.

**4. Look round,** a minute in the street by day and a minute in Times Square at night. Times Square is marked on the map, the time of day is in OPTIONS. Walk, drive, turn the view quickly. When you stand in Times Square at night, take **one screenshot**; the small line at the top must be in it.

**5. Measure once more with the old picture.** OPTIONS, *Picture*: **OLD PICTURE**, QUIT, open the game again, OPTIONS, Speed test, **THE GAME AS IT IS**. If you have not done parcel 1 yet, also **WHAT EACH PIECE COSTS** (about four minutes) and **THE RICH LOOK**: then parcel 1 is done as well and you can forget it. At the end tap **COPY THE RESULTS** and paste the text into a message to me, together with the screenshot. The text holds all tests.

**Two questions.**
- Did the new picture move evenly in step 4, or did it stutter? If it did: always, or only when you drove or turned quickly?
- Did anything look broken, beside what is missing on purpose: holes in houses, flickering, stripes, black areas, colours that jump?

If a test stops or the game closes, start it again and still tap COPY THE RESULTS: the text says how far it came.

---

## For the lead
**Before it goes out:** the android run of the commit green for both pictures, its notes for the new one looked at (title, street, page of the speed test, OPTIONS), and `bash tools/phone/phone.sh` content. The forecasts below stay as they are, so that the numbers can prove them wrong.

| Entry | Minutes | What it answers |
|---|---|---|
| THE GAME AS IT IS, new picture | 1 | `weight`: milliseconds of the chip for the bare picture at full speed, and of its main pass alone, in all eight places. `rate`, `limit`: how many pictures the processor lets through. `work`: what of it takes the time |
| WHAT EACH PIECE COSTS, new picture (street, Times Square, Mud Bowl) | 1.5 to 2.5 | `twice`: the price of a triangle, the least sure number of the design. `corners`: how much of that is the place of a corner. `near`, `afar`, `bodies`, `copies`, `cuts`, `sky`: where lines 6, 11 and 12 have most to gain. `lines58`, `lines100`: the price of points. `nothing`: the main pass; what is left is the last step with all text. `menus`: text, buttons, map. `one`: one sample against four in the tile |
| THE GAME AS IT IS, old picture | 1 to 1.5 | the same phone on the same day; and whether it is in the state of 27 December (street 9.4 to 11.5 a second, Times Square 9.8 to 11.0) |
| Screenshot | - | pictures a second in play, with the governor and the beat of the screen; the rung it has settled on; what a real driver makes of the new picture |

- It measures before he looks round, for then it is cool and he need not wait until it is; the screenshot shows what the governor makes of it when it has become warm.
- Read it with `python3 tools/phone/bench.py pasted.txt`: every test begins with which picture it was. `CAREFUL` there means that the chip had to wait for the processor in spite of the load, and that its milliseconds are too many.
- `fell="..."` in the first line of a test: the new picture had not got through a start before, and how far it came: a step of loading, or the name of a shader with what the driver said about it.

**Forecast** [E], from the sum in section 0 of the design: triangles of the main pass [C] x 10 cycles, points 4.9 Mcycles x the mean of the sums in `mali.sh` for the programs that cover the picture [C], 1.4 Mcycles for the last step with all text; at 1047 MHz. In brackets: a triangle at 6 and at 18 cycles.
| Place | Triangles, thousands [C] | Points, Mcycles | `weight chip`, ms |
|---|---|---|---|
| title view | 603 | 1.7 | 8.7 (6.4 to 13.3) |
| Hell's Kitchen, day | 401 | 1.5 | 6.6 (5.1 to 9.7) |
| Times Square, night | 370 | 1.4 | 6.2 (4.8 to 9.0) |
| a street in rain | 342 | 2.0 | 6.5 (5.2 to 9.1) |
| driving fast | 272 | 1.7 | 5.6 (4.5 to 7.7) |
| chased | 339 | 2.0 | 6.5 (5.2 to 9.1) |
| the Mud Bowl | 930 | 1.3 | 11.4 (7.9 to 18.5) |
| the river front | 258 | 1.2 | 5.0 (4.0 to 6.9) |

- So the chip alone could make 90 to 200 pictures a second of it, and **the processor is the limit everywhere**: about 80 a second in the street (75 to 95), if its own work is 92 % of today's [counted in the lab] and half the calls save half of what they cost. In play the governor stops at 60.
- Pieces in the street, ms (Times Square; Mud Bowl), for 6, 10 and 18 cycles a triangle, with the signs of the phone's page: + is slower. `bench.py` says how much quicker, there they are the other way round. `twice` +2.0, +3.3, +5.9 (2.1, 3.5, 6.3; 4.7, 7.9, 14.2). `afar` -.5, -.8, -1.4 (.4, .6, 1.1; 4.5, 7.4, 13.4). `copies` -.6, -1.1, -1.9 (1.3, 2.2, 4.0; .2, .3, .6). `lines100` +.5, `lines58` -.5, whatever a triangle costs. `one`: nobody knows, 0 to 1.
- `twice` at the Mud Bowl are 1.8 million triangles. If it is far above its forecast there while the street fits, then the lists of what lies in each tile have outgrown their memory and the chip has drawn the picture in several goes, and that is not the price of a triangle.
- A bare picture is no promise. The design expects 6.6 Mcycles for the finished street with 130 thousand triangles; the bare one takes 7.0 with 401 thousand. What triangles save, materials, shadows and lamps will use.

**Which way it turns**
| If | Then |
|---|---|
| `twice` in the street under 2.5 ms (a triangle under 8 cycles) | WEAK stands; fronts (line 5) before far boxes and new shapes (11, 12) |
| over 5 ms (over 15) | corners hang on memory: 11 and 12 first, WEAK at 480 lines |
| `weight chip` in the street over 11 ms | the sum is wrong somewhere. `nothing`, `corners`, `twice` and `lines58` say where; no line of section 12 before that is known |
| `one` over 2 ms | four samples are not free in the tile: ask for one sample and all lines on his phone |
| the new picture under 60 a second and `limit=PROCESSOR` | step 3 of the plan (processor) before more is drawn |
| the rung in the screenshot is not 100 %, or he says that it stutters, with a chip that has time to spare | the governor and the even beat (line 14, `phone_studies/pacing.md`) come forward |

- **Not answered here:** warmth over ten minutes, memory as Android counts it (needs the cable), other phones, what any of the missing things cost.
- **May go wrong:** Android refuses to install it if the key of the app on his phone is another one (parcel 1).
