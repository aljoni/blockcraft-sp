# Verifying OpenSP from source

The verification target is OpenSP Cinema 0.4.0. Use a fresh source checkout so the Makefile cannot reuse generated files from another compiler. Keep the release manifest, cinematic tape and input fixtures under version control. The checks do not require a film, frame archive, BIOS dump, personal save, display server or connected cartridge.

## Tools

Use an Apple silicon Mac with Apple command-line developer tools, Python 3.9 or later, Make and the system shell, tar, curl and shasum. For exact ROM comparison use the release compiler versions in [Dependencies](Dependencies.md), including Apple Clang 21.0.0 and LLD 18.1.6 via Zig 0.13.0. The original authoring interpreter was Python 3.9.6. For the mGBA tests use the GBA-only static 0.10.5 build with matching headers. The project scripts verify SHA-256 archive pins and prepare tools within each checkout. They do not change shell profiles, use administrator privileges or install global packages.

Run these commands at the development root. The first two commands need network access unless you have placed the pinned distribution archives at `.local/zig.tar.xz` and `.local/mgba.tar.gz`. With trusted, previously prepared copies of the pinned Zig binary and mGBA library plus headers, skip those two commands.

```sh
sh tools/linker.sh
sh tools/mgba.sh
sh tools/verify-source.sh
```

The workflow first runs `python3 -IB tests/readme04.py` on the current documentation. The verification script invokes one Make job at a time. Its working products go in the local build directories and the root-level cartridge files. Use a checkout path without spaces. It fails on a broken build, incorrect cartridge header, mismatched content pack or reel, failed regression, incorrect state or differing replay outputs. The hosted compiler can change as runner images evolve. Routine checks log both cartridge SHA-256 values and require the 12 pack hashes and the OSC4 reel to match the release. A routine pass does not certify byte-identical ARM binaries.

## Exact release rebuild

The historical tag predates the infrastructure scripts. Retain the absolute path to the development script and run it from a **separate fresh checkout of the release**. This leaves your development checkout on its working branch.

```sh
driver="$HOME/Developer/OpenSP/tools/verify-source.sh"
cd /path/to/fresh/OpenSP
git switch --detach cinema-0.4.0
git rev-parse HEAD
sh tools/linker.sh
sh tools/mgba.sh
sh "$driver" --release
```

The driver takes the engine, Makefile, baseline manifests, compiler and fixtures from its working directory. It adds a source-only test harness from the development checkout. The release option runs the tag's own validator, including the base game, unpopulated bank and final cartridge. The archived 2 MiB Cinema ROM SHA-256 is `2ea2a4ba66f99878ad076087b3559e65f1b505b7c4aacb0beed676fbb5d31827`. If the archived cartridge is available locally, `cmp OpenSP-Cinema.gba /path/to/OpenSP-Cinema-0.4.0.gba` additionally compares every byte. Do not update a checksum simply to clear a failure. Record the compiler, linker, commit, first differing output and both hashes before investigating.

## What passes mean

- **Native reference tests** exercise world generation, movement, save rules, lens arithmetic, the mod compiler, virtual machine and terrain import on the host CPU. The ARM fixtures compare restoration and ray traversal under emulation. These functional checks are independent of real-time performance measurements.
- **Real-time gameplay** advances the simulation on the console. The headless tests execute the game with recorded keys, verify a bounded controller replay from `reports/World.events`, check synthetic save recovery and exercise photographic cancellation.
- **Offline photographic development** holds a simulation instant while the cartridge works on the image. Its processing time is separate from elapsed gameplay time. The automated workflow does not commission photographic output.
- **Accelerated emulation** executes the GBA cartridge in mGBA. The authoring and rejection tests include incorrect frame ranges and damaged reels. The replay check starts two fresh workers sequentially. One seeks directly to frame 12599. The other pauses at 2099 and 5930 for Preview draws before reaching 12599. Both must reproduce all five recorded group checksums for each of 12,600 ticks in `cinema/ticks.bin`, finish with 354 edits and match the final canonical state and native Preview buffer byte for byte. Temporary output is confined to the test checkout. Wall-clock fast-forward speed does not measure console performance.
- **Physical qualification** remains a separate [SP and EverDrive checklist](Hardware04.md). A green workflow cannot qualify input, display, save mapping, physical timing or power behaviour on the actual cartridge.

## Automated scope

[Source verification](../.github/workflows/source.yml) runs only in `aljoni/blockcraft-sp` on pushes to the current default branch or by manual dispatch. Forks, tag pushes and pull request events do not run this job. Dispatch only on a reviewed branch. Treat build logs as public. The macOS 15 arm64 runner has one job with a 12-minute cap, read-only repository permission and checkout pinned to a commit. A newer run on the same ref supersedes an older run. There is no scheduled production, upload, public deployment, persistent credential, storage secret or private SSH key requirement. No user SSH configuration is applied on the runner.

The optional historical production suite needs its own private comparison ROM and capture archive. Source verification replaces those asset comparisons with deterministic checks against the committed tape and independent Preview observations. It does not claim to have reproduced the original film, the full exposure series or cross-version SRAM round trips. Keep long exposure and film tools outside automatic CI. Run them only as a separate, explicitly authorised manual task.

## Research R1

The [separate build and numerical checks](../lab/README.md) use the same pinned tools. The [exposure register](research/Report.md#exposure-register) contains the measured timings and cartridge checks. The [manifest](research/manifest.json) includes the 27 archived exposures. The 11 Plate rows alone form the published totals. The additional Proof, Study, Print and Auto settings support comparisons.

Run `python3 -IB tests/research01.py` to check the published photographs, receipt totals and provenance locally. The regular documentation check invokes it as well. For an exact ROM comparison use the pinned build and the digest in the lab guide. No physical qualification of R1 is implied by a passing run.
