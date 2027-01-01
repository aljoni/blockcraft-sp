# Cinema · Fast restoration without changing the save

In the old Tides workload, putting water back could cost more than an entire display refresh. The new version can usually recover the original material from one correctly tagged word. The expensive case is still possible when a cell falls out of the cache and its edit sits at the head of a long list.

## Measurements

These are headless mGBA measurements in GBA cycles. The [log](EditIndex04.txt) compares 0.3.0 with two isolated engineering builds using the same baseline and replacing only the world and control modules. Keeping the older renderer and menus fixed isolates the journal changes. These timings are separate from the final Cinema ROM tests.

| Repeating restoration workload | 0.3.0 | Indexed, portable C shifts | Indexed, ARM bursts |
|---|---:|---:|---:|
| Peak commit, initially empty | 173,820 | 2,089 | 2,187 |
| Peak commit, 4,070 prior edits | 425,866 | 253,170 | 76,996 |
| Mean script tick, 4,070 prior edits | 52,415 | 41,393 | 19,480 |
| Changed LCD images per second, 4,070 prior edits | 9.33 | 10.03 | 10.73 |
| Initial world load with progress, 4,070 prior edits | 68,682,025 | 63,064,129 | 63,064,129 |
| Observed system stack high water, bytes | 1,280 | 1,280 | 1,280 |

The stress script targets one cell on every tick. The scheduler continues to allow only one commit per eight ticks and records refused requests. In the near-full fixture all 4,070 pre-existing edits sort after the target and sit outside the initial view, on a single layer. Every add and refund therefore shifts the entire suffix. This is favourable for memo reuse and layer skipping, and unfavourable for list movement. It does not bound the cost of a cold, scattered workload. The meter includes the edit queue operation. The timing window captured 37 commits in the old run and 38 in the new run, so compare peaks and rates rather than aggregate cycles. In the empty case there is nothing to move and plain C edged out ARM by 98 cycles.

## Why the cache is disposable

* The authoritative list still sorts by y, z, x. A tile now seeks only occupied layers and skips gaps between its eight short row intervals with a moving binary-search lower bound. Sparse elevations benefit most. A dense, highly scattered journal can still require many comparisons.
* Before applying the first delta on a resident cell, or overlaying a saved edit on a freshly generated tile, the engine records the old material with its 27-bit key. The 128-entry direct-mapped cache uses a full tag comparison. Material zero is valid and a zero key is impossible for an edited cell. Replacing an existing delta never overwrites the base with another player edit.
* On a miss the engine checks the origin of the existing 768-byte generator scratch tile. Overlays modify resident voxels only. If the scratch tile is also stale, ordinary generation supplies the correct answer. New worlds, terrain binds and staging changes invalidate these hints. Memory growth in the isolated build was 524 bytes of EWRAM and zero IWRAM.
* The production contract is to use `change` within the resident area. Direct `worldPut` is a low-level overlay primitive. Do not apply unjournalled edits and subsequently treat them as pristine. The classic bridge is omitted only in staged stock worlds. Switch staging **before** reinitialising a world and never interpret its journal as a stock save.
* ARM uses aligned eight-word load/store groups for overlapping list shifts. Insertions copy from the high end, deletions from the low end. A scalar tail handles zero to seven words. This leaves interrupt service points between groups. A single large DMA was rejected to avoid a continuous stall, without claiming a measured DMA speed comparison. The edit order, eight-tick scheduling rule and refund semantics are unchanged. Batching several commits could expose different intermediate geometry to other scripts.

## Reproduction

With the normal toolchain installed, run this command in the source root.

```sh
make -f tests/restore04.mk TEST_REST_US=300 restore04
```

A separate test cartridge runs the real ARM code, including assembly. The native build exercises the portable branch with address, bounds and undefined-behaviour sanitizers. Both test staging transitions, forced key collisions with different base materials, mixed-height insertions up to capacity in permuted order, a complete cold overlay, all refunds, column tops and comparison to clean regeneration. The driver requires identical digest lines. This test uses disposable memory and no files from a cartridge.

For isolated timing, extract the local Git tag `world-optics-0.3.0` into a scratch tree, supply its build tools and run `make TEST_REST_US=300 weight-check`. Repeat in two fresh extracts, replacing `src/world.h`, `src/world.c` and `src/controls.c` with the Cinema edit changes. Add `EXTRA=-DOPENSP_C_SHIFTS` to one run. The tests create their own synthetic SRAM. The host wait setting affects wall time only.
