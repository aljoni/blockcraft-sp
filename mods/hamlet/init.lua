local x = 1022
local z = 1029
local n = 0
function garden()
    local i = 1023 + game.math.random(5)
    local j = 1033 + game.math.random(2)
    game.world.setBlock(i,game.world.getHeight(i,j)+1,j,game.blocks.leaves)
    n = n+1
    if n < 24 then game.scheduler.after(15,"garden") end
end
function path()
    local i = 1024+n
    local y = game.world.getHeight(i,1028)
    game.world.setBlock(i,y,1028,game.blocks.basalt)
    n = n+1
    if n < 13 then game.scheduler.after(16,"path") else game.scheduler.after(15,"garden") end
end
function roof()
    local h = n%5
    if h > 2 then h = 4-h end
    game.world.setBlock(x+n%5,12+h,z+n//5,game.blocks.brick)
    n = n+1
    if n < 25 then game.scheduler.after(12,"roof")
    else
        n = 0
        if x == 1022 then
            x = 1033
            game.scheduler.after(15,"floor")
        else game.scheduler.after(15,"path") end
    end
end
function wall()
    local i = n%5
    local j = (n//5)%4
    local m = game.blocks.planks
    if i == 0 or i == 4 then m = game.blocks.cedar end
    if i == 2 and n//20 == 1 then m = game.blocks.lantern end
    game.world.setBlock(x+i,9+n//20,z+j,m)
    n = n+1
    if n < 60 then game.scheduler.after(12,"wall")
    else
        n = 0
        game.scheduler.after(12,"roof")
    end
end
function floor()
    game.world.setBlock(x+n%5,8,z+n//5,game.blocks.stone)
    n = n+1
    if n < 20 then game.scheduler.after(12,"floor")
    else
        n = 0
        game.scheduler.after(12,"wall")
    end
end
game.on("world_loaded",floor)
