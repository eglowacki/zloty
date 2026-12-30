function GetRenderTarget()
    local renderTarget = yaget.render.RenderTargetSetup.new(yaget.render.TargetType.AliasSwapChain)

    return renderTarget
end
