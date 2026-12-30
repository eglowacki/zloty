function GetScenePass()
    local scenePass = yaget.render.ScenePassSetup.new()

    scenePass.Name = 'BackBuffer'
    scenePass.RenderTarget = 'RenderTargets@SwapChain'
    scenePass.DesignatedSceneItems = { 'SceneItems@FinalRender' }

    scenePass.RenderSortPass = yaget.render.RenderOrder.Swap

    return scenePass
end
