function GetFramePasses()
    local framePasses = yaget.render.FramePassesSetup.new()

    framePasses.Names = { 'ScenePasses@Background', 'ScenePasses@Scene', 'ScenePasses@Text', 'ScenePasses@BackBuffer' }

    return framePasses
end
