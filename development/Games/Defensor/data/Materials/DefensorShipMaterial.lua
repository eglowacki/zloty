function GetMaterialProperty()
    local materialProperty = yaget.render.MaterialPropertySetup.new()

    materialProperty.VertexShader = 'VertexShaders@DefensorShip'
    materialProperty.PixelShader = 'PixelShaders@DefensorShip'
    materialProperty.BlendMode = yaget.render.AssetCacheType.BlendModeAdditive
    materialProperty.DepthState = yaget.render.AssetCacheType.DepthStateOn
    materialProperty.RasterizerState = yaget.render.AssetCacheType.RasterizerStateCounterClockwise

    return materialProperty
end
