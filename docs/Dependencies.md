# Tool and licence inventory

The cartridge is freestanding. It links the project's ARM startup and runtime and its own C objects. There are no third-party script packages, standard Lua sources, external BIOS files, SDK libraries, interpreted desktop code, downloaded media or emulator libraries in the ROM. The fixed boot interoperability field, inherited engine work and licence provenance are described in [NOTICE](../NOTICE). The original project and these changes are under [Apache 2.0](../LICENSE).

The development tools below remain external to both archives. They are listed to distinguish the licences on tools from those on the project. Scripts in tools/ check archive pins before extracting the optional linker or test core. Existing local copies were used for this qualification.

| Use | Version or distribution | Terms |
|---|---|---|
| Desktop compiler, art generator, packager, PNGs and tests | CPython 3.9.6 standard library including zlib | [PSF and bundled notices](https://docs.python.org/3/license.html), [zlib licence](https://zlib.net/zlib_license.html) |
| Native and ARM builds, host sanitizers | Apple Clang 21.0.0, macOS command-line tools and system frameworks | Apple developer tool terms for packaged tools and SDK, [LLVM Apache 2.0 with LLVM exceptions](https://llvm.org/LICENSE.txt) for upstream LLVM components |
| ARM linking | LLD 18.1.6 via Zig 0.13.0 for macOS arm64 | LLVM terms above, [Zig MIT](https://github.com/ziglang/zig/blob/0.13.0/LICENSE) |
| Build and private history | GNU Make 3.81, Git, system shell, archive and checksum tools | [Make](https://www.gnu.org/software/make/) 3.81 GPL v2 or later, [Git GPL v2](https://git-scm.com/about/free-and-open-source). System tools remain under their distribution terms |
| Optional headless tests | [mGBA 0.10.5](https://github.com/mgba-emu/mgba/tree/0.10.5), reduced ARM/GBA core linked only to host tests, with macOS CoreFoundation | [MPL 2.0](https://github.com/mgba-emu/mgba/blob/0.10.5/LICENSE), bundled [inih](https://github.com/mgba-emu/mgba/tree/0.10.5/src/third-party/inih) BSD 3-clause and [blip_buf](https://github.com/mgba-emu/mgba/tree/0.10.5/src/third-party/blip_buf) LGPL 2.1 |
| Optional silent screenings and masters | FFmpeg and ffprobe, libx264 and libx264rgb | Local build reports GPL v3 or later via ffmpeg -L. [FFmpeg licensing](https://ffmpeg.org/legal.html), [x264 GPL](https://www.videolan.org/developers/x264.html) |

The [Lua manual](https://www.lua.org/manual/5.4/) is a language reference only. The parser, assembler, verifier, VM and examples were written for OpenSP. Cinema disables game sound. Each master and screening is silent. The two screening cards use CoreGraphics and CoreText with system fonts. No font files ship with the game. The historical trailer in the original notice is a separate work and is absent here.

The 0.3 gallery and 0.4 dashboard have optional interaction tests using only built-ins in Node.js 24.22.3 (MIT and [bundled component notices](https://github.com/nodejs/node/blob/main/LICENSE)). The gallery itself is offline HTML, CSS and JavaScript. Terrain conversion uses the Python standard library. No new third-party code or imagery is embedded in a pack.
