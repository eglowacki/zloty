function GetRenderTarget()
    local renderTarget = yaget.render.RenderTargetSetup.new(yaget.render.TargetType.FromSwapChain)

    return renderTarget
end
