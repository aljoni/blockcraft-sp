# Reading a photograph from the cartridge

The research ROM computes the photograph in Mode 3. The host drives the keypad, times the emulation, saves progress and reads video memory. All native pixel values come directly from the emulated GBA. There is no desktop renderer in this capture path.

## First exposure

Use the repository's mGBA 0.10.5 core and its matching headers in `.local`. On the macOS toolchain, run these commands in the repository root.

```sh
make -f lab/Research.mk build/Beyond.gba build/labgrab
python3 -IB lab/expose.py build/Beyond.gba 0 0 build/review/first
python3 -IB lab/expose.py build/Beyond.gba 0 0 build/review/first --verify
```

The two numbers select a scene from `lab/scenes.json` and an exposure preset, both starting at zero. The cartridge menu numbers the scenes starting at **01**, so command-line scene 0 selects that entry. Presets 0, 1, 2, 3 and 4 select Proof, Study, Print, Plate and Auto respectively. Auto takes 24 samples everywhere, then adds 104 at each selected pixel. Use a different output prefix for each new run. An existing receipt causes verification of the previous result. No second rendering happens under that prefix. The read-only `--verify` command works with archived images and the corresponding ROM without the worker executable.

At cold boot the worker selects a scene with Right, a preset with Up and starts with A. It uses mGBA's built-in start-up support. It opens no external BIOS or save and disables emulated cartridge saves. The default path skips most host screen presentation to save work. The GBA processor, frame timing and memory writes still run. Use `--full-lcd` on a second prefix to exercise mGBA with presentation enabled. Both paths read the same region of GBA memory.

### Files to keep

| Suffix | Meaning |
|---|---|
| `.rgb555` | Exact row-major framebuffer, 38,400 little-endian words, 76,800 bytes |
| `.png` | Lossless native view, 240 × 160 |
| `-4x.png` | 960 × 640 inspection view, each native pixel repeated four times in both directions |
| `.json` | Receipt including ROM and worker SHA-256, scene and image checksums, sample cap, ray counts, timing, stack watermarks, 32 telemetry words and file hashes |

The host reads `0x06000000` through `0x06012BFF` once the ROM reports a completed exposure. Red occupies bits 0–4, green 5–9 and blue 10–14. The high bit must be clear. Each five-bit channel `q` becomes `(q << 3) | (q >> 2)` for PNG export. This fills 0–255 and preserves the five source bits. There is no interpolation, colour grading, sharpening, denoising or display simulation.

Both worker and archivist check the native image against the ROM's 32-bit checksum. Start at 2166136261. For each 16-bit pixel in order, XOR the accumulator with the whole pixel word, multiply by 16777619 and retain the low 32 bits. This differs from byte-wise FNV-1a. The receipt also carries SHA-256 over the unaltered 76,800 bytes. Verification checks complete sample counts, telemetry, the three image files and uncompressed PNG rows. A receipt marked `verified` records these local integrity checks. A second independent exposure is needed for a repeatability claim. Hardware qualification requires a separate physical run.

## Recovering a long exposure

```sh
python3 -IB lab/expose.py build/Beyond.gba 0 0 build/review/second --stop-at 32
python3 -IB lab/expose.py build/Beyond.gba 0 0 build/review/second --pause-at 16 --compare build/review/first
```

The first command exits after saving a core state. The second launches a fresh process and resumes from that state. It then checks the cartridge's B pause, waits for 36 refreshes with a frozen primary sample counter, presses A to continue and compares the completed exposure with the first run. The stop and pause offsets apply to the current invocation. Pick small offsets for inexpensive exposures.

Every 8,192 active emulation refreshes by default, the host writes a local `.checkpoint`. Set `--checkpoint-every 1024` for shorter intervals. An interrupt such as Ctrl-C asks the worker to finish the current refresh and save. Run the same command again to resume. A forced termination can lose work since the last completed checkpoint. The host estimates the time left from the completed primary sample fraction and observed wall time. A reflective region may take much longer per sample than the sky.

A checkpoint contains a 64-character hexadecimal SHA-256 of the remaining bytes, one line of JSON and a binary mGBA state. Recovery checks the digest, ROM and worker identities, scene, preset, presentation mode, state size and restored telemetry. Use the same binary builds for recovery. These files are private, local emulator states. Only resume states you created. A checksum catches accidental damage but does not authenticate the sender. Never install these files as cartridge saves. A physical GBA has no access to the host checkpoint system.

Writes use a temporary file, flush, file sync and rename in the destination directory. The JSON receipt comes last. Each prefix has its own advisory `.lock`. Leave this empty file in place for the lifetime of the job. The last checkpoint is retired after the receipt and image files verify. If no valid checkpoint or receipt is available and partial images remain, the tool refuses to overwrite them. Retain the old prefix for diagnosis and choose a fresh one.

## What the clock measures

The ROM counts active exposure refreshes from just before the light pass through restoration of the image beneath the progress bar. Initial setup, manual pauses and the final image checksum loop are excluded. One refresh spans 280,896 clock cycles. Divide `exposure_refreshes × 280896` by 16,777,216 to obtain `gba_seconds`. The `emulated_cycles` field has refresh-level precision. These are emulated timings. They do not establish physical duration. `total_scans` also includes the menu, pauses and key presses where applicable. `host_seconds` measures the emulator session on the computer through receipt of the native buffer, including checkpoint overhead and excluding time offline and final PNG encoding.

At startup `src/boot.s` fills unused internal memory with a sentinel word. The host checks the untouched prefix of each stack. `stack_bytes` is the observed watermark within a 5,632-byte system stack and `irq_bytes` within a 408-byte interrupt stack. A touched bottom guard stops the capture. These high-water observations apply to the paths exercised. They cannot prove worst-case stack use.

## Repeatability test

```sh
python3 -IB lab/capture_test.py build/Beyond.gba
```

This launches independent normal, full-presentation and interrupted runs of the same exposure in a fresh `build/capture-check-*` directory. It requires exact agreement on native bytes, scene and ray counts. It also tests checkpoint identity mismatch, one-bit checkpoint damage and a changed pixel in a private copy. The deliberately damaged test files must stay out of the photographic archive.
