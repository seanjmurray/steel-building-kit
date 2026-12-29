-- A site plan board: asks the game how high the ground is under the paint and the cones, on every player's game
local board = machine.body("body")
local k, rest = 0, 0
function render(dt)
	rest -= dt
	if rest > 0 then return end
	local grid = stl_grid
	if not grid or not grid.plan or not terrain or not terrain.height then rest = 2 return end
	local p = board:position()
	for _ = 1, 12 do
		local x, z = grid.plan(p.x, p.z, k)
		if not x then k = 0 rest = 0.8 return end
		local h = terrain.height(x, z)
		if type(h) == "number" and h == h then grid.ground(p.x, p.z, k, h) end
		k += 1
	end
end
