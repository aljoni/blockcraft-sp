# From Light to Motion

**Volume III · Early camera study · Apple M2 Max**
[Download the interactive preview](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/OpenSP-Research-Volume-III-Preview.zip) · [Check the download](https://github.com/aljoni/blockcraft-sp/releases/download/research-volume-ii/SHA256SUMS)

![A five-position camera test. The opening in the glass neck widens while the reflected studio moves across the sphere.](orbit.gif)

The sphere, bottle, table and lamps stay in place. Move the camera towards the warm end of the studio and the opening in the neck widens. Follow the reflection of the curved rim inside the sphere. It moves at a different rate from the rim itself.

**Five original poses** · [15°](plates/15.png) · [10°](plates/10.png) · [0°](plates/0.png) · [−10°](plates/-10.png) · [−15°](plates/-15.png)

The GIF plays the five low-cost 480 × 270 tests and retraces the intervening three poses at four frames per second. Its limited palette changes the colours. The links open lossless originals. The camera path selected for the main experiment runs from +14° towards −14°. The complete 120-view film and its final evaluation are outside this preview.

## One instant, two ways of spending the same budget

[![Frame 060, the native reference at the original camera position](plates/A.png)](plates/A.png)

The camera returns to the viewpoint of [Convergence](plates/convergence.png) at frame 060. This new reference includes the later fixes to the glass intersection calculations. Open **index.html** in the extracted download to drag the divider across the same location in two versions.

| Frame 060 | Input | Camera positions per pixel | Camera pass | PSNR | SSIM |
|---|---:|---:|---:|---:|---:|
| [A · Native reference](plates/A.png) | 1920 × 1080 | 16 | 167.31 s | Reference | Reference |
| [C · Temporal upscale](plates/C.png) | 960 × 540 | 16 | 46.70 s | 28.10 dB | 0.95074 |
| [D · Native denoising](plates/D.png) | 1920 × 1080 | 4 | 42.20 s | 31.34 dB | 0.96866 |

Both alternatives start at 8,294,400 camera positions. Each uses the preceding photograph to estimate colour where the two views agree. Paths through glass visit eight of sixteen interleaved spectral bands at a time, covering the full set in pairs. The camera times exclude reconstruction, output and common illumination. Eight CPU threads ran the camera calculation locally. Other tests sometimes ran concurrently.

Higher values in the last two columns indicate closer agreement with A in displayed colour and brightness structure respectively. D kept the fine rim clearer here. This single view cannot tell us how steadily it will move. One C sample encountered an inconsistent transition through the glass and was resampled with the same band group. The [measurement record](measurements.json) includes the comparison and that retry.

A lighting grid on the table can be calculated in the table’s own coordinates. Its mirror image and all the paths through the glass depend on viewpoint. Testing reuse throughout the orbit and evaluating the cost of a longer film remain part of the ongoing investigation.

OpenSP Research used substantial AI assistance from OpenAI Codex in the design, implementation, testing and writing. The native numerical renderer supplied all scene samples. Reconstruction combines measured samples from nearby exposures. No generative imagery or synthetic intermediate poses were used. This study uses Apple Silicon. The original handheld experiments have their own measurements.

The preview is a viewing edition. The completed Volume II download includes its renderer, tests and build instructions. This early study remains separate from the eventual versioned Volume III release. The GIF can be regenerated locally from its five PNGs with FFmpeg and `sh build-gif.sh`. Original project code is licensed under Apache 2.0.
