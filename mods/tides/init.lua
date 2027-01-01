-- One-cell tide gauge. Never drain natural water below the tide line.
local x = 0
local y = 0
local z = 0
local high = false
function tide()
    if high then
        if game.world.isWater(x,y,z) then
            game.world.removeBlock(x,y,z)
        end
        high = false
    elseif game.world.getBlock(x,y,z) == 0 then
        game.world.setBlock(x,y,z,game.blocks.water)
        high = true
    end
end
game.on("block_placed",function(e)
    if e.block == game.blocks.sand and not high then
        x = e.x+1
        y = e.y
        z = e.z
        game.scheduler.every(120,"tide")
    end
end)
