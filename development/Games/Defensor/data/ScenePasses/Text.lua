function GetScenePass()
    local scenePass = yaget.render.ScenePassSetup.new()

    scenePass.Name = 'Text'
    scenePass.RenderTarget = 'RenderTargets@Scene'
    scenePass.DesignatedSceneItems = { 'SceneItems@MediumFont' }

    local winSize = yaget.GetWindowSize()
    local projectionValues =
    {
        Left = 0.0,
        Right = winSize.x,
        Bottom = winSize.y,
        Top = 1.0,
        Near = 0.0,
        Far = 1.0
    }

    scenePass:SetProjection(yaget.render.ProjectionType.OrthographicOffCenter, projectionValues)

    scenePass.RenderSortPass = yaget.render.RenderOrder.Text

    return scenePass
end
