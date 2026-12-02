function GetMaterialProperty()
    local materialProperty = yaget.render.MaterialPropertySetup.new()

    materialProperty.VertexShader = 'VertexShaders@BasicTexture'
    materialProperty.PixelShader = 'PixelShaders@BasicTexture'
    materialProperty.BlendMode = yaget.render.AssetCacheType.BlendModeAlpha
    materialProperty.DepthState = yaget.render.AssetCacheType.DepthStateOn
    materialProperty.RasterizerState = yaget.render.AssetCacheType.RasterizerStateCounterClockwise

    return materialProperty
end
