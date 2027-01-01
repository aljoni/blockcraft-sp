-- Tick 10 delivers a placement and two callbacks. Observe both deferrals.
local visits = 0
local high = 2147483647
local reflected = 0
local product = -17
local quotient = 0
local residue = 0
local other = 0
local remainder = 0
local branch = 0
local once = 0
local place = 0
local remove = 0
local clock = 0
local pose = 0

function calculate()
    local c = visits + 1
    visits = c
    high = high + 1
    reflected = high // -1
    product = product * 5
    quotient = product // 4
    residue = product % 4
    other = c // -3
    remainder = c % -3
    local d = -c
    if (c < 8 and d <= -1) or c >= 42 then
        branch = branch + 1
    else
        branch = branch - 1
    end
end

function record()
    once = opensp.scheduler.ticks()
    pose = opensp.player.x() + opensp.player.y() * opensp.player.z() + opensp.player.selected()
end

function placement(event)
    if event.block ~= "blockcraft:lantern" then
        place = place + 100
    else
        place = place + event.block
    end
end

function removal(event)
    if event.block > 0 then
        remove = event.block
    end
end

opensp.events.on("blockcraft:world_loaded", function()
    opensp.scheduler.every(9, "calculate")
    opensp.scheduler.after(9, "record")
end)
opensp.events.on("blockcraft:block_placed", placement)
opensp.events.on("blockcraft:block_removed", removal)
opensp.events.on("blockcraft:day_changed", function()
    clock = opensp.world.time()
end)
