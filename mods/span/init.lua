-- World coordinates of the valley, with the old crossing omitted.
local n = 0
function light()
    game.world.setBlock(1029 + 2*(n%2),10,1032+4*(n//2),game.blocks.lantern)
    n = n+1
    if n < 10 then game.scheduler.after(41,"light") end
end
function deck()
    game.world.setBlock(1029+n%3,8,1030+n//3,game.blocks.planks)
    n = n+1
    if n < 63 then game.scheduler.after(24,"deck")
    else
        n = 0
        game.scheduler.after(36,"light")
    end
end
function pier()
    game.world.setBlock(1029+2*((n//6)%2),4+(n%6),1032+4*(n//12),game.blocks.cedar)
    n = n+1
    if n < 60 then game.scheduler.after(23,"pier")
    else
        n = 0
        game.scheduler.after(30,"deck")
    end
end
game.on("world_loaded",pier)
