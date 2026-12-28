# Touch controls: study for step 4

Marks used in this file: **[S]** a source says. **[C]** read in our code. **[M]** computed from our code. **[I]** concluded from the two. **[G]** a guess.
Page reading was refused by the network for the sites tried, so every [S] comes from search results with their quotes, not from a whole page read. No phone was in hand. Nothing was built or run.

## 0. In short
1. Our buttons have the wrong *unit*. They are drawn in parts of the picture height, not in millimetres. On a 6.7 inch phone the small ones are 4.7 to 7.4 mm, on a tablet the big ones are 27 mm.
2. The edges of the screen are not used. A tap 3 mm from the right edge, beside JUMP, misses it.
3. The stick jumps when the thumb lands less than 9.3 mm from the left or lower edge, and it lags when the thumb turns back.
4. While the thumb holds GAS nobody can look around. Only FIRE lets the camera move.
5. Buttons change place and meaning under the finger (board becomes car, OPEN becomes LET GO).
6. OPTIONS holds not one line about fingers.

## 1. How the released phone games arrange their buttons
| What | Statement | Source |
|---|---|---|
| Walking, left | The stick appears where the thumb lands on the left side | [S] Digital Trends, Vice City review; Destructoid says the same |
| Which buttons | Many buttons; some only when they make sense (taking a car), others always there (the stick) | [S] TouchArcade, Vice City review (?p=119744) |
| Which buttons | Customizable controls "with contextual options to display buttons only when you need them", three control schemes | [S] store page of San Andreas (apps.apple.com/app/id763692274) |
| Entering a car | The set of buttons changes: accelerate, brake, horn, leave | [S] SitePoint, hands-on with III |
| Steering, III | A choice of analog or digital; analog "needs room", so the guide ties the choice to the size of the screen | [S] supercheats.com, III controls |
| Steering, San Andreas | Three ways: stick on the screen, two buttons left and right, or flick / swipe | [S] Pocket-lint review; Pocket Gamer review; IBTimes review |
| Steering, later re-release | A menu "Select a Steering Method" with stick, two arrow buttons and swipes | [S] Sportskeeda, report on files of the re-release (a rumour, not a manual) |
| Steering by tilting | III "supports either touch or accelerometer controls" | [S] a hands-on found by search; the San Andreas sources name no tilt |
| Steering, Vice City | Can be set to a fully analogue way for driving; still "swerving all over the place" | [S] Stuff review |
| Shooting | Locks on by itself, which makes shooting "a bit less fiddly" | [S] AppSpy, San Andreas; TouchArcade on Vice City: "heavy reliance on auto-aim" |
| Moving buttons | Options, Redefine Controls, Change Button Position; Restore Defaults | [S] support.rockstargames.com, article on repositioning buttons |
| Resizing | Every button can be moved and resized one by one | [S] AppSpy, San Andreas review |
| Complaints | "clunky", "taxing", "let the package down", driving is "finicky" | [S] Android Authority, Pocket-lint, Pocket Gamer, Engadget |

**Not found in any source that could be read:** the exact place of each button (sprint, jump, fire, brake, handbrake) and anything on motorcycles, boats and helicopters. The picture in PHONE.md (radar top left, weapon top right, gas and brake side by side at the right thumb) stays *expected, not confirmed*. The owner knows these games: parcel 4 can ask him.

## 2. How large, and where do thumbs reach

| Statement | Source |
|---|---|
| Android: at least 48 x 48 dp, about 9 mm; range named 7 to 10 mm; at least 8 dp between targets; the touch area may be larger than the symbol | [S] support.google.com/accessibility/android/answer/7101858; m1.material.io metrics page |
| Apple: at least 44 x 44 points, about 7 mm | [S] named on Material and Shopify pages; Apple's own page was not read |
| One thumb, one hand: 9.2 mm for single taps, 9.6 mm for series of taps are enough | [S] Parhi, Karlson, Bederson, MobileHCI 2006 |
| At least 1 x 1 cm | [S] Nielsen Norman Group, touch target size |
| 1 dp is 1/160 inch, so 48 dp is 7.6 mm by definition; "about 9 mm" is rounded up | [I] arithmetic |

These are sizes for people who *look* at the button. In a game the eyes are on the street, so the main ones must be larger: 14 mm and more, as PHONE.md says. [I]

Android's edges: the back gesture starts at the left and right edge. A normal app may protect 200 dp of height from it, the limit does not hold while the bars are hidden "immersive sticky"; home at the lower edge cannot be protected. [S] Android documentation (gesture navigation) and its Microsoft mirror.
Our app hides the bars that way (`setSystemUiVisibility 0x1706` in app.cpp) and draws under the camera hole (`windowLayoutInDisplayCutoutMode` always / shortEdges), but nothing in `android/` asks where the hole is, how wide the gesture edges are or how dense the screen is. [C]

## 3. How sticks and looking get smooth

| Point | Statement | Source |
|---|---|---|
| Floating stick | Base appears where the thumb lands: more comfortable, less clutter. A fixed one is predictable. Offer both | [S] cursa.app, touch controls for mobile games; two shooters list "fixed joystick" as a switch (Activision guides) |
| Dead zone | Small moves near the middle give nothing, against drift | [S] same page |
| Looking against buttons | A swipe that begins outside a button keeps turning when it crosses one; a tap on a button must not start a turn | [S] a request at feedback.minecraft.net |
| Trembling | A filter whose strength falls with speed: calm when slow, no lag when fast (1 euro filter) | [S] Casiez, Roussel, Vogel, CHI 2012 |
| Unbuffered touches | `requestUnbufferedDispatch` hands them over at once instead of once a picture; "not intended for most applications", can cost the system's own resampling and bring jitter | [S] Android source comments; Android stylus guide |
| Sampling | Panels measure 60 to 1000 times a second, one event may carry several "historical" samples | [S] Android stylus guide; Mozilla bug 1615858 |
| Prediction | A library guesses the next points; the guess must be replaced by the real ones | [S] Android stylus guide |
| Lag in the drawing | A game that fills the queue of pictures adds lag; even pacing removes it | [S] Android guide on game loops |
| Aim help | Helps to find and follow a target; may fight the player's own hand | [S] Game Developer article on shooters on phones; GameRevolution |

What follows for us [I]: take every sample, put the look angle at the time of the picture by our own resampling, do it as the last thing before the camera is built, and never let the turn depend on how many samples fell into a picture.

## 4. What is wrong in the present touch.inc

Screen used: 6.7 inch, 2400 x 1080. Diagonal 2632 dots, 392.8 dots an inch, 155.2 x 69.8 mm. The canvas is 720 units high (`ink.H`), so 1 unit = 1.5 dots = **0.097 mm**, width 1600 units. Drawn size = 2 r x 0.097. Touch area = r + 16 units (`down()`: `d < 16`), so 1.55 mm more on each side. [C] [M]

### Sizes and gaps (mm, middle measured from the right and lower edge) [M]

| Button | drawn | touch | from right / bottom | |
|---|---|---|---|---|
| FIRE, on foot | 11.6 | 14.7 | 12.4 / 22.9 | main button, should be 14+ |
| JUMP | 9.3 | 12.4 | 10.1 / 8.9 | too small |
| AIM / GUARD | 8.1 | 11.3 | 25.4 / 28.3 | too small |
| DUCK | 7.4 | 10.5 | 21.7 / 8.3 | too small |
| LOAD / KICK | 7.0 / 7.4 | 10.1 | 25.4 / 18.2 | 2.5 mm under AIM |
| car button | 8.5 | 11.6 | 32.6 / 10.1 | the most used one after FIRE |
| board button | 7.0 | 10.1 | 42.3 / 8.9 (32.6 without a car) | |
| GAS | 12.8 | 15.9 | 10.5 / 12.8 | should be 16+ |
| BRAKE | 10.1 | 13.2 | 24.6 / 9.7 | |
| DRIFT | 8.9 | 12.0 | 10.9 / 28.1 | |
| FIRE, in a car | 8.9 | 12.0 | 22.9 / 21.5 | 2.5 mm above BRAKE |
| HORN | 6.2 | 9.3 | 33.9 / 25.4 | too small |
| OUT, WHEELIE | 7.0, 7.4 | 10.1, 10.5 | 36.1 / 8.1 and 17.1 | 1.7 mm apart: one slip and he falls off the bike |
| PAUSE, CAMERA, RADIO | **4.7** | 7.8 | 3.7 under the top edge | middles 5.8 apart, gap 1.2: the touch areas overlap |

Of 14 kinds of button only GAS, UP, the board and OPEN reach 12 mm; none reaches 14.

### The same units on other screens [M]

| Screen | 1 unit | FIRE | GAS | PAUSE | GAS middle from the right |
|---|---|---|---|---|---|
| 6.7 inch 2400 x 1080 | 0.097 mm | 11.6 | 12.8 | 4.7 | 10.5 |
| 5.0 inch 1280 x 720 | 0.086 mm | 10.4 | 11.4 | 4.2 | 9.3 |
| 9.7 inch 2048 x 1536 | 0.205 mm | 24.6 | 27.1 | 9.9 | 22.2 |

A thumb does not grow with the screen. On the tablet the camera also turns only half as far for the same way of the thumb, because `turn()` counts units.

### What jumps

1. `down()`: the middle of the stick is pushed to at least 96 units (9.3 mm) from the left and lower edge. A thumb that lands 3 mm from the left edge is at once 6.3 mm off the middle: 86 percent to the left. At 6 mm it is 39 percent. [C] [M]
2. `frame()`: the stick follows only beyond 1.5 R (10.8 mm). Turning back after a long push, the first 3.6 mm do nothing, full opposite lock needs 17.9 mm. That is the "sticky" steering. [C] [M]
3. Running needs the rim for 0.22 s (`rim > .22f`); one tremble under 97 percent of the rim stops it and the wait begins again. No play between on and off. [C]
4. `turn()`: the gain grows with the speed of a *single* picture. If 1, 2 or 3 samples fall into pictures of an even swipe of 126 mm/s, the camera turns 1.25 : 3 : 5.25 instead of 1 : 2 : 3. [C] [M] That is jerky looking at an even hand.
5. `layout()`: the board button stands at 336 units; when a car comes near, the car button takes that place (1.2 mm beside it) and the board moves 9.7 mm to the left. A thumb on its way to the board steals the car. [C] [M]
6. Parachute: LET GO lies inside the touch area of OPEN (middles 4.3 mm apart). The game waits only 0.5 s (`wing.t > .5f`). Whoever taps OPEN again after that falls to his death. [C] [M]
7. `alpha` fades the buttons to 55 percent after 6 s without a *new* finger. `used` is not set back while a finger holds, so they fade while he drives with GAS down. [C]

### What is lost with several fingers

1. GAS, BRAKE, DRIFT and FIRE all belong to the right thumb and lie 13 mm and more apart. Gas and handbrake together, or gas and shooting, cannot be done with two thumbs. [C] [I]
2. Only LOOK and FIRE turn the camera (`p.kind == SHOOT`). With GAS, JUMP, UP or the board held, the thumb cannot look. [C]
3. The left 42 percent of the picture (65 mm) can only steer. A finger there never looks unless another one steers already. [C]
4. A finger remembers the *key*, not the button (`q->pad = p.key`). K_OLLIE is JUMP, DRIFT, UP, HOP, OPEN and CLIMB, K_MANUAL is WHEELIE, DOWN and FAST. When he changes from walking to flying, a held button silently becomes another. [C]
5. No slide from one button to the next: from GAS to BRAKE the finger must be lifted; sliding keeps GAS. [C]
6. Several fingers do not cancel each other: `want[]` is built anew from all fingers. That part is right and should stay. [C]

### Reading and timing

- `take()` in app.cpp reads only the newest place of a finger, no historical samples and no time stamp; `hear()` merges moves "where a finger has been nobody asks". No sum of movement is lost, but nothing can be resampled to the time of the picture. [C]
- `gwPump()` hands over touches before `picture()` begins; the camera uses them after the whole step of the game. A later read just before the camera is possible. [C] [I]
- Near the edges a tap beside a button is a look: JUMP ends 5.4 mm from the edge, its touch area 3.9 mm from it. The outermost strip, where the thumb rests, is dead. [M]
- No vibration, no sign that a tap was missed. [C]

### What OPTIONS and the buttons lack [C]

- OPTIONS has 11 rows: Music, Camera shake, Invert look, Mouse speed, Time of day, Weather, Traffic, Seat belt, Graphics, Cost of a picture, Speed test. "Mouse speed" also changes the fingers. Missing: size, opacity, own sensitivity for looking and aiming, way of steering, left-handed, vibration, fixed or floating stick, layout editor, back to default.
- Keys without a button: look back (K_V), turning a car over (K_RESET in a car), loading at the wheel (K_RESET), next target (K_Q). They work only if a hint with that key is on the picture.
- Letters are 1.3 to 1.6 mm high (HORN, OUT). Symbols are needed.
- Steering already returns softly in the car itself (8 a second towards the lock, 12 back). What is missing is a curve and a stick that follows sooner.

## 5. Proposal

All of this is [I], numbers to be tried by the owner. Lengths in millimetres, measured to the *middle* of a button from the edge of the safe area (screen minus camera hole, minus 3 mm at the sides, minus 2 mm above and below). `mm = 25.4 / dots per inch`, dots per inch from the screen (`xdpi`, `ydpi`), held between 120 and 700 in case a phone lies.
R = from the right, L = from the left, B = from the bottom, T = from the top. D = drawn, A = touch area.

### Walking

| Button | Place | D | A | What it does |
|---|---|---|---|---|
| Stick | floats: anywhere in the left half under T 20 | ring 26 | the whole left half | full at 11 mm, runs beyond 12.5 mm |
| MAIN (hit, shoot) | R 20.5, B 22.5 | 17 | 22 | hold; sliding turns the camera |
| JUMP, climb | R 8.5, B 8.5 | 13 | 17, to both edges | hold; sliding turns |
| RUN | R 33.5, B 9 | 12 | 15 | hold, or tap to keep running (choice) |
| ENTER | R 18, B 42.5 | 14 | 18 | only beside a vehicle, with its symbol; fades in over 0.15 s, counts from then on |
| AIM / GUARD | R 39, B 23 | 11 | 14 | gun: on / off; fists: held |
| LOAD / KICK | R 34.5, B 36.5 | 11 | 14 | always at its place, pale when the magazine is full |
| SKATEBOARD | R 7, B 32.5 | 10 | 13, to the edge | a place of its own, never moved by ENTER |
| DUCK | R 48, B 9.5 | 11 | 14 | on / off |
| Weapon | top right corner | 14 x 10 | 18 x 14 | tap: next, hold: the circle, which opens *under the thumb*, not in the middle of the picture |
| Radar | top left corner | 18 | 20 | tap: big map |
| PAUSE | T 5.5, R 34 | 9 | 13 x 12, to the top edge | |
| CAMERA | T 5.5, R 49 | 9 | 13 x 12 | |

### Driving

| Button | Place | D | A | What it does |
|---|---|---|---|---|
| Steering, arrows | L 12 and L 33, B 15 | 18 | one field, L 0 to 46, B 0 to 34, split at 22.5 | slides from one to the other without lifting; the wheel turns in over 0.15 s |
| Steering, stick | floats in the same field and above | ring 26 | left half | only left and right count, full at 11 mm |
| Steering, tilt | no button | | | level is where the phone was held when he got in; full at 25 degrees |
| GAS | R 13, B 20 | 18 | 23, to the right edge | hold |
| BRAKE, reverse | R 33, B 15 | 16 | 20, to the lower edge | hold |
| HANDBRAKE | R 15.5, B 40 | 14 | 18 | sliding here from GAS keeps GAS |
| SHOOT | R 32, B 33.5 | 14 | 18 | sliding here from GAS keeps GAS; then sliding aims |
| LEAVE | R 49, B 9 | 11 | 14 | above 25 km/h it must be held 0.3 s |
| LOOK BACK | R 47.5, B 24 | 10 | 13 | hold (missing today) |
| HORN / SIREN | L 12, B 36 | 11 | 14 | |
| RADIO | T 5.5, R 64 | 9 | 13 x 12 | |
| TURN OVER | place of GAS | 18 | 23 | only while the car lies on its roof (missing today) |

### The others: what differs from driving or walking

| | Right thumb | Left thumb |
|---|---|---|
| Motorcycle | as in the car, SLIDE at HANDBRAKE, WHEELIE (12) at R 48, B 24 | stick is the default: up and down balance and flip |
| Bicycle | PEDAL at GAS, BRAKE, HOP at HANDBRAKE, TRICK (flick) at SHOOT, MANUAL at R 48, B 24 | stick |
| Boat | GAS, ASTERN at BRAKE, SHOOT, no handbrake | arrows or stick, HORN |
| Helicopter | UP R 13, B 31, D 17; DOWN R 13, B 10.5, D 16; SHOOT R 32, B 22, D 15; LEAVE held 0.4 s in the air | stick in all directions |
| Skateboard | BOARD (flick) R 18, B 21, D 19; PUSH R 37, B 11, D 14; GRAB R 15, B 42, D 13; MANUAL R 33.5, B 33.5, D 13; BRAKE R 53, B 9.5, D 11; OFF R 49.5, B 24.5, D 11 | stick |
| Falling | OPEN R 20.5, B 22.5, D 20, alone | stick |
| Parachute | LET GO at the place of LEAVE, held 0.4 s, not before 1.5 s. The place of OPEN stays empty | stick; its lower part brakes |
| Swimming | FAST R 18, B 21, D 17; CLIMB R 37, B 12, D 14, only at a bank | stick |

One rule for all: a place means one *kind* of thing. Main action under the thumb, dangerous ones (LEAVE, LET GO) always at the far left of the right-hand group.

### Other screens

Worked out with the tables above: every button as a circle against every other one, on six shapes of screen. [M]

- The groups need 61.5 mm of safe height. On anything lower the weapon runs into ENTER and HANDBRAKE, and the radar into HORN.
- One factor for all places and sizes repairs that: **k = safe height / 61.5 mm, never above 1, never below .85.** No second layout is needed.

| Screen | Safe height | k | Main buttons drawn | Smallest one | Free between both hands while driving |
|---|---|---|---|---|---|
| 6.7 in, 20:9 | 65.8 mm | 1 | 17 and 18 mm | 9 mm | 45 mm |
| 6.1 in, 21:9 | 57.7 | .94 | 15.9, 16.9 | 8.4 | 40 |
| 5.0 in, 16:9 | 58.3 | .95 | 16.1, 17.1 | 8.5 | 13 |
| 4.7 in, 16:9 | 54.5 | .89 | 15.1, 16.0 | 8.0 | 13 |
| 7.6 in fold, 6:5 | 120 | 1 | 17, 18 | 9 | 40 |
| 10.1 in tablet, 16:10 | 132 | 1 | 17, 18 | 9 | 115 |

- WEAPON and ENTER keep only .9 mm of air on low screens: put ENTER at B 41.5.
- On a fold and a tablet hands hold higher. Move both groups up by a quarter of what the safe height has beyond 70 mm, at most 20 mm. [G]
- "Size" in OPTIONS multiplies k: 85, 100, 115, 130 %. If a group then no longer fits, it stops growing at the largest k that keeps 1 mm of air.
- Left-handed: everything is mirrored, radar and weapon too.

## 6. OPTIONS, page TOUCH
Size, opacity (30 to 100 %), look speed, aim speed, steering (ARROWS, STICK, TILT), stick (WHERE THE THUMB LANDS, FIXED), always run, left-handed, aim help (OFF, SOFT, STRONG), vibration, *arrange the buttons*, *as it was*. Twelve rows of 10 mm, five to a page, the rest by scrolling (`screen.md`). [I]

**Arrange the buttons.** The game stands still behind it. Six sets: ON FOOT, DRIVING, TWO WHEELS, BOARD, WATER, AIR. One finger drags, two resize, everything snaps to whole millimetres. A button cannot leave the safe area and not get smaller than 8 mm. Two whose drawn circles touch turn red, and DONE waits until none is red. UNDO, AS IT WAS, DONE. Kept with the other settings (`Saves::options`) as millimetres from the button's own corner, so they stay right on another screen. [I]

## 7. The way of a touch
1. `take()` keeps every sample of an event with its time, the historical ones too.
2. Just before the camera is built, the place of each finger is read off its samples at one moment, one beat before the picture is due, by a straight line between the two samples around it. Never further ahead than 8 ms beyond the newest one.
3. The turn is place now less place then. Its gain comes from the speed over the last 40 ms, not from one picture, so the same swipe turns the same angle at 30, 60 and 120 pictures.
4. The 1 euro filter on the look only: calm under 20 mm/s, no lag above 100.
5. The middle of the stick is where the thumb landed, also at the rim of the screen. The first picture after landing gives exactly nothing.
6. The stick gives 0 below 1.2 mm, then grows with the power 1.4 to 1 at 11 mm. Beyond 13 mm the middle follows, and turning back counts from the last turning point, not from the old middle.
7. A finger belongs to a *button* until it lifts, not to a key. If the set changes under it, it holds nothing until it is lifted, except GAS that becomes GAS.
8. A finger on any button of the right hand may slide and turn the camera, as FIRE does today. [I, all of it]

## 8. Scripted fingers
The lab gets a made-up screen (width, height, dots per inch, hole, edges) and two thumbs that find buttons by name and touch them at a chance place inside their area. On six screens, both hands, all three ways of steering:

| Played | Held to |
|---|---|
| walk to a point, run, climb a wall, take a car | arrives; no stop of the run while the thumb trembles by .4 mm |
| turn by one even swipe with 1, 2 and 3 samples a picture | same angle within 1 % |
| the thumb lands 2 mm from the left edge | stick 0 in the first picture |
| hold GAS and look round, hold GAS and slide to HANDBRAKE and SHOOT | gas stays, camera turns |
| hold the board button while a car drives up | the board, never the car |
| tap OPEN three times quickly in the fall | the parachute stays open (today he falls) |
| three fingers down, the first lifts | the other two hold on |
| boat, helicopter up, over the river and down, a trick on the board, a dive | as `suite` plays them with keys |
| every set on every screen | nothing drawn smaller than 8 mm, 1 mm of air, clear of hole and edges |
| a finger held for a minute | buttons never paler than set |
