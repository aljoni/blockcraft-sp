# History and provenance

## How to read this graph

The public alpha has two original commits. The public release tag [v0.1.0-alpha](https://github.com/aljoni/blockcraft-sp/releases/tag/v0.1.0-alpha) remains at `e41206eab3edf0fee91ec452befa949ff28ba3fb`. Its downloadable archive and original ROM remain available with that release. The current source tree excludes generated downloads. Use the release links for binaries.

There were two distinct local lineages. Four early prototype commits survive as independently tagged source history. A separate licensed alpha import leads through Mod Loader, Scripting, World & Optics and Cinema. The licensed import was compared with the published alpha archive. All 148 retained files agreed. The archive SHA-256 is `85261dad26bf1faec15dc86127b3a876b2bf48a3fb7e5f2bddb9d9a446e993f4`. This relationship is evidence of shared source, not a Git parent.

The integration merge `2651e1d9442de499aadea83fe397737d098f90f5` has the existing public alpha as first parent and the Cinema source line as second parent. It keeps the Cinema source tree. No earlier public commit or tag was replaced. There is no inferred parent between prototypes and the licensed import.

## Source export policy

The unpublished histories included generated ROMs, historic media and bulk experiment outputs. Complete original commits and refs were preserved in verified private bundles before export. The tables give the mapping from those original object IDs to the public source-only commits. Each export retains the source files, authorship, timestamps, message, parent order and branch topology and adds an Original-Commit trailer. This changes commit IDs. Each retained tree entry was checked by mode, name and blob ID. Reports may refer to original IDs, files in a private qualification archive or historical tooling. Follow the current [verification guide](Verification.md) for the standalone source distribution.

The milestone tags identify the corresponding source snapshots. Their historical README files predate this documentation and can refer to omitted local media. Use [the current guide](https://github.com/aljoni/blockcraft-sp#readme) for supported instructions and downloads. The release checksum still identifies the original cartridge byte for byte.

## Prototype history

| Milestone | Original commit | Source commit |
|---|---|---|
| trials | `359533becd5d3aa949336bedc51d6d4b95b39f5c` | `8508c6a9bf349bfc84cd19aed93164d877c0c7aa` |
| sandbox | `1c6d27ce37ed976e631cad3350db8e0b01ee3a07` | `81576dec2e8eb11f963ab1756ba555b3044f36d5` |
| darkroom | `36aeb3f14de4901e4465ba05ab27ffa4f28300b1` | `15943e57d8a3029724947c1ae49c0a1b3e7b6e22` |
| estuary-rc1 | `30ac7b18f90d1033a1111dfde678705215f46e48` | `0dcbed1216687e896aa8888c8024e88be0994988` |

## Licensed source through Cinema

| Milestone | Original commit | Source commit |
|---|---|---|
| licensed-alpha-source | `eaca8127996238445676a90e0e90a7500c727ba4` | `89ee76ccd8ad466fefc0d147ed2dfb47a9895ff0` |
| mod-loader-0.1.0 | `fac3bfe294096e211277c66cadcbaef4d0e4eae8` | `2ef9d4658f8237b918b090908d6712424e8f90af` |
|  | `d0e81d317b0d90732cac4ed7d6852bc45601c057` | `5c9db06b2b5d9f4cefe5dd811a191075dfed4e82` |
| scripting-0.2.0 | `b9170e82b23855eb98dd92c7c08e5011821acf9a` | `91f108d51755de85dcb9e0c73ab44d439a723ec3` |
|  | `c81c6bd77f20d9967396fb8cebdcc87a6fc3e01f` | `ebb7506e4dd941a8a0ce9adcb67833aea88d6cf8` |
|  | `e190ee4e7e0026fd30812a4a233047b9b45d8bd4` | `e6190604d56d9878b61d8c12c15973bef5284c9f` |
|  | `11b401ca0be75a4f39b478de3d4bfac1538ce19e` | `64e439937fbc602082fb956fc6a0bc6cce828267` |
|  | `7b765ec223f1e115ddc22641724227a86ba95c55` | `6536411d5b2929f9ca242d38c3eb76a61a816214` |
|  | `5da67db3a07c899dc7b9dac0b4011490cd72e8d8` | `4eb5cbb1596318c65922d7a59402256b39b6e71d` |
|  | `58d630a6139fa1ed62a38c314fe88cf392dd3d4f` | `0bfd0a45861564deeaf7809f4756b77026cc5427` |
| world-optics-0.3.0 | `2bd9e6df5fdd8214de7e79f7b4991b7da72be37f` | `1e648a56af268b34453b65dea56c3172e4253e79` |
|  | `ec6397cb863adfc0ae7610d8062c4b11e0acbd6d` | `90c16820c17a79fe48a17e8c091491ae5368d691` |
|  | `4e64353be5f63a00b78412c1c04f0f5eeaf324d5` | `8bbb585430e7e22a93c46177f6b24dc3fd8d5f3a` |
|  | `301ec49582f7346a1e12e76d3a974f80b072085a` | `6138599a14242a009c3a178e04dd3a634f512f05` |
|  | `eb6ee1c05ee98f7137a8cdb9385960326e60a63c` | `074b267dac006d2ae8c577bef1a0fa75b00b5e42` |
|  | `1c5181f8718b6bd5435381895998ee7aca21af1c` | `8c9506a254ca410e7e41f9c6af2cb8561d3a369d` |
|  | `0461ec744aeee5154d416654765e15c901c36852` | `264163fa34ad0e2cbc58fc4367488f7766633782` |
|  | `62d356a729fc6566a0576d96271b55493f5f3c44` | `b42095baeb043ba7449a6631b78c9255089ed701` |
| cinema-0.4.0 | `55feeefe8065ea72e194c2f16848821e891c5555` | `fc8d4465ccd8c9b66dd043dcda25ed57fad4b140` |

## Beyond the Voxel R1

The original four lab commits branched from the private Cinema base `55feeefe8065ea72e194c2f16848821e891c5555`. The table below maps them onto its published source counterpart `fc8d4465ccd8c9b66dd043dcda25ed57fad4b140`. Each exported lab tree matched the original Git tree ID. The export preserves author names, dates, order and subjects and uses the existing public no-reply address. The original commits and annotated tag remain in a private recovery bundle. This avoids publishing private contact information, historic media and generated files from that ancestry.

The merge into main keeps the published game line as its first parent. The public tag `beyond-the-voxel-r1` includes the subsequent publication materials and the independently buildable lab. The [release](https://github.com/aljoni/blockcraft-sp/releases/tag/beyond-the-voxel-r1) uses a newly assembled, audited archive. Its cartridge and original framebuffer data are unchanged.

| Change | Original commit | Public source commit |
|---|---|---|
| Build a separate ARM optical lab with analytic solids, a gridded Klein immersion and progressive RGB555 exposures | `67ff16951c872b8cd26a48d16be3fdae05a354e4` | `586d403163d97381c0c00055c70dc06a78388575` |
| Check intersections, glass transport and exposure recovery against numerical probes and mGBA framebuffers | `ce672d4f10dcf364db6ca316a2dbe1ae93c850b0` | `f4735a8cb8e9f1bd06272fd92c8ed39a60b88509` |
| Exercise controls across exposures and cross-check adaptive sampling in pixel-major order | `3a693b71de04fb226af0dcc1044ae353e23e5f0a` | `23146fb328d73d5558f94dc4233fc591cd8a2f74` |
| Document the optical model and build an offline gallery from verified cartridge receipts | `85dad8865aa194fb1f2d1b0c6d2f89fdfb2751a1` | `a60992232ff836a9a67fbcd3dd3eac81d2641547` |
