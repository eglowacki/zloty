function GetRenderTarget()
    local renderTarget = yaget.render.RenderTargetSetup.new(yaget.render.TargetType.Texture, 401, 301)

    renderTarget.RenderFormat = yaget.render.DXGI_FORMAT.R8G8B8A8
    renderTarget.DepthStencilFormat = yaget.render.DXGI_FORMAT.D32_FLOAT
    -- renderTarget.ColorClear = yaget.Color.new(0, 0, 0, 1)
    -- renderTarget.DepthStencilClear = yaget.render.DepthStencilClear.new(1, 0)

    return renderTarget
end
