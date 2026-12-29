-- Fuel bunker, on the game that simulates it (the host's). The code mod (stl_grid_code) decides; this script only looks at the
-- ground and takes from it, through the Mod Loader's terrain table. Without the loader it does nothing.
function step(dt)
	local grid, ground = stl_grid, terrain
	if not grid or not grid.ask or not ground or not ground.height or not ground.dig then return end
	for _ = 1, 12 do
		local id, what, x, z, a, b = grid.ask()
		if not id then return end
		if what == 1 then -- how high is the ground here, and what lies on top
			local h = ground.height(x, z)
			local name = h and ground.material and ground.material(x, h - 0.12, z)
			grid.tell(id, h or -1000000, name or "")
		else -- take some: radius a, depth b
			grid.tell(id, ground.dig(x, z, a, b) or 0, "")
		end
	end
end
