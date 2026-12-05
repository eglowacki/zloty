function GetScenePass()
    local scenePass = yaget.render.ScenePassSetup.new()

    scenePass.Name = 'Scene'
    scenePass.RenderTarget = 'RenderTargets@Scene'
    
    return scenePass
end
