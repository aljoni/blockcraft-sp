-- A little acknowledgement from every lamp in the valley.
opensp.graphics.define_effect("glitchr:flare", "blockcraft:lantern", 0x33ff, 3)

function restore()
    opensp.graphics.set_effect("glitchr:flare", false)
end

function on_place(event)
    if event.block == "blockcraft:lantern" then
        opensp.graphics.set_effect("glitchr:flare", true)
        opensp.scheduler.after(45, "restore")
    end
end

opensp.events.on("blockcraft:block_placed", on_place)
