-- Keep our own rhythm even as the sun moves across the valley.
local config = { seconds = 2, ticks = 60, pink = 0x7c1f }
local lit = false

opensp.graphics.define_effect("glitchr:lantern", "blockcraft:lantern", config.pink, 3)

function pulse()
    lit = not lit
    if lit then
        opensp.graphics.set_effect("glitchr:lantern", true)
    else
        opensp.graphics.set_effect("glitchr:lantern", false)
    end
end

opensp.events.on("blockcraft:world_loaded", function()
    opensp.scheduler.every(config.seconds * config.ticks, "pulse")
end)
