# Orders for the worker

What the one worker has been told to do, word for word, and how far it came. The lead keeps this up to date, so that whoever takes over can hand the same order on. Newest part first. The design (`phone_renderer.md`) decides; its section 12 is the list of parts.

## How to go on after an interruption
1. `git fetch origin phone side/picture`. What is on `side/picture` and not on `phone` is unfinished: read it, build the lab, play the suite, compare the PC picture point for point (`tools/dev/same.py`) before believing it.
2. Give one worker the order below, shortened by what is done already, one small part at a time: about an hour of work each, so that a limit never costs much.
3. After joining: next line of section 12 of the design. The orders for lines 3 to 15 are not written yet; they follow the same pattern: what to read, one line of the list, its test that stays, its pictures that decide, the rules at the end of the order below.

## State
| Part | State |
|---|---|
| Step 1, tools and design | done, on `phone` |
| Parcel 1 (`phone_parcel_1.md`) | with the owner since 28 December, app of a0e16a9; the answer is awaited |
| Step 2, line 1: `Renderer::render` cut into four functions | **done and proved**, on `phone` (0ee25e9). 516 pictures before and after: 503 the same point for point. 13 differ in under 1 point of 100 (title view 0, chase, tape, pause, options, melt), and there two runs of the old program differ from each other in the same way: chance in the test, to be taken out in 2a. Processor, `lab cost midtown`, eight runs each in turn: 3.82 ms after, 3.84 before (median). Suite and Windows green on GitHub |
| Step 2, line 2: the bare path | cut into four parts of about an hour each, below: 2a the corner, 2b the first picture, 2c everything else that is drawn, 2d the phone's side and the proof. **2a is done** (joined on 28 December, whole suite content, `suite phone` holds it with 144 limits; meshes take two thirds of the memory; nothing draws with it yet). 2b is with the worker, on `side/first` |

## Remarks of the lead on the design
- Clear the main target as a whole, without scissor, also on lower rungs: a clear inside a scissor would make the chip fetch the rest back.
- Until the gate the old picture stays the usual one on the phone. When lines 1 to 8 are in, the new one becomes the usual one and the old one stays in OPTIONS.
- The first numbers from the phone (parcel 1) decide whether lines 11 and 12 (far houses, new shapes) come before line 5 (fronts).
- Faults of the Android part that are known and not repaired: `phone_studies/port_faults.md`. The first one (a phone that changes from 120 to 60 pictures a second stays at 30) belongs to line 14; the others are small parts for a quiet hour.

## Line 2 in four parts
Each is an order of its own, with the rules "HOW TO WORK" of the long order below. The lead checks and joins one before the next begins. What the design says under "How line 2 is to be built" (section 13) holds for all four.

**2a, the corner.** First `lab every` is made free of chance: two whole tours of one program must give the same pictures (they do not yet at `title0`, `melt`, `chase`, `tape` and the menus that follow the chase; the chase alone does). `shared/phone_mesh.inc`: the slim corner of 24 bytes in two streams, `slim(const Cooked &)`, ranges of at most 65,536 corners and 255 m with small indices, a base and an origin for each piece, shapes in many copies in steps of 1/32767 of their size, and 28 bytes for the bodies made anew in every picture. Not connected to the drawing yet: nothing in the running game calls it. A part `phone` of the suite unpacks what `slim` made and holds it against what `cook` made, for every near tile of several districts, the shore, the park, the hills, the far form, all things in copies, and bodies: places to half a step of their axis, way it faces, uv, colour and material within one step of their format, the same triangles in the same order at every level, no crack: two corners at one place in two tiles stay at one place. Its time is taken with `busy()` beside `cook`. Done when: that part is content, the suite is content, the PC picture is the same point for point, a table says bytes before and after by kind of mesh.
**2b, the first picture.** The switch (`GRIDLOCK_PHONE=1` in the lab and on the PC; the Android app keeps the old picture and gets its entry in 2d), `GpuMesh` sends slim corners on that path and keeps no old ones beside them, `shared/phone_glsl.inc` and `shared/phone.inc`: main target with four samples in the tile, the program `plain` for what stands still, for things in copies and for bodies, light from the corners, haze, tone, a plain sky, the last pass with all text at full sharpness. What is cut out may be left out or stand as a solid card until 2c. Done when: `lab every street times river south` draws the city with it by day, dusk, night and in rain so that every place is recognised, the order of passes is held by the suite (part `phone`), nothing is fetched back or stored for nothing (`tools/lab/tile.inc`), no OpenGL error, `mali.sh` counts the new programs, and the PC picture is the same point for point.
*Decided by the lead, the far city:* until line 11 the buffers that `share` joins take the 28 byte corner with places in metres (`Slim::loose`) and indices of 32 bits. So it stays 43 calls and not 447 to 1,062, needs neither ranges nor another origin for each call, and costs some 40 MB more than the short form [C from the table of 2a]; line 11 replaces all of it by 20 MB. Near tiles take the 24 bytes and their 15 % more calls; pieces of 8 m come with line 11 and will change that count anyway.
**2c, all else that is drawn.** What is cut out (signs, fences, leaves), trees from afar, crowd, dents, wind, a plain sky, things that melt in and out; camera, title, menus, map, replay, pause, other size, turning, screen lost and back. Done when: every picture of `lab every` stands beside the old one, and a list says what is missing and which line of section 12 brings it.
**2d, the phone's side and the proof.** Entry in OPTIONS on Android (NEW PICTURE, OLD PICTURE, from the next start), speed test with both, `phone.sh` with both, `mali.sh -m`, `es_check.sh`, all limits of the long order below, memory by kind, triangles and calls of the eight places beside today's LOW, the ten places by day, dusk, night and in rain.

## The first order for lines 1 and 2, word for word
Line 1 (A) was built with it. B is dealt out into the four parts above; what it asks for still holds.

You are the one worker on GRIDLOCK '02, an open-world game in one C++17 file (gridlock.cpp, 93,000 lines) with android/, windows/, shared/ and tools/ beside it. I am the lead: I check what you make, join it and push it. Nobody else works beside you.

WHERE: a worktree of its own, branch side/picture, made from `phone` at b65903b (`bash tools/dev/side.sh picture`; if the branch is on GitHub already, fetch it and go on there). Stay in it. Do not touch other worktrees or branches. `bash tools/dev/ready.sh` makes a new machine ready, the first call of tools/shaders/mali.sh builds the shader counter in four minutes.

READ FIRST, in this order: AGENTS.md; docs/PHONE.md; docs/reports/phone_renderer.md, which decides everything about this renderer; docs/reports/phone_studies/seam.md, a map of the place where you will cut; the tables of docs/reports/phone_measurements.md; tools/README.md. Look into the other studies only when you need them.

YOUR PART: step 2, part 1, that is lines 1 and 2 of section 12 of the design. Not more: materials, shadows, lamps and water come later, each with an order of its own.

A. `Renderer::render` is cut into prepare, shadows, drawPc and finish (design, section 10). Nothing else changes, no line of a shader. Proof: tools/dev/same.py says "the same" for pictures before and after at HIGH, MEDIUM and LOW and at LOW through OpenGL ES, by day, at dusk, at night and in rain, in the street, on the river, in the hills, on the title page, in a replay and in the photo view; the suite is content; `busy()` or `lab cost` shows that it is not slower. When A is committed, send me a short message (SendMessage to "main") so that I can check, join and push it, and go on with B without waiting.

B. The bare path, in as many small commits as it takes:
1. The switch `R.phone`, fixed for the whole run. On the PC and in the lab only GRIDLOCK_PHONE=1 turns it on. On Android the OLD picture stays the usual one until the gate; OPTIONS on the phone gets one more entry, NEW PICTURE or OLD PICTURE, that is kept and holds from the next start and says so. The speed test tells on its page and in its lines which of the two it has measured, and its short form works with both (the looks belong to the old one; say so instead of drawing nonsense).
2. The corner of 24 bytes in two streams with small indices, made by one function `slim` from what the builders make today (section 4), for everything that goes through GpuMesh, and for the bodies that are made anew for each picture. On a run with the phone's path the old corners are not kept beside them.
3. Targets and passes as in section 2: the main pass with four samples that never leave the tile, SRGB8_ALPHA8, depth in a renderbuffer, everything cleared at its start (the whole target, without scissor, so that the chip can clear quickly), depth thrown away at its end; one target for all rungs with a smaller viewport; then the window: stretch, tone undone, fade, and in the same pass all text, buttons, radar and menus at full sharpness. Where the extension is missing: one sample.
4. Every thing drawn with the program `plain`, light from the corners, haze and tone as designed. What is cut out by a picture (leaves, signs, fences, trees from afar) may read today's pictures, so that the city can be recognised. A plain sky. What is not drawn yet (shadows, panes, smoke, marks, halos, rain, reflections) is simply not there; write the list into the report.
5. Camera, title page, menus, map, replay, photo view, pause, change of the window's size, turning the phone, losing and getting back the screen: all of it works on the new path as on the old one.

TESTS THAT STAY, as limits in the suite (a part of its own, drawn through OpenGL ES like the part `looks`): the order and number of passes; every target cleared or invalidated at its start and thrown away or kept as section 2 says, nothing fetched back (tools/lab/tile.inc counts that); corners no farther than 1/256 m from the old ones, colours and directions within one step of their format, no crack between neighbouring tiles; no OpenGL error; the megabytes of each kind; in the eight places of the speed test triangles and calls not above today's LOW; rungs change nothing but the size of the picture. tools/shaders/mali.sh -m holds every new program for points to the limits of the design; es_check.sh passes on all three devices; tools/phone/phone.sh passes with the old and with the new picture; the Windows game still builds.

THE PC PICTURE STAYS POINT FOR POINT AS IT IS, after every commit. That is the first thing I check.

HOW TO WORK
- Read how something works before you change it. Find causes, do not patch. Match the compact style of the file; comments say why. gridlock.cpp keeps CRLF line ends. New code for the phone goes into files of its own in shared/ as the design names them.
- Never cut a feature because of time. If something in the design turns out wrong, say so with a number and do the better thing; note it in section 13 of the design.
- Commit small and often with: bash tools/dev/commit.sh "message" files... (it takes the owner's identity and does not push from a side branch). The machine can vanish and the usage limit can cut you off in the middle of a word: never have more than half an hour of work uncommitted.
- Messages, code and documents carry no co-author line, no "generated with", no mention of an assistant, a model or a tool as contributor. No private data, no names, no e-mail address, no local path in any file.
- Never push. Never touch `main` or `phone`. Never use bare git stash. Stop only programs you have started. Look before you delete anything you did not make.
- Four cores: the lab builds in a minute and a half to four minutes; `LAB_B=1 bash tools/lab/lab.sh` waits for a running build. Copy the lab under another name before you compare with it. Run independent things side by side, but the timed parts of the suite (sound, cost) alone.
- You may not start agents. No other tools that write code for you.
- GitHub's machines run again since the evening of 28 December; the lead looks after them. Hosts that the network refuses stay refused; no way round them.
- Nobody here has a phone. Never write that something is fast on a phone.

REPORT when A and B are done, then stop. Begin with what is not good. Keep apart: measured (here, on this machine), counted, seen, estimated, not done. Say what you decided differently from the design and why; give for the eight places triangles, calls, passes, bytes sent of the new path beside today's LOW; name the folder with pictures of the ten places of section 12 by day, at dusk, at night and in rain, old beside new, and look at them yourself first. Two or three lines for docs/STATUS.md at the end.
