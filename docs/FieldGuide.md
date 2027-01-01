# Field guide • Estuary

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

![Opening view](../gallery/welcome.png) ![The first overlook](../gallery/outlook.png)

Open **OpenSP.gba**. Four small changes of scenery are hidden inside one hillside. At the default seed **4217**, walk down through the trees, cross the lighted bridge, look for the cave on the left bank, then climb back up for sunset. Use **Start → To lookout** if you lose your bearings. This returns you to the original terrace with all your changes intact.

A fresh cartridge offers a seed selector. Left and Right change it, and **A** generates your choice. The initial artwork is a live view of the starting map. Seed changes take effect on entry. An existing known world offers **Continue**. There is one world per save. Keep your own backups.

**Start on the title** opens volatile play. With an existing world it uses a disposable copy. An unrecognised save forces demo mode even with A. The white-on-dark material name shows the selected block. A separate DEMO ONLY label marks a volatile session. Switching off loses unsaved edits.

## Walk and build

![Guide as shown on the SP](../gallery/guide.png) ![Materials tray](../gallery/materials.png)

| Control | In the world |
|---|---|
| ↑ ↓ | Walk forward or backward |
| ← → | Turn |
| R + ↑ ↓ | Look up or down |
| R + ← → | Sidestep |
| L | Jump. Hold to surface in water |
| A | Place against a reachable face |
| B | Dig out the solid block under the reticle |
| R + B | Scoop out the first water block on the ray |
| Select | Choose a material with the D-pad. A or Select equips it. B cancels |
| Start | Pause, save, read controls, open the camera or change preferences |

The centre mark turns mint when a solid face is in reach. Regular tools reach through water. Building uses a six-block forward limit, measured in the horizontal camera plane. Aim down steeply for the nearest ground. The bottom rock layer is fixed, and placing a block through yourself is blocked. Walk into a one-block rise to step up. You can build bridges over space and excavate the undersides of structures. Blocks stay where placed. Water is static and can be placed in air against a neighbouring face. Swimming is easiest with L held.

![A plank at the overlook](../gallery/timber.png) ![Removing it](../gallery/dug.png)

**Try it** by holding R + Down for about a second after arrival. Tap A to lay your first plank. Press B to recover the view. Use Select to change to cedar, bricks, lanterns or any of the other 15 unlimited materials. The tray shows the used edit budget out of 4,080. Restoring a coordinate to its generated material releases its slot. The budget counts individual changed voxels, including cleared cells.

![Pause screen](../gallery/mods-camp.png) ![Verified archive](../gallery/archive.png)

**Mods** is one press Up from Resume. Use A to open it, Left/Right to browse, L/R to preview different skies, A to apply and B to return. A fresh boot restores Original. See [the palette guide](Modding.md).

On the pause screen use Up and Down, then A. Left and Right also adjust settings. Time steps the live sky by 1½ game hours. The displayed hour is truncated. A full day takes about 274 seconds of active play. Sound and music switch independently. Meters report position and the most recent draw cost in thousands of cycles. Hide HUD leaves the landscape clear, except for temporary action messages. The pause menu is always available.

**Save manually before shutdown.** Choose Start → Save World. Wait for the read-back message. There is no autosave. See [storage and recovery](Saves.md) and [physical checklist](Hardware.md).

## Take a picture

![Viewfinder](../gallery/compose2.png) ![Exposure settings](../gallery/settings.png)

1. Choose **Start → Camera**. Game time, simulation and the world freeze. Composition starts from your current eye position. Moving the camera cannot move your player.
2. Walk, turn, aim and sidestep with the usual controls. **L + Up/Down** lifts or lowers the free lens. It can travel eight blocks along each horizontal axis, through walls if desired. Back out if you see inside a solid.
3. **Select** opens the darkroom controls. Use Up/Down to select a row, Left/Right to adjust. A, B or Select closes the settings. Focal length runs from 100 to 240 pixels. Larger settings narrow the angle. Phase 0 is dawn, 32 noon, 64 sunset, 96 midnight. A phase change here is a private lighting preview.
4. Choose **Photo** for a relatively quick print or **Fine** for a good first landscape. Aperture zero is sharp. For selective focus choose Fine or higher, set focus in forward blocks and open the aperture. Exposure steps are about one third of a stop. The moving finder uses a simplified shader.
5. Press **A** to expose. **Select** toggles the status strip. The SPP number during refinement is the sample being calculated in the current strip. The bar measures completed primary rays. **B** cancels. On completion the screen becomes clean. Select recalls the statistics. A or B returns to composition, B again returns to gameplay.

![Developing on the display](../gallery/develop2.png) ![Completed sunset](../gallery/finished2.png)

For the sunset above, start on 4217, float a little over two blocks higher, slide about two blocks right, and select phase 64. Try a lantern beside a wooden wall. Move it and take another exposure to see the illumination change. Photographs live only on the display. The game does not export them to the card.

## Behaviour packs

At Ridge Camp choose Mods. Left and Right browse. A applies a palette or toggles a script. Script changes take effect on resume, even if you use B to leave Mods. Both scripts start off and stay out of your save. To Lookout restarts enabled scripts. [Try the two lantern mods](Lua.md).
