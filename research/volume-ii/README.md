# From Geometry to Light

[OpenSP Research](../../README.md) · Volume II · **Complete** · Apple M2 Max

[![Still water. The glass tube folds through itself beside a solid sphere. Its reflection falls across a dark circular table.](plates/full.png)](plates/full.png)

**[Open the 4K photograph](plates/full.png)** · [Exposure record](receipts/full.json) · [Download the laboratory](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/OpenSP-Research-Volume-II.zip) · [SHA-256](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/SHA256SUMS)

At the crossing in the neck, the model puts two portions of glass in the same space. Should light darken twice? Open the gallery’s *Glass models* comparison and look at the shoulder. In one controlled pair only 69 of 2,073,600 display pixels changed. Following a ray through the junction tells us much more than a glance at the picture.

The full download contains the interactive gallery, research report, numerical experiments, native renderer, tests, silent projection, PNGs and floating-point measurements. Extract the ZIP and open **gallery/index.html** locally. Start with **START_HERE.md** for the guide or **docs/Build.md** for an independent run. The renderer uses the Mac CPU. [Volume I](../../docs/research/README.md) records the separate Game Boy Advance experiment.

## Sixteen ways to see the same surface

Follow the crown of the bottle from the flat silhouette to the narrow streaks of colour. Every numbered image opens at 1,920 × 1,080. The linked records include sample settings, cut-offs, timings and file digests.

| 01 · Geometry | 02 · Orientation |
|:---|:---|
| [![Geometry study of the glass pair](plates/01.png)](plates/01.png) | [![Orientation study of the glass pair](plates/02.png)](plates/02.png) |
| Two silhouettes on a disc. Flat values label the first surface reached by each line of sight. The curve inside the body is still hidden. [Record](receipts/01.json) | Map the three components of each outward wall normal to red, green and blue. A smooth change of colour measures a change of direction. [Record](receipts/02.json) |

| 03 · Form | 04 · Shadow |
|:---|:---|
| [![Form study of the glass pair](plates/03.png)](plates/03.png) | [![Shadow study of the glass pair](plates/04.png)](plates/04.png) |
| A fixed white test light describes the slope of the glass as if it were clay. The table receives the open studio light. [Record](receipts/03.json) | Ask which directions can reach a light. The specimens can now shade one another and occlude illumination on the table. [Record](receipts/04.json) |

| 05 · Reflection | 06 · Transmission |
|:---|:---|
| [![Reflection study of the glass pair](plates/05.png)](plates/05.png) | [![Transmission study of the glass pair](plates/06.png)](plates/06.png) |
| Make both specimens mirrors. Follow the narrow studio strips around the neck. Each mirror encounter retains 89 per cent of the incoming power. [Record](receipts/05.json) | Send light straight across each interface. Neither bending nor absorption remains to reveal the glass. The near disappearance is the result of this control. [Record](receipts/06.json) |

| 07 · Refraction | 08 · Fresnel |
|:---|:---|
| [![Refraction study of the glass pair](plates/07.png)](plates/07.png) | [![Fresnel study of the glass pair](plates/08.png)](plates/08.png) |
| Change direction at the walls and keep transmitted light alone. Rays without a transmitted solution end in black for this experiment. [Record](receipts/07.json) | Split the available power between reflection and transmission according to the incidence angle. Look for the return of the bright rims. [Record](receipts/08.json) |

| 09 · Absorption | 10 · Multiplicity |
|:---|:---|
| [![Absorption study of the glass pair](plates/09.png)](plates/09.png) | [![Multiplicity study of the glass pair](plates/10.png)](plates/10.png) |
| Measure distance inside the union of the walls. Long routes through the bottle lose red light more rapidly than green. [Record](receipts/09.json) | Count a second dose of absorption where the walls cross. At unchanged refractive index there is no extra mirror. The effect is small. Look near the shoulder at twice native size. [Record](receipts/10.json) |

| 11 · Internal reflection | 12 · Indirect illumination |
|:---|:---|
| [![Internal reflection study of the glass pair](plates/11.png)](plates/11.png) | [![Indirect illumination study of the glass pair](plates/12.png)](plates/12.png) |
| Follow the branches previously lost at steep internal angles. A path can now remain in glass through many encounters. [Record](receipts/11.json) | The receiver returns a mirror image with weight 0.32. The diffuse part still lacks the light that passes through either specimen. [Record](receipts/12.json) |

| 13 · Caustics | 14 · Spectrum |
|:---|:---|
| [![Caustics study of the glass pair](plates/13.png)](plates/13.png) | [![Spectrum study of the glass pair](plates/14.png)](plates/14.png) |
| Launch light towards the specimens and measure where it lands. Look to the right of the sphere’s foot for a concentrated image of the round lamp. [Record](receipts/13.json) | The wavelengths now bend by different amounts. Look through the right limb of the sphere. Colour bands accompany the magnified strip source. [Record](receipts/14.json) |

| 15 · Photography | 16 · Convergence |
|:---|:---|
| [![Photography study of the glass pair](plates/15.png)](plates/15.png) | [![Convergence study of the glass pair](plates/16.png)](plates/16.png) |
| Open a circular pupil of radius 0.018. Different paths from the same point on the focus plane now meet different parts of the glass. [Record](receipts/15.json) | A longer 1080p exposure with more wavelengths, a finer receiver grid and 128 million forward launches. The fine coloured flecks show where estimation remains difficult. [Record](receipts/16.json) |

## Reading the measurements

*Convergence* took 179.24 seconds with 16 camera samples per pixel and 16 bands of light. A sample that needs separate paths through glass follows eight interleaved bands. The camera and illumination passes counted 2,995,712,245 path segments together. The light pass reported 96 inconsistent medium transitions. Later contact tests led to a more stable solver.

*Still water* is a separate 3,840 × 2,160 exposure. It followed all 24 bands at each of 24 camera samples per pixel. The recorded calculation took 3,790.11 seconds. A repeat investigated two close surface crossings and changed two linear pixels. Both display PNGs agree byte for byte. The report explains the remaining approximations, including the finite path length, smoothing of concentrated light and the hypothetical glass.

OpenAI Codex made substantial contributions to the experiments, implementation, tests and written account under human direction. The renderer calculated the scene images. See the [AI disclosure](../../docs/AI_DISCLOSURE.md) and the data attribution in **docs/Spectrum.md** inside the distribution.

[Continue to Volume III · From Light to Motion](../volume-iii/README.md)
