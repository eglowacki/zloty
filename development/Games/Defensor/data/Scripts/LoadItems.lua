
yaget.AddStages({ 'Main Menu', 'InGame Menu', 'Level 1', 'Level 2' })

local itemId = yaget.NewItemId()
yaget.NameComponent(itemId, 'Background')
yaget.MaterialComponent(itemId, 'SceneItems@SpaceBackground')
yaget.LocationComponent3(itemId, yaget.Vector3.Zero, yaget.Quaternion.Identity, yaget.Vector3.One)
yaget.AddStageItems('Main Menu', { itemId })

itemId = yaget.NewItemId()
yaget.NameComponent(itemId, 'Render Pass')
yaget.RenderPassComponent(itemId, 'FramePasses@MainMenu')
yaget.CameraComponent(itemId, 'Scene', yaget.Vector3.new(0, 0, 0), yaget.Vector3.new(0, 0, -1), yaget.Vector3.UnitY)
yaget.AddStageItems('Main Menu', { itemId })

-- these two items are used in specic frame passes
itemId = yaget.NewItemId()
yaget.NameComponent(itemId, 'FinalRender')
yaget.MaterialComponent(itemId, 'SceneItems@FinalRender')
yaget.LocationComponent3(itemId, yaget.Vector3.Zero, yaget.Quaternion.Identity, yaget.Vector3.One)
yaget.AddStageItems('Main Menu', { itemId })


itemId = yaget.NewItemId()
yaget.NameComponent(itemId, 'MediumFont')
yaget.MaterialComponent(itemId, 'SceneItems@MediumFont')
yaget.LocationComponent3(itemId, yaget.Vector3.Zero, yaget.Quaternion.Identity, yaget.Vector3.One)
yaget.AddStageItems('Main Menu', { itemId })


itemId = yaget.NewItemId()
yaget.NameComponent(itemId, 'Main Menu Screen')
yaget.InputComponent(itemId, {'Next Menu Item', 'Previous Menu Item', 'Select Menu Item'})
yaget.MenuScreenComponent(itemId, {'Main Menu Options'})
yaget.ScriptComponent(itemId, 'Main Menu', 'UI@MainMenuScreen')
yaget.AddStageItems('Main Menu', { itemId })


yaget.ActivateStage('Main Menu', yaget.StageBlendOp.Replace)


-- itemId = yaget.NewItemId()

-- yaget.NameComponent(itemId, 'Menu Input')
-- yaget.InputComponent(itemId, {'Next Menu Item', 'Previous Menu Item', 'Select Menu Item'})
-- yaget.ScriptComponent(itemId, 'Main Menu', 'Scripts@MainMenu')
-- yaget.MenuScreenComponent(itemId, {'New Game', 'Load Game', 'Options', 'Credits', 'Quit'})

-- yaget.AddStageItems('Main Menu', { itemId })
-- yaget.AddStageItems('InGame Menu', { itemId })


--[[
-- testing all available components
yaget.InputComponent(itemId, {'Input1', 'Input2', 'Input3'})
yaget.MenuComponent(itemId, 'Main Screen')
yaget.UnitComponent(itemId, 42)
yaget.ScriptComponent(itemId, 'Main Menu', 'Scripts@MainMenu')
yaget.NameComponent(itemId, 'Main Menu')
yaget.MaterialComponent(itemId, 'SceneItems@SpaceBackground')
yaget.BulletComponent(itemId)
yaget.TextComponent(itemId)
yaget.MenuScreenComponent(itemId, {'New Game', 'Load Game', 'Options', 'Credits'})
yaget.VelocityComponent(itemId)
yaget.LocationComponent3(itemId, yaget.Vector3.new(42, 69, -1), yaget.Quaternion.Identity, yaget.Vector3.One)
yaget.StageComponent(itemId, 'Boot', yaget.StageBlendOp.Replace)

yaget.AddStageItems('Main Menu', { itemId })


New Item
Name: Background
LocationComponent3: {1.00, 2.00, 3.00};{4.00, 5.00, 6.00, 7.00};{8.00, 9.00, 10.00}
StageName: Boot, Main Menu, Level 1, Level 2
MaterialComponent: SceneItems@SpaceBackground

New Item
Name: Player
LocationComponent3: {0.5, 0.1, 0.00};{0.00, 0.00, 0.00, 1.00};{1.00, 1.00, 1.00}
InputComponent: Move Left, Move Right, Shoot
StageName: Level 1, Level 2
VelocityComponent: 
MaterialComponent: SceneItems@Defensor-Ship

New Global Item
StageComponent: Boot; Replace

New Global Item
MenuComponent: MainMenu
StageName: Main Menu, InGame Menu

New Item
Name: Menu Input
InputComponent: Next Menu Item, Previous Menu Item, Select Menu Item
ScriptComponent Main Menu; Menues@MainMenu
StageName: Main Menu, InGame Menu

Stages
Boot
Main Menu
InGame Menu
Level 1
Level 2
]]