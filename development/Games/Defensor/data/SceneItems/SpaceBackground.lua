function GetSceneItem()
    local sceneItem = yaget.render.SceneItemSetup.new()

    sceneItem.Material = 'Materials@ScreenQuadMaterial'
    sceneItem.Geometries = { 'Geometry@Rectangle' }
    sceneItem.Textures = { "Images@SpaceBackground" }

    sceneItem.RenderOrder = yaget.render.RenderOrder.Background

    return sceneItem
end
