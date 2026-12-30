function GetSceneItem()
    local sceneItem = yaget.render.SceneItemSetup.new()

    sceneItem.Material = 'Materials@BasicTextureMaterial'
    sceneItem.Geometries = { 'Geometry@Rectangle' }
    sceneItem.Textures = { "Images@SpaceBackground" }
    sceneItem.RenderOrder = yaget.render.RenderOrder.Scene

    return sceneItem
end
