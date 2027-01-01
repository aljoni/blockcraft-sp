-- A cold glint at night or underwater. Building a lamp warms it for a second.
local warm = false
game.graphics.define_effect("cairn:blue", "blockcraft:lantern", 0x7fe8, 1)
game.graphics.define_effect("cairn:gold", "blockcraft:lantern", 0x32bf, 0)
function poll()
    local t = game.world.getTime()
    game.graphics.set_effect("cairn:blue", (t >= 32768 or game.player.isUnderwater()) and not warm)
    game.graphics.set_effect("cairn:gold", warm)
end
function cool()
    warm = false
    poll()
end
game.on("second",poll)
game.on("world_loaded",poll)
game.on("player_enter_water",poll)
game.on("player_leave_water",poll)
game.on("block_placed",function(e)
    if e.block == game.blocks.lantern then
        warm = true
        poll()
        game.scheduler.after(60,"cool")
    end
end)
