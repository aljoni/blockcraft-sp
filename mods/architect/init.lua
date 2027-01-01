-- A plank is the left foot of a five-block arch. Leave clear space to its east.
local x = 0
local y = 0
local z = 0
local n = 0
local busy = false
function lamp()
    busy = false
    if game.world.getBlock(x+2,y+3,z) == 0 then
        game.world.setBlock(x+2,y+3,z,game.blocks.lantern)
    end
end
function lintel()
    if game.world.getBlock(x+n,y+4,z) == 0 then
        game.world.setBlock(x+n,y+4,z,game.blocks.planks)
    end
    n = n-1
    if n >= 0 then game.scheduler.after(15,"lintel")
    else game.scheduler.after(15,"lamp") end
end
function posts()
    local a = x
    local h = y+n+1
    if n >= 3 then
        a = x+4
        h = y+n-3
    end
    if game.world.getBlock(a,h,z) == 0 then
        game.world.setBlock(a,h,z,game.blocks.cedar)
    end
    n = n+1
    if n < 7 then game.scheduler.after(15,"posts")
    else
        n = 4
        game.scheduler.after(15,"lintel")
    end
end
game.on("block_placed",function(e)
    if e.block == game.blocks.planks and not busy then
        busy = true
        x = e.x
        y = e.y
        z = e.z
        n = 0
        game.scheduler.after(15,"posts")
    end
end)
