function GetMaterialProperty()
    local materialProperty = yaget.render.MaterialPropertySetup.new()

    materialProperty.VertexShader = 'VertexShaders@Basic'
    materialProperty.PixelShader = 'PixelShaders@Basic'
    materialProperty.BlendMode = yaget.render.AssetCacheType.BlendModeOpaque
    materialProperty.DepthState = yaget.render.AssetCacheType.DepthStencilStateO
    materialProperty.RasterizerState = yaget.render.AssetCacheType.RasterizerStateCounterClockwise

    return materialProperty
end
