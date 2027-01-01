# Pulse

Enable Pulse and face the bridge lights. About every two seconds the brighter shades of all lanterns alternate between hot pink and the active palette. The script counts 120 simulation ticks per change, so a full cycle takes 240 ticks. The in-game camera, the pause menu and other paused views suspend the script.

Try changing the multipliers in init.lua. The compiler folds the timing expression into a single integer and turns the effect name into a local index. The Boolean at the top of the file survives between callbacks until you disable Pulse. See the [Lua guide](../../docs/Lua.md).
