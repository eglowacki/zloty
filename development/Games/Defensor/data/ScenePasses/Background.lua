function GetScenePass()
    local scenePass = yaget.render.ScenePassSetup.new()

    scenePass.Name = 'Background'
    scenePass.RenderTarget = 'RenderTargets@Scene'
    scenePass.DesignatedSceneItems = { 'SceneItems@SpaceBackground' }
    scenePass.ColorClear = true
    scenePass.DepthStencilClear = true

    scenePass.RenderSortPass = yaget.render.RenderOrder.Background

    return scenePass
end
