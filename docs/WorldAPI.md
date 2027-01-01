# One plank, thirteen more blocks

![A frame in progress](../gallery/world/posts.png) ![The generated arch](../gallery/world/arch.png)

## Your first building tool

Work in a fresh copy of the full package on your computer. All you need is Python 3.9+ and a text editor. Save two files in a new directory named `mods/beacon`. No Lua installation is needed. The first file, `manifest.json`, grants the program permission to read and edit the nearby world.

```json
{
  "id":"studio:beacon", "type":"script", "api":2,
  "name":"Beacon", "version":"1.0.0", "author":"Studio",
  "capabilities":["read","write"], "description":"Put a lamp above a brick"
}
```

In `init.lua` subscribe to a placement. Only add a lamp if the space above it is empty.

```lua
game.on("block_placed", function(e)
    if e.block == game.blocks.brick then
        local h = e.y + 1
        if game.world.getBlock(e.x, h, e.z) == game.blocks.air then
            game.world.setBlock(e.x, h, e.z, game.blocks.lantern)
        end
    end
end)
```

```sh
mkdir -p build
python3 -IB tools/ospc.py compile mods/beacon -o build/Beacon.ospk
python3 -IB tools/ospc.py disasm build/Beacon.ospk
python3 -IB tools/modpack.py repack OpenSP.gba build/Beacon.ospk -o Beacon.gba
python3 -IB tools/modpack.py inspect Beacon.gba
```

The command replaces the entire pack bank in a new ROM. Include any other wanted packs in order before `-o`. The tools refuse existing outputs unless you deliberately pass `--force`. In Beacon.gba press Start at the title, Start in the world, Up to Mods, then A. Choose Beacon with Right, press A and confirm with Start. Return with B twice. In Select choose Brick. Look down with R + Down and press A on nearby ground. A lamp should appear on the next available edit tick. The program cannot put a solid block through you. Step back if you are in the way.

## A small language

Use `"api":2` for new scripts. The original [Lua guide](Lua.md) describes the shared subset. A script's metadata lives in its manifest. The desktop compiler lexes and parses the text without running it. It binds fixed names, folds constant expressions, unrolls constant numeric loops, inlines helper calls and drops unreferenced functions after checking them. Branches over constants can remain in the code and consume budget. The conservative charge includes both paths.

* Top-level `local` scalars are distinct per-instance, mutable session words, initially constant. A top-level flat table such as `local tune = { period = 90, steps = 3 }` supplies immutable scalar constants. Locals inside functions are scratch. Fields on the sole callback parameter carry event information. Named helper functions take no parameters and have no return value.
* Values are booleans or wrapping signed 32-bit integers. Use `+ - * // %`, comparisons and `not and or`. Boolean operators evaluate both arguments. Integer division rounds down. Zero divisors fault just that instance. Use scaled integers for fixed point, for example `(heightQ8 + 128) // 256`. Watch intermediate overflow. Coordinates for world operations are integral cells.
* Use `if / elseif / else / end`, straight-line code and small constant numeric `for` loops. For larger tasks schedule a continuation using session state. There is no general Lua runtime, implicit truthiness, recursion, return-value stack, table allocation, native extension, file access or arbitrary address access. There is no runtime settings editor. Change configuration constants on the desktop and recompile the pack.
* Script IDs have two lowercase segments separated by a colon. The pack maps the colon to a dot. Optional `requires` lists up to two distinct installed **palette** IDs in dotted form. The registry checks presence, independent of selection. The short description is a printable OSPK label of at most 31 characters. Omit capabilities to deny voxel access.

## API 2 reference

All accesses are numeric in the interpreter. The original `opensp` names still work. For API 2, `game.on` accepts either short names or the same names with `blockcraft:` prepended.

| Expression or statement | Permission | Result |
|---|---|---|
| `game.on("event", name)` | — | One named handler per event, or supply an inline function |
| `game.scheduler.after(t,"name")`, `every(t,"name")` | — | One-shot or repeating timer per named function, replaces an existing timer for that target. Delay 1–65,535 simulation ticks |
| `game.scheduler.ticks()` | — | Instance tick counter since activation or reset |
| `game.math.random(n)` | — | Deterministic integer from 0 to n−1. Nonpositive bounds fault |
| `game.player.x()`, `y()`, `z()` | — | Floored cell coordinates at the player's feet. Use one call per axis |
| `game.player.selectedBlock()`, `isUnderwater()` | — | Selected material ID, or boolean eye submersion |
| `game.world.getTime()`, `getSeed()` | — | Day phase 0–65,535, or the current world seed. A terrain pack also has its own salt |
| `game.world.getBlock(x,y,z)` | read | Voxel material ID, including zero for air |
| `game.world.getHeight(x,z)`, `getSurface(x,z)` | read | Highest occupied **index**, or its material. Includes water, leaves and buildings |
| `game.world.isSolid(x,y,z)`, `isWater(x,y,z)` | read | Collision rule or water test |
| `game.world.setBlock(x,y,z,id)`, `removeBlock(x,y,z)` | write | Request a deferred absolute assignment or air. No synchronous success value |
| `game.graphics.define_effect("studio:lit","blockcraft:lantern",rgb555,shade)` | — | Declare a material override in your namespace for this and brighter shades, from 0 through 11 |
| `game.graphics.set_effect("studio:lit",boolean)` | — | Toggle override. Later active packs and effects win. All matching faces change in Mode 4. Photographs use tracer materials |

Prefix abbreviated names in each row with the same namespace as the first function. In ID order from 0 through 15 the `game.blocks` constants are `air grass loam stone sand water cedar leaves planks brick snow lantern bloom clay pine basalt`. Quoted `"blockcraft:lantern"` also resolves at compile time. There is no additional glass ID.

### Events and time

* `world_loaded` runs after enabling or resetting a world. `block_placed` and `block_removed` describe successful player actions, with `e.block` and `e.x`, `e.y`, `e.z` for the edited cell. The coordinates account for the hit face. Other events supply zeroes. Scripted edits do not raise block events.
* `sunrise` at phase 0, `sunset` at 32768, `day_changed` at 49152. Phase advances four per simulation tick. The pause menu's light adjustment is a jump and skips intervening boundaries. `player_enter_water` and `player_leave_water` track the eye, distinct from swimming at the feet.
* `tick` fills an otherwise idle callback queue. `second` requests a callback every 60 instance ticks, about 1.005 seconds at 59.7275 Hz. Clock ticks follow simulated LCD refreshes, independent of the number of rendered views. A tick handler can be skipped while servicing another callback. Menus, the viewfinder and exposure suspend simulation. Timers count from actual dispatch. Use scheduled callbacks for multi-step sequences.
* A camera, mesh, filesystem, network, persistence or audio API is outside this dialect. Scripts receive no direct access to memory. Every program is off at boot. Toggling off removes timers, effects, pending writes and state. To Lookout resets active programs while keeping committed edits.

### Space, timing and failure

Absolute X and Z must be in 0…2047 within 24 cells of the player on **both** axes. The resident cache is much wider. Valid Y is 0…23, with layer 0 immutable. Invalid material, height and cell lookups return −1, predicates return false and invalid edits are refused. The engine rechecks reach and player overlap at commit, updates the sorted delta list, voxel nibble and column top and requests a fresh frame. A read in the same dispatch observes the old world. Conflicting requests take effect in queue order. There is no transaction, edit ownership or undo.

Each mod has eight pending callback entries and room for two outstanding assignments in the common 16-entry FIFO. The engine commits at most one request every eight simulation ticks. Coarse access permissions allow arbitrary **nearby** changes, including removals. Try unfamiliar mods in volatile play. Watch the Mods page for drops or denials. Denials count all scripts since reset and saturate on screen at 999. State restarts on re-enable. The [wire and scheduling reference](Wire03.md) covers overload handling.

## Six experiments and a lens

| Pack | Try it | Limits |
|---|---|---|
| [Alpine](../mods/alpine/terrain.json) | Open a new world on a lake below the snowline | A 256-square survey in the larger world |
| [Archipelago](../mods/archipelago/islands.terrain) | Look down through the water between islands | Desktop noise formula. Both terrains retain editable cavities and player bridges |
| [Living Lights](../mods/living-lights/init.lua) | Set evening or dive. Place a lantern for a warm flash | Periodic environmental check and global palette effects |
| [Architect](../mods/architect/init.lua) | Place one plank with space four cells east and four up | Other planks are ignored while busy. Existing blocks remain. Refusals can leave gaps |
| [Terraform](../mods/terraform/init.lua) | Work east of the marker. Clay cuts the top, grass adds turf, brick paves or fills a shallow dip | Uses the highest occupied cell including vegetation. One outstanding paving timer |
| [Tides](../mods/tides/init.lua) | Place sand with air to its east and wait two seconds per half-cycle | One tide cell. No flow or water budget. A later water replacement there can be drained. A marker can be retargeted at low tide |
| [Afterglow](../mods/afterglow/lens.json) | Toggle the preset, then open Camera and press Select | Sets initial values on each visit. Editing them does not affect the game clock |

For another landscape see [terrain authoring](Terrain03.md). For the darkroom see [optics](Optics03.md).
