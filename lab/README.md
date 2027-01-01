# Beyond the Voxel

**OpenSP Research R1 · 1 January 2027** · [Download Beyond.gba](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond.gba) · [Plate gallery](../docs/research/README.md) · [Measurements](../docs/research/Report.md)

Launch **Beyond.gba** in mGBA. Allow a few seconds for the first rows to appear. For a first look, leave **Tidelight** on **Proof** and press **A**. At normal clock speed that takes about 46 seconds. For the finished plate, press **Up** three times from Proof and press **A**. A complete exposure can take hours. There is no sound, network access, file browser, cartridge save or direct SD support.

| Control | Function |
|---|---|
| Left / Right | Select a composition. The menu numbers start at 01. |
| Up / Down | Cycle through Proof, Study, Print, Plate and Auto. |
| A | Expose the selected view. |
| Select during an exposure | Hide or restore the progress strip. Time remaining is an estimate. |
| B during an exposure | Pause. A resumes, a second B discards the exposure and returns to the menu. |
| Select on the finished image | Toggle the scene ID, framebuffer check and exposure seconds. |
| B on the finished image | Return to the menu. |

The four uniform settings take 1, 4, 24 and 128 primary samples per pixel. Auto starts with 24 and continues to 128 where the first measurements disagree. All settings use the same lens, geometry and light paths. The first scan of a longer exposure has the same samples as the Proof. The progress strip covers 12 rows, preserved in memory and restored when the image is ready.

**Keep power applied.** The physical cartridge target stores everything in volatile memory. Pause is safe while powered. A reset or loss of power loses the picture. The emulator worker can resume from a verified local snapshot. Do not copy its checkpoint onto a cartridge. This build has been tested under emulation only. No physical exposure is commissioned.

## Building the research target

Use the root of the OpenSP research source tree. The default Makefile and root checksum list cover Cinema. This target has its own link layout, boot identity and menu. The research source descends from the [Cinema 0.4.0 source export](../docs/History.md).

The recorded build used Apple Silicon, Apple Clang 21.0.0 (clang-2100.5.3.3), the LLD linker supplied with Zig 0.13.0, Python 3.9.6 and Make. The optional emulator tests use the project's mGBA 0.10.5 headless build. The Python tools use standard-library modules only. See [tools and licences](../docs/Dependencies.md), [NOTICE](../NOTICE) and [Apache 2.0](../LICENSE). The fixed cartridge boot field is inherited from the original packer. The emulator, models from third parties, proprietary SDKs and BIOS files are absent from the cartridge. The geometry here is generated from the supplied descriptions.

In a clean extraction on an Apple Silicon Mac with command-line tools installed, obtain the linker with the existing checksum-pinned helper. Skip acquisition if the tool is already staged locally.

```sh
sh tools/linker.sh
make -f lab/Research.mk lab
shasum -a 256 build/Beyond.gba
```

The reference image is 1,048,576 bytes. Its SHA-256 is `fe6ca237032121c8f24c4cd27c9287b3a2e020331d4c06d3b53adda0b7fae6c7`. For a compatible external LLD, set `LDARM=/path/to/ld.lld` on the make command. The outputs of different compiler versions may differ. The toolchain paths are outside Git. In a new build directory the shared build rules may generate Cinema tables as dependencies. Only the research kernel, shared boot, division and memory helpers are linked into this ROM.

## Capture and verify

The optional helper downloads and compiles the pinned emulator core if needed. It does not access hardware. In an offline build stage the matching headers in `.local/mgba-0.10.5/include` and the library at `.local/libmgba.a` instead.

```sh
sh tools/mgba.sh
make -f lab/Research.mk build/labgrab
python3 -IB lab/expose.py build/Beyond.gba 0 0 build/first
python3 -IB lab/expose.py build/Beyond.gba 0 0 build/first --verify
python3 -IB lab/capture_test.py build/Beyond.gba
```

The first proof gives scene **6ADB1C43** and pixels **C8C025D9**. Under the headless worker, a snapshot is taken every 8,192 display refreshes by default. Repeat the original command after an interruption. Choose a new output prefix to calculate a second copy. [Capture and recovery](capture.md) covers control inputs, provenance, byte order, integrity, timings and the limits of the test.

| Menu | CLI scene | Title | Study |
|---:|---:|---|---|
|01|0|Tidelight|Polished sphere, glass torus, evening light|
|02|1|The Fold|Opaque Klein immersion|
|03|2|Veil|Two-sided translucent Klein immersion|
|04|3|Mercury|Repeated reflections, stretched sphere|
|05|4|Prism|Glass wedge, internal reflection|
|06|5|Gyre|Metal torus, inside curvature|
|07|6|Marble|Procedural veining below the surface|
|08|7|Darkroom|Wide aperture and distant lamps|
|09|8|Fire on Stone|Focused transmitted light|
|10|9|The Sphere|A single reflecting surface|
|11|10|Colonnade|Capped cylinders and glass|

The second CLI argument after the scene is the preset index. Indices 0–4 follow the menu order. For example, these render the opaque and translucent surfaces at 128 samples each.

```sh
python3 -IB lab/expose.py build/Beyond.gba 1 3 build/opaque
python3 -IB lab/expose.py build/Beyond.gba 2 3 build/veil
```

Use [scenes.json](scenes.json) to study the lens and primitive definitions. The optical tables assume the supplied bounds, objects in air and an axis-aligned horizontal camera right vector. It is a closed research set. Changing the descriptions requires a rebuild and fresh numerical tests. The identity includes source bytes, so even a change to a comment in the hashed files can change scene IDs. Existing detached receipts should be kept with their exact ROM.

## Independent checks

Run from the same clean source root after the build. The last command exercises every sample of every uniform plate using host sanitiser instrumentation. It also checks Tidelight Auto in a different order. It exports only scalar measurements and checksums. It cannot supply images to the capture tool.

```sh
python3 -IB lab/solids_test.py --count 20000 --san --arm --out build/solids-results.json
python3 -IB lab/klein_test.py
python3 -IB lab/refraction_test.py --stress 100000
python3 -IB lab/path_test.py --passes 128 > build/paths.log
python3 -IB lab/path_test.py --read-log build/paths.log build/first.json
```

See [solids](solids.md) and [Klein geometry](klein.md) for the equations, bounds and independent reference tests. A 4-pass host run is available for a quick check. The [full download](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Beyond-the-Voxel-R1.zip) includes the archive of photographs, its measurements and a local gallery. To rebuild the gallery from archived exposures, run `python3 -IB lab/album.py /path/to/Beyond`. The folder should hold Beyond.gba and the photographs subdirectory with both Proof and Plate for each scene. It opens from disk without any service or connection.

For an extra control test, run `make -f lab/Research.mk build/panel-test` followed by `build/panel-test build/Beyond.gba`. This uses mGBA to exercise wraparound, cancellation, the receipt strip and two consecutive exposures in the same session. The raw panel files in build are only for diagnostic use.

To regenerate both reports and the gallery from an extracted release, run `python3 -IB lab/measure.py /path/to/Beyond`. The command checks every archived photograph against the ROM, raw bytes, exported PNGs and evidence/paths.log. The optional local UI test uses Node.js with no installed packages. Run `node lab/album_test.cjs /path/to/Beyond`.

To build the [single-file gallery](https://github.com/aljoni/blockcraft-sp/releases/download/beyond-the-voxel-r1/Gallery.html), use `python3 -IB lab/portable.py /path/to/Beyond Gallery.html` after generating the reports. Run `node lab/album_test.cjs /path/to/Beyond Gallery.html` to compare all embedded downloads against the archive. The photographs and comparison tools work offline. The two header links go to GitHub for the report and ROM.
