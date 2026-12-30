function GetMaterialProperty()
    local materialProperty = yaget.render.MaterialPropertySetup.new()

    materialProperty.VertexShader = 'VertexShaders@Font'
    materialProperty.PixelShader = 'PixelShaders@Font'
    materialProperty.BlendMode = yaget.render.AssetCacheType.BlendModeOpaque
    materialProperty.DepthState = yaget.render.AssetCacheType.DepthStateNone
    materialProperty.RasterizerState = yaget.render.AssetCacheType.RasterizerStateCounterClockwise

    return materialProperty
end
