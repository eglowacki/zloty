function GetMaterialProperty()
    local materialProperty = yaget.render.MaterialPropertySetup.new()

    materialProperty.VertexShader = 'VertexShaders@BasicTexture'
    materialProperty.PixelShader = 'PixelShaders@BasicTexture'
    materialProperty.BlendMode = yaget.render.AssetCacheType.BlendModeOpaque
    materialProperty.DepthState = yaget.render.AssetCacheType.DepthStateNone
    materialProperty.RasterizerState = yaget.render.AssetCacheType.RasterizerStateCounterClockwise
    materialProperty.TopologyState = yaget.render.AssetCacheType.TopologyStateTriangle

    return materialProperty
end
