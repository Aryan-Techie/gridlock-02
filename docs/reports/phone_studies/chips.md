# Other phone chips: where they differ from the Mali rules

28 December 2026. Goes with `phone_howto.md`, which speaks for Mali only. Nothing here was measured by us except where it says so.

**Marks.** **S** = read in the source itself. **S\*** = seen only as an excerpt in a web search; the page was not opened, because the network refuses the host. **C** = concluded here. **G** = guess.
Refused, so never opened: the hosts of Qualcomm, Imagination, Arm, Khronos, Mesa, Notebookcheck and gpuinfo.org (the public list of extensions by device). The table of extensions therefore has holes, and says where.

## 0. The answer in eight lines (C)
1. The plan (one pass, four samples in the tile, 32 bit colour, packed textures, one shadow read) suits every chip here. No chip wants a different renderer.
2. Must never be *needed*: reading the tile in a shader, shading rate, clip distances, timer queries. Each is missing or faulty on some family.
3. Needs a fallback: samples in the tile (else one sample), ASTC (else ETC2), stored programs (else compile anew).
4. Clear or invalidate colour, depth **and stencil** at the start. On Adreno a forgotten stencil alone makes the chip load the old picture.
5. Positions in a stream of their own, 16 bit: every chip here reads them twice, once for all corners.
6. No `discard` in walls, ground and cars. It costs on all three families.
7. `gl_InstanceID` is a trap on PowerVR GE8320. The Mali rule "look up per-instance data by it" needs a second way there.
8. Judge speed by benchmark ratios, not by GFLOPS: GFLOPS flatter Adreno and belittle Mali-G57.

## 1. Adreno (Qualcomm)
`Q/` = https://developer.qualcomm.com/sites/default/files/docs/adreno-gpu/snapdragon-game-toolkit/gdg/gpu/ and `N/` = https://developer.qualcomm.com/software/snapdragon-profiler/app-notes/

| Subject | What the source says | Mark, address | Against Mali |
|---|---|---|---|
| Way of drawing | Splits the target into bins that are drawn in the chip's own memory (GMEM). Can also draw directly to main memory and chooses by itself (FlexRender). Leave the choice to it, no `glHint` | S\* `Q/overview.html` | Mali always tiles |
| Bins | Fewer with smaller targets and fewer bits a point. Two samples kept the same number of bins in its example | S\* `N/downscale-render-targets`, `N/anti-aliasing-with-adreno` | Mali's tiles are of fixed size; here every bit a point costs whole bins |
| Loading GMEM | Clear or invalidate **every** attachment. Clearing only colour and depth leaves the stencil "relevant", so all is loaded. `glReadPixels` and `glFlush` in the middle of a pass force it too | S\* `N/avoid-gmem-loads`, `Q/best_practices_tiling.html` | same rule, sharper |
| Invalidate in time | Counts only if it comes before the chip begins with the pass | S\* https://developers.meta.com/horizon/blog/loads-stores-passes-and-advanced-gpu-pipelines/ | same |
| First pass over corners | The compiler cuts a short vertex shader (position only), it runs for everything; the full one runs later | S\* `Q/faq.html` | same idea |
| Hidden points | LRZ: a coarse depth picture from that first pass (since Adreno 5xx) rejects in any order of drawing | S\* `Q/overview.html`, https://docs.mesa3d.org/drivers/freedreno/hw/lrz.html | does the work of Mali's own removal |
| What loses LRZ | Writing depth in the shader; direct drawing. Things with `discard` write nothing into it in the first pass; blended things neither | S\* `Q/faq.html`, Mesa page above, https://lists.freedesktop.org/archives/mesa-commit/2020-June/104461.html | same advice, other reason |
| Order | Near to far still recommended; a depth pass is "optional", to be measured | S\* `Q/faq.html`, `Q/best_practices_vertex.html` | same |
| 16 bit numbers | A mediump fragment shader is about twice as quick and thrifty as highp | S\* `Q/overview.html` | pays at least as much |
| Changing between 16 and 32 bit | Reduce it; pack single constants together; sums of constants belong on the processor | S\* `Q/best_practices_shaders.html` | same |
| Layout of corners | Qualcomm: all values of a corner side by side are quickest, and small | S\* `Q/best_practices_vertex.html` | **contradicts** the next line |
| | Android's own page: position apart from the rest, 16 bit. In its example the first pass reads 27 GB/s before, 6.5 to 9 after, waiting falls from 40-50 % to 0 | S https://developer.android.com/games/optimize/vertex-data-management | same as Arm |
| Textures | ASTC first, then ETC2. The sRGB forms of ASTC are handled better than the plain ones | S\* `Q/best_practices_texture.html` | same |
| Occlusion queries | Costly while tiling: 20 to 40 % of the command processor, 4 to 6 % when drawn directly | S\* `Q/faq.html` | use none |
| Four samples | `glFramebufferTexture2DMultisampleEXT` exists and avoids the dear blit; "limits on the level of sampling" | S\* `N/anti-aliasing-with-adreno` | same call |
| Shading rate | Through `GL_QCOM_shading_rate`, not the EXT one; Qualcomm names Snapdragon 865 and 888 | S\* `Q/best_practices_other.html`, https://www.qualcomm.com/news/onq/2021/07/variable-rate-shading-has-arrived-mobile-impressive-results | another name |

What follows (C): positions apart, all other values side by side in a second stream, satisfies both sides. Shadow maps and far depth use only the first stream.

### Driver faults, Adreno
From Chromium's list (`CB` = https://raw.githubusercontent.com/chromium/chromium/main/gpu/config/gpu_driver_bug_list.json, number of the entry), Filament (`FI` = https://raw.githubusercontent.com/google/filament/main/filament/backend/src/opengl/OpenGLContext.cpp) and PPSSPP (`PP` = https://raw.githubusercontent.com/hrydgard/ppsspp/master/Common/GPU/OpenGL/thin3d_gl.cpp). All **S**.

| Fault | Where | Concerns us because |
|---|---|---|
| Crash with `EXT_shader_framebuffer_fetch`; the browser switches it off on all Adreno | CB 314 | colour in the same pass must not need it |
| Reading the tile gives black instead of what was drawn before (Adreno 5xx) | PP | same |
| `glReadPixels` broken with samples in the tile, drivers after 237 | CB 280 | screenshots: copy to a plain texture first |
| `glInvalidate...` at the end only works if one was made at the start (drivers 490 to 570) | FI | always do both |
| Crash when an incomplete target is invalidated (before driver 881) | CB 476 | check completeness first |
| Depth and stencil must be attached again after they were made anew (before 878) | CB 480 | the governor changes the size of targets |
| Draw calls lost after invalidating (Adreno 4xx) | CB 103 | no invalidate there |
| `glProgramBinary` often crashes (Adreno 4xx, 5xx, drivers from 103) | CB 218 | stored programs off there |
| Timer queries: return processor time (seen 2020); ids cannot be reused | FI, CB 272 | governor must not depend on them |
| Blit into a texture array fails | FI | draw instead |
| Length in `glBindBufferRange` must be a multiple of 4 | CB 290 | round it |
| Variables filled in a loop can crash the compiler | CB 246 | write arrays out |

## 2. PowerVR and older Mali
### PowerVR (Helio P35, G35, G37 and others)
`I/` = https://docs.imgtec.com/
| Subject | What the source says | Mark, address |
|---|---|---|
| Hidden points | Removed completely, in any order. No sorting, no depth pass | S\* `I/performance-guides/performance-recommendations/html/topics/sorting-geometry.html`, https://blog.imaginationtech.com/sorting-objects-and-geometry-on-powervr-hardware/ |
| `discard` | Do not use; it holds up what comes behind. Order: solid, cut out, see-through | S\* `I/starter-guides/powervr-architecture/html/topics/rules/do-not-use-discard.html` |
| 16 bit | lowp and mediump are the same 16 bit number. Shadow and float textures need `highp` samplers, positions highp | S\* `I/performance-guides/graphics-recommendations/html/topics/demystifying-precision.html` |
| Samples in the tile | The page names Series 5XT, 6, 6XE, 6XT. GE8320 (Series 8XE) is not named | S\* `I/reference-manuals/open-gl-es-extensions/html/topics/GL_EXT/multisampled-render-to-texture.html` |
| ES 3.2 and ASTC | "all Series 8 support ES 3.2", ASTC belongs to that | S\* https://forums.imgtec.com/t/support-for-opengl-es-3-2-astc/2460 |

| Driver fault, PowerVR (all S) | Where | Concerns us because |
|---|---|---|
| GE8320: `gl_InstanceID` used too early in the shader does not work | FI | things of one kind in one call |
| GE8320: deleting a target after a blit waits like `glFinish`; `glFlush` only slows | FI | keep targets, never flush |
| A picture drawn in one pass and read in the next can be read too early; a fence helps, a flush does not (BXM-8-256) | PP | sky picture, far blocks, shadow map |
| `glClear` does not always work (ES 3.0 drivers) | CB 95 | sky covers all points anyway |
| At most 13 textures at once are safe | CB 491 | keep materials at 8 or fewer |
| ASTC upload and `glTexStorage2D` go wrong if the base level was changed | CB 483, 490, 486 | never touch `BASE_LEVEL` |
| Stored programs can be mixed up (seen under ANGLE) | CB 496 | test a stored program before use |
| Lost context often cannot be brought back on GE8xxx | CB 299 | restart the game cleanly |

### Older and smaller Mali
| Subject | What the source says | Mark, address |
|---|---|---|
| Hidden points | Removal by the chip itself since T62x; off for things that need late depth (`discard`, depth written, alpha to coverage) | S\* https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/hidden-surface-graphics-removal-methods-in-mali-gpus |
| T8xx (Midgard) | "very different" from the later families | S\* https://community.arm.com/cfs-file/__key/communityserver-blogs-components-weblogfiles/00-00-00-20-66/5127.siggraph_2D00_2018_2D00_mmg_2D00_3_2D00_rendering_2D00_hanskristian.pdf |
| T8xx fault | Crash with `glTexImage2D` in copies | S CB 312 |
| Timer queries | Damage memory or crash before driver r46 | S FI |
| Reading the tile | Trouble before driver r53, so Filament switches it off | S FI |
| `glBlitFramebuffer` | Needs a `glFinish` before it if there are several colour targets or a base level above 0 (Mali-G) | S CB 493 |
| Mapped buffers | Slow | S PP |
| Index buffer | Not kept in the vertex array object: bind it again | S FI |

## 3. The chips
Ratio = share of a Mali-G615 MC2 in Manhattan 3.1 / Aztec, taken from `phone_measurements.md` (Notebookcheck). GFLOPS in 32 bit numbers.

| Phone chip | Graphics | GFLOPS | by GFLOPS | Ratio | Mark, address |
|---|---|---|---|---|---|
| Dimensity 7300 (the owner's class) | Mali-G615 MC2, 1,047 MHz | 536 | 1 | 1 | S\* https://www.91mobiles.com/processor/mediatek-dimensity-7300-pdp |
| Snapdragon 695 | Adreno 619, 840 MHz | 430 | .80 | .55 / .49 | S\* https://nanoreview.net/ru/soc/qualcomm-snapdragon-695 |
| Dimensity 7050 | Mali-G68 MC4, 950 MHz | 243 | .45 | not found | S\* https://fsl-specs.com/mobile-processor/mediatek-dimensity-7050-full-specs/ |
| Dimensity 6300 | Mali-G57 MC2, 1,072 MHz | 137 | .26 | about .41 / .37 | S\* https://www.91mobiles.com/processor/mediatek-helio-g99-vs-mediatek-dimensity-6300 |
| Helio G99 | Mali-G57 MC2, 1,000 MHz | 128 | .24 | .41 / .37 | S\* same page |
| Dimensity 6100+ | Mali-G57 MC2 | about 120 | .23 | about .4 | G, no figure found |
| Snapdragon 685 | Adreno 610, 1,260 MHz | 323 | .60 | about .25 | S\* https://nanoreview.net/ru/soc-compare/qualcomm-snapdragon-685-vs-qualcomm-snapdragon-680 |
| Snapdragon 680 | Adreno 610, 1,114 MHz | 285 | .53 | .23 / .20 | S\* same page |
| Snapdragon 4 Gen 2 | Adreno 613, 955 MHz | not found | | "level with G52 MP2", so about .24 | S\* https://www.notebookcheck-ru.com/Qualcomm-Adreno-613.856594.0.html |
| Helio G85 | Mali-G52 MC2, 1,000 MHz | 96 | .18 | .24 / .22 | S\* https://fsl-specs.com/mobile-processor/mediatek-helio-g85-specs/ |
| Unisoc T616 | Mali-G57 MC1, 750 MHz | 48 | .09 | .15 / .14 | S\* https://nanoreview.net/en/soc-compare/unisoc-tiger-t616-vs-unisoc-tiger-t610 |
| Unisoc T606 | Mali-G57 MC1, 650 MHz | 42 | .08 | about .13 | C, same sum with 650 MHz |
| Helio P35 | PowerVR GE8320, 680 MHz | 44 | .08 | .11 | S\* https://www.cpu-monkey.com/en/cpu-mediatek_helio_p35 |

## 4. What follows for the renderer
Where a cell says "known", it is common knowledge about these chips and not looked up, because the lists by device were refused. The game asks every phone at the start anyway (`android/es.cpp`, `look`), so a wrong cell costs speed, never a picture.

| Wanted | Where | If it is missing |
|---|---|---|
| Four samples that stay in the tile, colour: `EXT_multisampled_render_to_texture` | Mali, Adreno (S\*), PowerVR (S\* for older series, known for GE8xxx) | one sample, edges smoothed in the last step; cut-outs by `discard` |
| the same for depth as a texture: `..._texture2` | fewer drivers, known | **not needed**: depth is a renderbuffer made with `glRenderbufferStorageMultisampleEXT` and thrown away, so the first extension is enough. The speed test asks for both today; the renderer should not |
| Colour of 32 bits, `SRGB8_ALPHA8` or `RGB10_A2` | everywhere, part of ES 3.0 | - |
| ASTC up to 6x6 | everything with ES 3.2, known | ETC2, part of ES 3.0 |
| Shadow read with comparison, 16 bit depth | everywhere, ES 3.0 | - |
| Shading rate | Mali from G615 on (this phone lists it), Adreno under another name | nothing: only a gain, never relied on |
| Reading colour or depth in the tile | Mali and PowerVR yes, faulty on many Adreno (S) | never used by the design |
| Stored programs | nearly everywhere; crashes on Adreno 4xx and 5xx (S) | off there; else a trial mark in a file, see `loading_memory.md` |
| Timer in the graphics chip | Adreno mostly, Mali rarely; wrong on some (S) | never used while playing; fences only (`pacing.md`) |
| `gl_InstanceID` | faulty on GE8320 (S) | per-piece attributes with a divisor, as today |
| 16 bit numbers | everywhere; on Mali and Adreno a gain, on PowerVR lowp is the same | - |
| Polygon offset, alpha to coverage | everywhere, ES 3.0 | - |

**By speed** (section 3): a picture that takes this phone 11 Mcycles (65 % of a beat of 60) needs on a Mali-G57 MC2 (Helio G99, Dimensity 6300) about two and a half times as long, on Adreno 610 and Mali-G52 about four and a half times, on Mali-G57 MC1 seven times, on PowerVR GE8320 nine times. So the level WEAK has to cost about 4 to 4.5 of this phone's Mcycles to reach 60 on the G57 MC2 class, and 2.5 for the class below it. Flat colours alone cost 7.3 to 9.7 today: **without fewer triangles and smaller corners no weak phone reaches 60, whatever its shaders look like.** [C]
