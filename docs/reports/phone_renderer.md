# The phone's own renderer: the design

28 December 2026, for step 2 of `../PHONE.md`. It decides; where a study in `phone_studies/` says something else, this file wins. **Being written: a section without numbers is not finished.**
Every number says where it comes from: **[M]** measured on the owner's phone, **[C]** counted by a compiler, in the lab or in the code, **[S]** seen in pictures of the lab, **[E]** estimated or computed from the others. Nothing in here has been built or timed.
Mcycles are millions of cycles of the owner's chip (Mali-G615 MC2, 1047 MHz [M]): a beat of 60 a second has 17.4. LOW may take 11, WEAK 4 to 4.5.

## 0. How the prices were found
Nineteen pictures with flat colours and four with a short shader were measured on the phone. A sum of three terms fits the nineteen to .3 Mcycles on the mean, .7 at worst:
`Mcycles = 3.35 x corners put in place + 12.5 x corners of visible triangles + 2.96 x groups of 16 points` (each in millions, as a mean of the two cores) [E from M].
- **A triangle** costs about 18 cycles that way: 1.9 corners to place, one to finish. That is today's long corner program with 64 registers.
- **A point.** The short shader (223 steps, sums 1.86 in the table of `mali.sh`) gave 45.6, 54.3 and 30.8 pictures a second in the street, at speed and in the Mud Bowl. The same sum explains them within 3 %, Times Square within 10, if its points cost 8.7 to 9.5 Mcycles in a picture of 1.66 million points.
- So the points of a picture at 80 % of the lines cost about **the largest of 4.9 A, 1.8 V and 3.5 T** Mcycles, where A, V and T are the means of the table (sums, numbers handed over from the corners, texture reads). A is firm to about a tenth. V and T are upper limits only: no measured picture hung on them. [E]
- At 576 lines instead of 864 the same points cost .64 of that, not .44: the groups at the edges of small triangles stay. [E from M]

## 1. The picture in one page
## 2. Passes and targets
## 3. Programs
## 4. The corner
## 5. Light, shadow, haze, sky, water, glass, wet streets, smoke, halos
## 6. The far city
## 7. Figures and cars
## 8. Levels
## 9. Other chips
## 10. Where it is connected
## 11. Memory
## 12. Order of building
## 13. What is not known
