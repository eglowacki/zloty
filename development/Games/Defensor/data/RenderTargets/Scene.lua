function GetRenderTarget()
    local renderTarget = yaget.render.RenderTargetSetup.new(yaget.render.TargetType.FromSwapChain)
    renderTarget.ColorClear = yaget.Color.new(1, 0, 0, 1)

    return renderTarget
end
