# OpenSP Cinema · Local production desk

Open **media/index.html** in a browser after extracting the package. Keep it beside the capture folders. The page reads a snapshot of the production records and links to ordinary local files. No server, network, browser extension or desktop renderer is needed.

## Review the film

* **Viewer** opens on a captured frame, favouring a view with several matching passes. The clock shows minutes, seconds, milliseconds and the zero-based frame number. Use the arrow buttons or keyboard arrows for adjacent **available** captures. In a sparse animatic those positions can be many timeline frames apart.
* Type any frame number in the transport and press Enter. An uncaptured position shows an empty viewer. The timeline slider instead snaps to the nearest capture. The numbered segments jump to each shot's first available frame. Green diamonds are named cues. The strip below follows the selected frame.
* Choose **1×** for native 240 × 160 pixels. Fit picks an integer zoom. On a small screen, scroll inside the picture when using a large magnification. These inspection views change only display size.
* **Matched frames** opens a side-by-side wipe. Choose two passes in View and Compare. Drag across the image or focus the divider and use the arrow keys. The left side is A. Only captures at the same frame with matching simulation ticks and world-state digests can be paired. If both records supply timeline hashes, those must also match. Gameplay can deliberately change the raster scale or view range.
* **Shots** shows cut boundaries and marker names. Click a still for a representative moment. Timing data opens the independent cue sheet.
* The frame panel links directly to the exported PNG, native buffer and record. Expand **Provenance** for SHA-256 values. The shorter state and RGB codes match the hexadecimal receipt on the ROM. They are separate from the SHA-256 digests.

## Verify an exposure on the cartridge

Use the same Cinema ROM, frame number and preset shown in the frame panel. At the title press **Select**. **Start** advances shots. **Left / Right** move one frame. **Select** chooses the decimal place changed by **Up / Down**. **L / R** select quality. Press **A** to reconstruct and expose, or **B** to cancel. **Select** on a finished frame shows the receipt. A frame without a built-in reference can still be compared manually against the desk.

## Monitor production

**Render queue** lists each run and the workers currently occupied. Select a run or filter by frame status, then click a finished frame. The completed count covers requested captures across all runs, including alternative qualities. It need not equal the number of frames in a finished film. GBA time sums the recorded emulated cycles of completed captures at 16,777,216 cycles per second. Worker time is wall time. ETA and throughput refer to individual runs and are estimates. The Verified flag comes from the producer's checks. The viewer checks record pairing, PNG headers and any supplied PNG digests. It does not repeat the producer's independent state and raw-buffer verification.

After changing the queues or relocating files, rebuild the local snapshot from the project root.

```sh
python3 -IB tools/dashboard.py media -o media/index.html
```

Select **Reload snapshot every 15 seconds** to see updates when the producer regenerates the page. This browser setting alone does not launch workers. The page remembers frame, comparison, magnification and selected tab in its URL fragment.

## Offline checks

Run `node tests/dashboard04.cjs` to exercise the embedded client script with temporary metadata and an existing project image in a separate test fixture. Run `node tests/dashboard04.cjs media/index.html` to check the packaged links, controls and matched comparisons. Both checks use a DOM shim. Neither measures desktop display colours or browser layout.
