-- For the pieces that touch the real ground, water and logs: fuel bunker, conveyor feed, log processor lane, river intake. Runs on the
-- host's game. The code mod (stl_grid_code) decides; this script only looks and does what it is asked, through the game's own calls
-- and the Mod Loader's terrain table. Without the loader it does nothing.
local body = machine.body("body")

local function placed(n: string): boolean -- a machine you bought is called delivered_ too
	return string.sub(n, 1, 14) == "delivered_stl_" or (string.sub(n, 1, 13) == "delivered_cz_" and not string.find(n, "truck", 1, true))
end
-- the game stops a script for good that does too much in one tick, and a site can have two thousand pieces: some hundred of them a tick
local list, at, n, who, box = nil, 1, 0, nil, nil
local function people() -- machines and walkers inside a box about this piece; placed pieces do not count. true when it is through
	if not world or not world.machines then n = 0 return true end
	if not list then list, at, n = world.machines(), 1, 0 return false end
	local p, f, half, along = body:position(), body:forward(), box[1], box[2]
	local last = math.min(#list, at + 399)
	for k = at, last do
		local m = list[k]
		if m.position and not placed(m.name) then
			local dx, dz = m.position.x - p.x, m.position.z - p.z
			local z, x = dx * f.x + dz * f.z, dx * f.z - dz * f.x
			if math.abs(x) < half and math.abs(z) < along then n += 1 end
		end
	end
	at = last + 1
	if at <= #list then return false end
	list = nil
	return true
end

function step(dt)
	local grid, ground = stl_grid, terrain
	if not grid or not grid.ask or not ground or not ground.height or not ground.dig then return end
	if who then
		if not people() then return end
		grid.tell(who, n, "", 0)
		who = nil
	end
	local p = body:position()
	for _ = 1, 12 do
		local id, what, x, z, a, b, c, text = grid.ask(p.x, p.z)
		if not id then return end
		if what == 1 then -- how high is the ground here, and what lies on top
			local h = ground.height(x, z)
			local name, number
			if h and ground.material then name, number = ground.material(x, h - 0.12, z) end
			grid.tell(id, h or -1000000, name or "", number or -1)
		elseif what == 2 then -- take some: radius a, depth b
			grid.tell(id, ground.dig(x, z, a, b) or 0, "", 0)
		elseif what == 3 then -- lay some: radius a, height b, material c
			local laid
			if c >= 0 then laid = ground.fill(x, z, a, b, c) else laid = ground.fill(x, z, a, b) end
			grid.tell(id, laid or 0, "", 0)
		elseif what == 4 then -- does something solid lie at this place of the piece, at height c
			local ok, there = pcall(function() return body:bears(vector.create(x, c, z), a, b) end)
			grid.tell(id, if not ok then -1 elseif there then 1 else 0, "", 0)
		elseif what == 5 then -- the water at this place of the piece; a, b: the same place on the site
			local ok, deep = pcall(function() return (body:water(vector.create(x, 0, z))) end)
			grid.tell(id, if ok and deep then deep else -1, "", (ground.height(a, b) or 0) + (if ok and deep then deep else 0))
		elseif what == 6 then
			who, box = id, { a, b }
			return
		elseif what == 7 then -- have one of ours delivered, as from the station
			grid.tell(id, if loader and loader.spawn and loader.spawn(text) then 1 else 0, "", 0)
		elseif what == 8 then -- a burned pallet goes
			grid.tell(id, if world and world.remove and world.remove(text) then 1 else 0, "", 0)
		else
			grid.tell(id, 0, "", 0)
		end
	end
end
