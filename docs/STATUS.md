# Status, 28 December 2026

**The subject now is the phone: `PHONE.md`.** It comes before the list "Next" below.

**Where it stands: step 1 of 7 is done, step 2 has begun; how far it is says `reports/phone_orders.md`.** Built so far: `Renderer::render` in four parts, the small corner of the phone (24 bytes), and the first picture of its own renderer in two passes, still plain: no shadows, lamps, patterns, crowd, panes, smoke (`reports/phone/first-picture.jpg`). `GRIDLOCK_PHONE=1` shows it on the PC; in the app OPTIONS, *Picture* chooses it from the next start, the old one is the usual one. No phone has seen it yet. `lab every` gives the same pictures every time. The design of the phone's renderer is written (`reports/phone_renderer.md`), with 43 sketches of its shaders, counted by a compiler for three chips and drawn once in a made-up street (`reports/phone/picture-sketches.jpg`). Estimated: a street by day 6.6, Times Square at night in rain 7.7 of the 11 million cycles that a picture may cost on the owner's phone; a weak phone 3.6 to 4.2 of 4 to 4.5, and that only if a triangle gets cheaper than today. Nothing of it is built or timed. The measuring tools are finished, no phone has run them yet: OPTIONS, *Speed test* has five entries that need no cable, with a button that copies all numbers for a message. `tools/shaders/mali.sh` counts on any machine what a shader costs, `lab sizes <place>` of what the near houses are made. GitHub's machines were switched off on 28 December until the evening; now they run again. **Parcel 1 (`reports/phone_parcel_1.md`) has not been sent yet**: it goes out as soon as the android run on `phone` is green. The running order and unfinished work: `reports/phone_orders.md`, branch `side/picture`. Next: step 2 along section 12 of the design, first `Renderer::render` cut into four functions with the picture the same point for point. If parcel 1 says that corners are the dearest part, far boxes and new shapes (lines 11 and 12) come before the fronts.

Everything is on `main`, and work goes on in the branch `phone`. On 27 December the game of e64ccec was started for the first time on the owner's PC (GTX 1650, runs, speed not measured) and on his phone (all of it runs, far too slow: 8 to 13 pictures a second at 80 % of the lines). The speed test that measured this is in the game now, OPTIONS, and `reports/phone_measurements.md` holds the results. Before that everything was built, played by script and looked at on machines without a graphics card. The Windows program itself was started there too (Wine, drawn by the processor): title, a new game, the first steps. Whoever has an old and a new program tells them apart by the title screen, which says at the bottom right on which day it was built.

How to work: `AGENTS.md`. How to test: `tools/README.md`.

## What only the owner can do
1. Run the parcels of `PHONE.md` on the phone and send back the screenshots. **Parcel 2a went out on 29 December** (`reports/phone_parcel_2a.md`, app of b307057) and holds parcel 1 as well; its answer is awaited, and nothing stands still for it.
2. Start the newest build. GitHub, *Actions*: the run "windows" holds `gridlock.exe` (one file, nothing to install), the run "android" holds `gridlock02.apk`.
3. OPTIONS, *Cost of a picture* (SHOWN / OFF) puts the times on the screen, on Windows F3 the pictures a second. On the GTX 1650 at HIGH the limits are 13 ms graphics and 6 ms processor. Good places to look: Times Square at night, 12th Avenue by the river, 5th Avenue at noon, a chase with three stars, a flight over midtown, the wood on Knuckle Mountain.
4. Listen: guns, engines, crashes, animals, boats. They were judged by spectrum and loudness only, never by ear.
5. Try the phone, keyboard and gamepad by hand. Say what feels wrong; a test cannot feel.

## What is built
| Subject | State | Read |
|---|---|---|
| Graphics | light, streets, fronts, trees, grass, earth and gravel with relief, water with waves, evenings, car paint, people with faces of their own, fire and smoke, bullet holes. Quality LOW, MEDIUM, HIGH, chosen by a measurement at the first start | `GRAPHICS.md`, `reports/gfx_*.md` |
| Cars | twelve kinds, every one drives in its own way (table `FEEL`), mud sticks to them, damage shows but hardly slows, thrown out only when more than 100 km/h are gone at once; parked cars everywhere are real ones, also on roofs and in yards | `reports/feel.md` |
| Boats, helicopter | a runabout, a jet ski, the launch of the harbour police and a light helicopter to take and drive, a parachute; wakes to jump over; launches that chase him on the river; two races on the water, scenic flights for guests; the world has an edge | `reports/craft.md` |
| Weapons | 14, each with its own mechanics, from one table (`ARMS`); models built like the real thing (`Armory`); shooting from vehicles; fists and clubs with a heavy blow, a guard and a parry | `reports/combat.md` |
| Police | five stars that fall one at a time, search circle, pursuit, roadblocks, helicopter, launches, arrests; held to numbers | `reports/combat.md` |
| Story | 17 jobs (five of them Sal's, one for each kind of gun), side jobs, races, a shooting range. A new game begins on foot | `reports/world.md` |
| Sound | guns, blasts, hits, engines, boats, helicopter, animals, the places of the city (bars, clubs, stadium, bells), the woods by day and by night, recorded doors and tyres | `tools/lab/ear.inc`, `tools/sound` |
| Android | the whole game: touch, gamepad, pause, sound; starts in a real Android 14 on every push | `reports/mobile.md` |
| Animals, fire | 18 kinds, by place and hour, from cats in the streets to a bear in the hills; fire that spreads by what burns | `reports/wild.md` |
| Events | the Clifftop Fair above the Hudson: big wheel, flying chairs, carousel, all to ride, food to buy, two hundred visitors in the evening; the Mud Bowl beside it with Crunch Night: ten drivers with names, numbers and painted cars, heats from six in the evening until one, a gate, a crew for the wrecks, a thousand people in the stands who clap, jump up and run from a shot, and a car for hire to drive in it himself | `reports/events.md` |
| People | the streets fill and empty with the hour, quiet between two and five at night, also on the promenade and the green pier; near ones talk, shop and call the police, far ones run from a shot too | `reports/world.md`, `lab crowds` |
| Land | a mountain with a road, a lake, woods, a waterfall, clear water with the net of sunlight on its bed, places to find; from the air a city that goes on beyond the map | `reports/wild.md`, `reports/gfx_city.md` 12 |
| Speed | far people and cars on several cores, tiles sent in slices, cheaper shadows; processor limits in the suite | `reports/gfx_speed.md` |

The Mac: nobody has built the game there since the work on Windows and Android began.

## How it is kept whole
- `bash tools/lab/lab.sh suite` plays every system of the game by script and holds what comes out against limits, 1,558 of them, and 42 more on pictures it draws (`LAB_SEE=1`). Limits for times are stretched by how slow the machine is at that moment (`pace()`). GitHub does the same on every push, builds the Windows game and the app, and starts the app in Android.
- `bash tools/lab/lab.sh` without a word lists all tests. `tour` shows the game as a player sees it, `see` takes pictures of places, `film <job>` of every stage of a job.
- A limit says what the game is meant to be. If a change breaks one, either the change is wrong or the aim has moved, and then the limit is changed on purpose, with a reason.

## Next, after `PHONE.md`
In this order, unless a look at the game says otherwise. Small enough for one commit each, unless marked (large).

**First: the owner's wishes of 25 December**
1. (large) *Events of different kinds all over the map*, each with vehicles made for it. The fair and the derby are built, with an audience, and he can drive in it too. Next: mechanics in the pits. Then a drag race at night, motocross, fireworks, balloons, a rally, and one or two in a small desert. Table, order and state: `reports/events.md`. Main missions come later.
2. *Twelve effects everywhere*, realistic and still quick, on the phone as well: grain, relief, matt and shiny parts, shade in corners, soft shadows, light through thin things, mirrors in water, light patterns on the bed of the water, bright rims, dusty air, glow, film-like tones. Which of them exist and where they are missing stands in `GRAPHICS.md`.

**Open ends of what was built last**
3. The processor time of a picture in midtown is close to its limit (6.7 to 7.1 of 7 ms in the lab, which is built with less optimisation than the game). What takes it: a quarter is packing people and cars for the graphics card (`brew`), a tenth looking for walls that hide something (`Renderer::hang`). `perf record` on `lab cost midtown` shows it.
4. Queens from the air has plain streets without markings and cars.
5. Grass close to the eye: single blades, and low sun that shines through them (`reports/gfx_city.md` 13).

**Money must be worth something** (large; the design with places and prices is in `reports/world.md`, parts B, C and E)
6. A garage that keeps cars, a workshop that changes them (engine, brakes, armour, tyres, colour, horn), homes to buy, clothes, shops to hold up, shift work, businesses. Today money buys guns, four vehicles and little else.
7. The second arc of the story (`reports/world.md` D, `reports/dialogue.md`): outline and openings exist, the talk is not written.

**Getting about**
8. The subway: the stations stand in the streets already (`stationAt(av, n)`), nobody can ride. A map of the lines, a short ride, a fare, and a way to shake off the police.

**Looks**
9. Hair that stands off the head in strands; the edge where the bear's foreleg enters its trunk.
10. A second gun shop; pictures of the weapons in the shop and the circle taken from the models.
11. `lab tour` through every district by day, at night, in rain, then whatever is ugliest there.

**Speed**
12. A jump across the map costs the traffic 5 to 72 ms at once (`Traffic::reset`, 170 rounds): settle it in slices behind the fade. Meshes that are built when first seen should be built while loading.
13. On phones: the pages of the sign texture packed (ASTC) at the start, shader programs kept between starts (`reports/mobile.md`).

**Then:** after a test on the graphics card tune what is too dear, and move `main`.

## Old warnings that still hold
- **Shadows.** Commit cb9b5c7 switched off all shadows and made everything look faster; 499f336 repaired it. Compare pictures by eye before believing a time.
- Line numbers in the older reports refer to the tag `baseline` (c8a28b0). Search by name.
