function GetSceneItem()
    local sceneItem = yaget.render.SceneItemSetup.new()

    sceneItem.Material = 'Materials@DefensorShipMaterial'
    sceneItem.Geometries = { 'Geometry@Defensor-Ship' }
    sceneItem.Textures = { "Images@HMS-Defensor" }
    sceneItem.RenderOrder = 1

    return sceneItem
end
