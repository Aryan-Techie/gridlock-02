# How phone chips want to be used, and what that means here

Written 27 December 2026. "Guide" is Arm's *GPU Best Practices Developer Guide* 3.4 (document 101897_0304_10, https://documentation-service.arm.com/static/67a62b17091bfc3e0a947695); the numbers are its sections. It speaks for Mali. For Adreno read Qualcomm's own guide before relying on a point; that was not done yet. What the game does today comes from `phone_measurements.md` and the code.

## The one idea
A phone's graphics chip draws the screen in small tiles inside its own fast memory. Work that stays inside a tile is cheap. Everything that goes out to the main memory and back (switching targets, storing samples, reading the screen again) is dear, in time, heat and battery. A PC renderer does that all the time. So: few passes, small formats, short shaders, little that is read or written.

## Rules, with our state
| Rule | Guide | Here today |
|---|---|---|
| Clear or invalidate every target at the start of a pass, invalidate what is not needed at its end | 7.2 | no target is ever declared unwanted |
| Finish a pass before binding the next target; never come back to the same one in a picture | 7.2 | the main view is drawn in two halves, with other passes between them |
| Four samples are nearly free if they never leave the tile (`EXT_multisampled_render_to_texture`); never resolve with `glBlitFramebuffer`. Its example at 1080p and 60 a second: 3.9 GB/s against 500 MB/s | 7.4 | four samples of 64 bit colour and 32 bit depth are stored, 80 MB each time |
| 32 bit colour (`RGB10_A2`, `B10G11R11`) instead of `RGBA16F` | 7.7 | 64 bit |
| No depth pass before the main one: the chip removes hidden points by itself | 3.5 | big walls are drawn into the depth first; on the PC that saves time. To be tried without it on the phone, and compared |
| Draw solid things from near to far, see-through ones last and few | 3.4, 7.1 | to be checked |
| Avoid `discard` | 10.12 | leaves, signs and fences use it |
| At least 10 to 20 points a triangle | 5.8 | about 6, and 2.2 points shaded for each one seen |
| 16 bit numbers (`mediump`) wherever the eye cannot tell; positions stay 32 bit | 10.1 | nearly all 32 bit |
| Patterns from textures instead of arithmetic, if reading memory is not the limit | 7.1 | the opposite: nearly no textures, everything computed at every point |
| Packed textures (ASTC, else ETC2), always with smaller copies for the distance; bilinear, trilinear only where it is seen | 8.4 | signs unpacked, 291 MB |
| Compile no shader while playing, keep programs | 4.1, 12.2 | 34 compiled at each start, 9 to 11 s. The driver's own store may be as small as 64 KB, so keep them ourselves with `glProgramBinary` |

Measured here beyond the guide: a shader that needs more than 32 registers halves the points the chip can hold at once, and one that spills to memory is slower still. Ours do both. Watch both numbers in malioc for every shader.

## Illusions that large games use, and where they fit
- **Far blocks as pictures (impostors).** Draw a block or a stretch of skyline once into a texture from the present direction, then show one flat piece. Draw again when the direction has changed by a few degrees or the light has changed, a few pieces per picture and never all at once. Blend or let haze cover the change.
- **Steps of detail.** Every kind of thing with two or three shapes, each with about half the triangles of the one before; the change by size on the screen, not by metres, with a little slack so that it does not flip to and fro.
- **Light that is prepared.** Our sun and weather move, so not everything can be baked. What does not move can be: shade in corners and courtyards, light of street lamps on ground and walls as seen from above (refreshed when a lamp breaks), patterns of materials.
- **Sprites for light.** Halos and star shapes at lamps instead of a glow pass over the whole screen.
- **Things refreshed rarely.** Far shadows, sky, mirror image of the town: every few pictures, spread out so that none is heavy.
- **Resolution last and by itself.** The 3D picture gets softer for a moment, text and buttons never do.

## Processor
- One thread talks to the driver; it is the one that must be short. Choosing, sorting and packing belongs on other cores.
- Phones have few fast cores. Look at which core a thread runs on (the speed test shows it) before believing a time.
- Few calls: things of the same kind in one instanced call; the guide prefers per-instance data looked up by `gl_InstanceID` to several per-instance buffers (5.9).
- Nothing is allocated, loaded or built inside a picture.

## Even pictures and warmth
- Pictures must come in whole beats of the screen. 60 on a 120 Hz screen is every second beat, 30 every fourth. A picture that comes too late is worse than a steady lower rate. Android's Frame Pacing library explains the matter: https://developer.android.com/games/sdk/frame-pacing. The game counts beats itself (`governor.inc`, `lab smooth`); compare it with that before replacing anything.
- Thermal API (from Android 11) and Performance Hint API (from 12) tell of warmth and ask for speed: https://developer.android.com/games/optimize/adpf. Look them up at run time, older phones lack them.
- A chip with little to do lowers its clock, so its milliseconds then say nothing. Compare cycles.
- Android's own pages on memory, textures, geometry and materials: https://developer.android.com/games/optimize

## Payback 2 and 3 (Apex Designs), from public pages only
**Payback 2** (2012, Android 2014), its maker's diaries (https://apex-designs.net/payback2_reports_ios1.html, https://apex-designs.net/payback2_reports_mobile4.html): light baked into a texture for every surface; texture sheets put together on another thread as one moves; resolution gives way before the frame rate; simpler shaders on weak chips; 30 or 60 by device. Seen from outside only: low simple buildings, pools of lamp light, star-shaped sprites at lamps.
Carries over: prepared light where nothing moves, sprites, resolution first, work on other threads. Does not: baking everything, since our sun and weather move.

**Payback 3** (Android, 15 December 2026), support page and update log (https://www.apex-designs.net/payback3_faq_android.html, https://www.apex-designs.net/payback3_update.html):
| What its maker says | What follows here |
|---|---|
| Vulkan 1.1, 64 bit and 4 GB; recommends above 700 GFLOPS, "down to about 100 GFLOPS is playable" | a scale for the weak level; the figures of common chips still have to be looked up |
| of 4 GB only about 1.8 are free for a game, 3 GB phones are ruled out | our 1.3 GB must shrink, see the aim in `../PHONE.md` |
| "Automatic" lowers the settings when a device cannot keep up | the same here |
| resolution that adapts; after release its lower limit was raised and its sharpness improved | do not go too low; test sharpness |
| the last picture with text and buttons can be capped at 326 points an inch for a small gain | text apart from the 3D picture, with an upper limit |
| first week: grain, wrong colours, missing ground, green skin and crashes repaired on some phones | the same mistakes wait for us on chips we have not tried |
| a layout of the buttons that players can change came two days after release | the editor in step 4 |

No public text on how Payback 3 draws was found. Fan guides list switches for resolution, target rate, shadows, reflections, lamp highlights, fog and motion blur; they are not its maker's words. Players still report lag and phones on which it does not start (https://payback-3.en.uptodown.com/android), so 60 on every weak phone is something its maker does not promise either.
