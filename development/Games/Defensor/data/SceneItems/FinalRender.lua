function GetSceneItem()
    local sceneItem = yaget.render.SceneItemSetup.new()

    sceneItem.Material = 'Materials@ScreenQuadMaterial'
    sceneItem.Geometries = { 'Geometry@Rectangle' }
    sceneItem.Textures = { "RenderTargets@Scene" }

    sceneItem.RenderOrder = yaget.render.RenderOrder.Swap

    return sceneItem
end
