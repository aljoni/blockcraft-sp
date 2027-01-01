# Choosing the instruction layout

For these two handlers, use the two-byte stack format. It saved 10 and 34 bytes of program data respectively. In ROM the conditional handler beat the fastest tested register version by only 42 cycles per call. Compactness matters more here than that small timing difference. A larger, expression-heavy workload with reusable intermediate results could favour registers.

## What ran

Each stand-alone GBA ROM contains two ARM interpreters and the same four immutable test programs. The executable functions and fixtures are compiled separately without link-time optimisation. The stack interpreter reads a 16-bit opcode/operand pair. The register version reads a four-byte opcode, destination, source and second source or immediate. The stack has eight 32-bit slots, the register file has eight 32-bit slots and both have a 32-instruction watchdog. The streams are trusted fixtures. These small interpreters omit the production verifier, scheduler, APIs and diagnostics and must never be used to execute user packs.

* **Flip** loads a flag, XORs it with one, saves it and returns. Both encodings need five instructions.
* **Cycle** adds three to a counter. At 17 or above it resets the counter and toggles the flag. It then multiplies a running check value by 13 and adds the updated counter, wrapping at 32 bits. The register program reuses the counter in a local register. The stack program reloads it from state twice. The branch skips six instructions on five out of six calls. The streams hold 21 and 19 instructions respectively.

Each batch starts from `(0, 0, 7)`. A separate host C implementation checks all three final words after 511 calls. The ARM benchmark reads cascaded GBA timers 0 and 1 at the CPU clock, bracketing the batch once. Totals include call, loop and timer overhead. Interrupts remain off and there is no rendering, DMA or audio. The startup code leaves the emulator's default cartridge wait states unchanged. Program bytes stay in cartridge ROM, the 12-byte state lives in EWRAM alongside 256 bytes of test instrumentation, and interpreter scratch lives on the system stack. Only the placement of the interpreter code and the strategy for decoding a register instruction change.

## Results in mGBA

The two timing columns in each placement give mean emulated CPU cycles per invocation. Code size is the linked function symbol including its switch table. The last column comes from compiler stack-usage output and includes the 32-byte slot array. It excludes the caller.

| Decoder | Flip bytes | Cycle bytes | ROM flip | ROM cycle | IWRAM flip | IWRAM cycle | Code bytes | Stack bytes |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Stack, halfword | 10 | 42 | 799.14 | 2402.04 | 259.14 | 613.58 | 284 | 56 |
| Register, aligned word and shifts | 20 | 76 | 918.14 | 2476.94 | 290.14 | 639.20 | 280 | 56 |
| Register, byte fields | 20 | 76 | 891.14 | 2443.61 | 330.14 | 783.18 | 248 | 56 |

The register format stayed identical across both decoder tests. Apple Clang emitted one word load and unpacking operations for the explicit copy, but separate byte loads for the four struct fields. The smaller byte-field decoder won in ROM and lost in IWRAM. Moving these tiny interpreters to IWRAM buys more speed than changing their format, at the cost of room for other hot functions. The IWRAM builds also include 16 bytes of shared ROM call thunks for the pair. An occasional timer handler has little reason to displace rendering code based on these results alone.

These are emulator microbenchmarks. Actual engine call cost, frame time, stack headroom and hardware behaviour require separate measurement. Both prototypes use the same small vocabulary. Fused operations, packed register indices and allocating temporaries in actual CPU registers are outside this comparison.

## Reproduce

With the project's local mGBA 0.10.5 build, Clang and Zig 0.13.0 linker available, run from the repository root on macOS.

```sh
sh tests/dispatch/run.sh
```

The script writes only benchmark artefacts under `build/dispatch/`. The emulator uses a synthetic in-memory save buffer. The bare benchmark ROMs do not display anything. Two serial runs on this build produced identical logs. The raw linker sizes are hexadecimal.

```text
Apple clang version 21.0.0 (clang-2100.5.3.3)
rom
VMA 08000000 LMA 08000000 file 1732 memory 1732
VMA 02000000 LMA 02000000 file 0 memory 268
ID 2OSP / SRAM_V113 offset 00000164
header OK, complement 38, 32768 bytes, SHA-256 fb106dfa67af6587b57b8d8814a928282a85de73d0ec4da5de6d3ed7a4102e64
 80003f8  80003f8      11c     1                 stackRun
 8000514  8000514      118     1                 registerRun
tests/dispatch/interpreters.c:9:stackRun	56	static
tests/dispatch/interpreters.c:29:registerRun	56	static
flip  stack    10 bytes,  408363 cycles / 511 =  799.14, final state 0 1 00000007 PASS
flip  register 20 bytes,  469172 cycles / 511 =  918.14, final state 0 1 00000007 PASS
cycle stack    42 bytes, 1227440 cycles / 511 = 2402.04, final state 3 1 6e49e7cf PASS
cycle register 76 bytes, 1265715 cycles / 511 = 2476.94, final state 3 1 6e49e7cf PASS
iwram
VMA 08000000 LMA 08000000 file 1184 memory 1184
VMA 03000000 LMA 080004a0 file 564 memory 564
VMA 02000000 LMA 02000000 file 0 memory 268
ID 2OSP / SRAM_V113 offset 00000164
header OK, complement 38, 32768 bytes, SHA-256 0a3839fa8e18cd4d294d20c2877a5e0304715ecd071d16f80de5be094549521a
 3000000  80004a0      11c     1                 stackRun
 300011c  80005bc      118     1                 registerRun
tests/dispatch/interpreters.c:9:stackRun	56	static
tests/dispatch/interpreters.c:29:registerRun	56	static
flip  stack    10 bytes,  132423 cycles / 511 =  259.14, final state 0 1 00000007 PASS
flip  register 20 bytes,  148264 cycles / 511 =  290.14, final state 0 1 00000007 PASS
cycle stack    42 bytes,  313541 cycles / 511 =  613.58, final state 3 1 6e49e7cf PASS
cycle register 76 bytes,  326632 cycles / 511 =  639.20, final state 3 1 6e49e7cf PASS
rom-bytes
VMA 08000000 LMA 08000000 file 1700 memory 1700
VMA 02000000 LMA 02000000 file 0 memory 268
ID 2OSP / SRAM_V113 offset 00000164
header OK, complement 38, 32768 bytes, SHA-256 9916a1f0ab5364589e5255a05d65cdb5802e839636ee8123613763d086e2ccdb
 80003f8  80003f8      11c     1                 stackRun
 8000514  8000514       f8     1                 registerRun
tests/dispatch/interpreters.c:9:stackRun	56	static
tests/dispatch/interpreters.c:29:registerRun	56	static
flip  stack    10 bytes,  408363 cycles / 511 =  799.14, final state 0 1 00000007 PASS
flip  register 20 bytes,  455375 cycles / 511 =  891.14, final state 0 1 00000007 PASS
cycle stack    42 bytes, 1227440 cycles / 511 = 2402.04, final state 3 1 6e49e7cf PASS
cycle register 76 bytes, 1248686 cycles / 511 = 2443.61, final state 3 1 6e49e7cf PASS
iwram-bytes
VMA 08000000 LMA 08000000 file 1184 memory 1184
VMA 03000000 LMA 080004a0 file 532 memory 532
VMA 02000000 LMA 02000000 file 0 memory 268
ID 2OSP / SRAM_V113 offset 00000164
header OK, complement 38, 32768 bytes, SHA-256 bc4909e5c49e432519ca87f8edd42b894094a4ee29db061b0aee8d602a67a53b
 3000000  80004a0      11c     1                 stackRun
 300011c  80005bc       f8     1                 registerRun
tests/dispatch/interpreters.c:9:stackRun	56	static
tests/dispatch/interpreters.c:29:registerRun	56	static
flip  stack    10 bytes,  132423 cycles / 511 =  259.14, final state 0 1 00000007 PASS
flip  register 20 bytes,  168704 cycles / 511 =  330.14, final state 0 1 00000007 PASS
cycle stack    42 bytes,  313541 cycles / 511 =  613.58, final state 3 1 6e49e7cf PASS
cycle register 76 bytes,  400205 cycles / 511 =  783.18, final state 3 1 6e49e7cf PASS
```
