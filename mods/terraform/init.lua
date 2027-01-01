local a = 0
local b = 0
local c = 0
function pave()
    local h = game.world.getHeight(a,b)
    if h > 0 then
        if h == c-2 then game.world.setBlock(a,h+1,b,game.blocks.brick)
        else game.world.setBlock(a,h,b,game.blocks.brick) end
    end
end
-- Work one column east of the marker. Clay cuts, grass lifts, brick paves.
game.on("block_placed",function(e)
    local x = e.x + 1
    local z = e.z
    local h = game.world.getHeight(x,z)
    if h > 0 then
        if e.block == game.blocks.clay then
            game.world.removeBlock(x,h,z)
        elseif e.block == game.blocks.grass then
            game.world.setBlock(x,h+1,z,game.blocks.grass)
        end
    end
    if e.block == game.blocks.brick then
        a = x
        b = z
        c = e.y
        game.scheduler.after(1,"pave")
    end
end)
