-- A bin that loads trucks. CZ Site Build Pack pours into the truck (loads.toml of this mod); this script only looks how much lies in
-- the bed under the bin, with the function CZ offers to other mods (cz_asphalt.load), and tells the code mod. Runs on the host's game.
-- CZ answers at its next tick: the same question again is how to hear it. All mods together have 64 questions a tick, so few at a time.
local body = machine.body("body")
local Z, GROUND = @Z@, @Y@
local TOP, STEP, ROWS, AT_ONCE, TRIES = @TOP@, 0.4, @ROWS@, 3, 3
local wait, row, try, known, lost, told = 0, 0, 0, nil, 0, 0

function step(dt)
	wait -= dt
	told += dt
	if wait > 0 then return end
	local grid, plant = stl_grid, cz_asphalt
	if not grid or not grid.pour then return end
	local p, f = body:position(), body:forward()
	if not plant or not plant.load then grid.pour(p.x, p.z, -2, 0) wait = 2 return end
	local function ask(y): number?
		local ok, v = pcall(plant.load, p.x + f.x * Z, p.y + GROUND + y, p.z + f.z * Z)
		return if ok and type(v) == "number" and v == v then math.max(0, v) else nil
	end
	if known then -- a bed is there: the same place every tick
		local v = ask(known)
		if v then
			lost = 0
			if told >= 0.25 then told = 0 grid.pour(p.x, p.z, v, GROUND + (known or 0)) end
		else
			lost += 1
			if lost > 6 then known, row, try, lost = nil, 0, 0, 0 end
		end
		return
	end
	try += 1
	for k = row, math.min(row + AT_ONCE, ROWS) - 1 do -- from the spout down
		local y = TOP - STEP * k
		local v = ask(y)
		if v then known, lost, told = y, 0, 0 grid.pour(p.x, p.z, v, GROUND + (known or 0)) return end
	end
	if try < TRIES then return end
	try, row = 0, row + AT_ONCE
	if row >= ROWS then row, wait = 0, 0.4 grid.pour(p.x, p.z, -1, 0) end
end
