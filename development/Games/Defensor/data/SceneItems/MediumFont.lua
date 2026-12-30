function GetSceneItem()
    local sceneItem = yaget.render.SceneItemSetup.new()

    sceneItem.Material = 'Materials@FontMaterial'
    sceneItem.Geometries = { 'Geometry@MediumFont' }

    sceneItem.RenderOrder = yaget.render.RenderOrder.Text

    return sceneItem
end
