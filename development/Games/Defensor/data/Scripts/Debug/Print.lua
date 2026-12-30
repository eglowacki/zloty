-- print any data you need to examine

local ro = yaget.render

--print(ro)
--print(table.concat(yaget.render.RenderOrder, ", "))
for key, value in pairs(ro) do
    print("Key: " .. key .. ", Value: " .. tostring(value))
end
