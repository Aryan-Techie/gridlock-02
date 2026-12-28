# Parcel 1 for the owner's phone

Handed to the owner on 28 December 2026, with the app of commit a0e16a9. The upper part is what he got, word for word. The lower part is for the lead.

---

**What this is for.** The new way of drawing is designed. Before we build it, your phone has to tell us what is dear for it and what is cheap. You start three tests and send me one text and one screenshot. It takes a quarter of an hour, most of it waiting. Nothing you have saved is changed.

**1. Install the app** over the old one and start it. It is at https://github.com/RudraO2/gridlock-02/actions/runs/52383840969 : sign in to GitHub, scroll down to *Artifacts*, tap **gridlock02**, open the zip file and tap the APK in it. At the bottom right of the title page, in small letters, it must say **BUILT DEC 28 2026**. If it says something else, or if Android refuses to install it, stop and tell me; do not remove the old app, that would delete what you have saved.

**2. Let the phone rest for five minutes:** charger off, other apps closed, not in your hand. Then open **OPTIONS**, at the bottom **Speed test**, and tap **WHAT EACH PIECE COSTS**. Do not touch the phone for about four minutes; two quick taps would stop the test. The picture keeps changing and looks odd: walls without windows, no shadows, no leaves. That is right.

**3. When the page with the numbers stands there,** go back and start **THE GAME AS IT IS**, then **THE RICH LOOK**. Each takes a little over a minute. Then tap **COPY THE RESULTS** and paste the text into a message to me. It is long; that is right.

**4. Tap SEE FOR YOURSELF.** It shows a street and then Times Square, each in three pictures; a tap goes on to the next. When Times Square stands there and **THE RICH LOOK** is written at the top, take a screenshot and send it. These pictures are only made for measuring. They do not show how the game will look.

**5. Two questions.**
- After the tests, is the back of the phone cool, warm or hot?
- Did anything look broken: black areas, flickering, stripes, colours that jump? If yes, in which picture?

If a test stops or the game closes, start it again and still tap COPY THE RESULTS: the text says how far it came.

---

## For the lead
**Before it goes out:** the emulator run of the commit must be green, the five entries played in the lab (`lab thumbs`), and the page of the design with its forecasts unchanged, so that the numbers can prove it wrong.

| Entry | Minutes | What it answers |
|---|---|---|
| WHAT EACH PIECE COSTS (street, Times Square, Mud Bowl) | 3 to 4 | Corners: `more_still`, `plain_still`, `rich_still`, `more_x2`, `more_x4`, `more_to150`. 16 against 32 bits: `more_full`, `rich_full`. One sample against four: `more_one`. A second pattern: `more_tex2`, `less_tex`. Lamps: `more_lamps2`, `4`, `8`, `lampsgrid`; the map of the lamps: `less_above`. Gloss: `more_gloss`. A last pass of its own: `post`, `wide`. Packing: `etc`, `rgba`. Shadows: `less_sun`, `sun0`, `sun4`, `more_nomaps`. One colour for several points: `more_pairs`, `more_fours` |
| THE GAME AS IT IS | 1 to 1.5 | whether the phone is in the same state as on 27 December (then street 9.4 to 11.5 a second, Times Square 9.8 to 11.0), and new numbers for river, driving fast and chase, whose places have changed since |
| THE RICH LOOK | 1 | all eight places with short shaders; the Mud Bowl and the title without far boxes |
| SEE FOR YOURSELF | 2 | nothing is measured; the screenshot shows whether his driver draws what the lab draws |

- Read with `python3 tools/phone/bench.py pasted.txt`. In `memory` stand the megabytes of textures and buffers as the game counts them; what Android counts needs the cable.
- **Forecast** (`phone_renderer.md`, 0): the simple look in the street 44 pictures a second (41 to 48), the rich look 35 (32 to 38); `more_still` 4 ms quicker there if a triangle falls from 18 to 10 cycles, nothing if corners hang on memory.
- **Which way it turns:** `more_still` under 1 ms: far boxes and new shapes first, WEAK at 480 lines. `more_lamps2` under 1 ms: a real lamp may come back at LOW. `more_one` over 4 ms: one sample and all lines. `more_full` under 1 ms: no care about 16 bits beyond the rule. `post` under 1 ms: a small glow at LOW may be asked for again.
- Not answered here: the price of a small pass, sending the lamp map in every picture, other phones, the processor.
- **Run before it went out:** the app of a0e16a9 in the emulator on GitHub (loaded, one place of the rich look measured, results copied, the street played). In the lab, small and with few pictures: the game as it is, simple look, rich look, see for yourself, to their last page. What each piece costs is held by the part `looks` of the suite.
- **May go wrong:** the app on his phone was a quick build of 66a2d41 made on another machine. If its key is another one, Android refuses to install over it. Then he decides whether his saved game may go.
