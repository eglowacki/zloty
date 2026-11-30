function GetSceneItem()
    local sceneItem = yaget.render.SceneItemSetup.new()

    sceneItem.Material = 'Materials@DefensorBulletMaterial'
    sceneItem.Geometries = { 'Geometry@Defensor-Bullet' }
    sceneItem.Textures = { "Images@DefensorBullet2" }
    sceneItem.RenderOrder = 1

    return sceneItem
end
