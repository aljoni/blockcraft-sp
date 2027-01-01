# Contributing to OpenSP

Start with the [playable cartridge](README.md#getting-started) or [write a mod](README.md#create-your-first-mod). For a bug report include the revision or ROM SHA-256, emulator version or hardware model, seed, installed packs, exact buttons and the first unexpected result. A Cinema report benefits from the frame number, preset and both receipt codes. Use synthetic saves. Follow [SECURITY.md](SECURITY.md) for sensitive reports.

## A small, repeatable change

1. Branch from current main. Keep one change per review and preserve the original licensing and notices.
2. Use the [documented tools and bounded tests](docs/Verification.md). Include a minimal fixture and distinguish native references, emulator measurements and physical results.
3. For a rendering change compare matched camera poses and world states. Report changed images per second and GBA cycles separately from wall time. Explain any checksum change. Avoid changing reference data to hide a regression.
4. For a mod, describe its permissions and resource bounds. Include its editable source. Keep generated packs, ROMs, saves, local configuration, video, frame dumps and release archives out of commits.
5. Inspect `git diff --cached --check` and the staged paths. Supply the validation commands and any known limitations with the change.

The source distribution is under [Apache 2.0](LICENSE). Contribute only work you can license. Disclose substantial AI assistance and independently check generated code. Keep heavy photographic or production runs manual and separately authorised.
