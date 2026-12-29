-- What is seen: the plate goes down and shakes while the trailer stands, and the flags show while you are at the trailer or set a well pad.
local root, plate = machine.body("frame"), machine.part("plate")
local last = root:position()
local still, down, wait, able = 0, 0, 0, true

function render(dt)
	local p = root:position()
	local moved = (p.x - last.x) ^ 2 + (p.z - last.z) ^ 2 > (0.15 * dt) ^ 2
	last = p
	still = if moved then 0 else still + dt
	down = math.clamp(down + (if still > 0.7 then dt else -dt) * 0.6, 0, 0.40)
	if able then
		local shake = if still > 1.4 and still < 5 then 0.012 * math.sin(still * 90) else 0
		able = pcall(function() plate:slide(vector.create(0, shake - down, 0)) end)
	end
	wait -= dt
	local grid = stl_grid
	if wait > 0 or not grid or not grid.flag or not loader or not loader.marker or not loader.player_pos then return end
	wait = 0.5
	local me = loader.player_pos()
	if not me then return end
	for k = 1, 20 do
		local x, z, text = grid.flag(k, me.x, me.z, p.x, p.z)
		if not x then return end
		local h = terrain and terrain.height and terrain.height(x, z) or p.y
		loader.marker("stl_survey_" .. k, x, h + 1.2, z, text, 1.2)
	end
end
