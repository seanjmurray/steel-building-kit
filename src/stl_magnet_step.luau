-- The scrap magnet: it tells the Steel Building Kit's code where its face is and whether it is live. The arm on its back is the switch: up is live. This runs on
-- the game of whoever works the excavator; when nobody does, it is dead and drops what it holds.
local disc = machine.body("disc")
local told = 0
local FACE = 0.73 -- from the turning ring down to the face

function step(dt)
	told -= dt
	local live = machine.joint("arm") > 45
	local grid = stl_grid
	if not grid or not grid.magnet then
		if live and told <= 0 and loader and loader.show then told = 20 loader.show("stl_magnet", "The scrap magnet needs the Steel Building Kit 1.2.36 and Grid and Contracts", 6) end
		return
	end
	local d = disc:forward()
	local p = disc:position() + d * FACE
	local text = grid.magnet(p.x, p.y, p.z, d.x, d.y, d.z, live and 1 or 0)
	if live and text and text ~= "" and loader and loader.show then loader.show("stl_magnet", text, 0.3) end
end
