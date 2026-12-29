-- The survey trailer: when it stands still and somebody is near, it listens to the ground for five seconds and tells what lies there.
-- Runs on one game, the one that moves the trailer. The code mod of Grid and Contracts knows the ground and keeps the readings.
local root = machine.body("frame")
local last = root:position()
local still, shown, text = 0, 0, nil
local LISTEN = 5

function step(dt)
	local grid = stl_grid
	if not loader or not loader.show or not loader.player_pos then return end
	local p = root:position()
	local dx, dz = p.x - last.x, p.z - last.z
	last = p
	if dx * dx + dz * dz > (0.15 * dt) ^ 2 then
		still, shown, text = 0, 0, nil
		return
	end
	local me = loader.player_pos()
	if not me or (me.x - p.x) ^ 2 + (me.z - p.z) ^ 2 > 225 then
		shown = 0
		return
	end
	still += dt
	if still < 0.7 or shown > 30 then return end
	if not grid or not grid.survey then
		text = "Survey trailer: needs the mod Grid and Contracts 1.1"
	elseif not text then
		local known = grid.known(p.x, p.z)
		if not known and still < LISTEN then
			loader.show("stl_survey", string.format("Listening to the ground: %d%%", math.floor(still / LISTEN * 100)), 0.5)
			return
		end
		local f = root:forward()
		text = grid.survey(p.x, p.z, f.x, f.z, if known then 0 else 1)
	end
	shown += dt
	if text then loader.show("stl_survey", text, 0.5) end
end
