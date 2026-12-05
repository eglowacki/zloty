function GetScenePass()
    local scenePass = yaget.render.ScenePassSetup.new()

    scenePass.Name = 'Text'
    scenePass.RenderTarget = 'RenderTargets@Scene'
    scenePass.SceneItems = { 'SceneItems@MediumFont' }

    return scenePass
end
