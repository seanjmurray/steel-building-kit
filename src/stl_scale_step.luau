-- The truck scale. When something stands on the deck it looks for truck beds above it, with the function CZ's asphalt plant offers to
-- other mods (cz_asphalt.load), and tells the code mod how many m3 it found. Runs on the host's game.
local body = machine.body("body")
local LONG, WIDE = 8, 3.3
local HEIGHTS, ACROSS = { 1.2, 1.8, 2.4, 3.0, 3.6, 4.2 }, { 0, -1.1, 1.1 }
local AT_ONCE, TRIES = 9, 2 -- questions a tick (all mods together have 64), and ticks
local column, spot, try, values, wait = 0, 0, 0, {}, 0

local function placed(n: string): boolean -- one of the building pieces, or somebody on foot. A truck you bought is called delivered_ too, like delivered_cat797f
	return string.sub(n, 1, 14) == "delivered_stl_" or (string.sub(n, 1, 13) == "delivered_cz_" and not string.find(n, "truck", 1, true)) or string.sub(n, 1, 6) == "walker"
end
local onIt, seen, trucks = "", 0, 0
-- the game stops a script for good that does too much in one tick, and a site can have two thousand pieces: some hundred of them a tick
local list, at, n = nil, 1, 0
local function occupied() -- nil: not through yet
	if not world or not world.machines then trucks = 2 return true end
	if not list then list, at, n = world.machines(), 1, 0 return nil end
	local p, f = body:position(), body:forward()
	local last = math.min(#list, at + 399)
	for k = at, last do
		local m = list[k]
		if m.position and not placed(m.name) then
			local dx, dz = m.position.x - p.x, m.position.z - p.z
			local z, x = dx * f.x + dz * f.z, dx * f.z - dz * f.x
			if math.abs(x) < WIDE and math.abs(z) < LONG + 3 and math.abs(m.position.y - p.y) < 8 then onIt = m.name n += 1 end
		end
	end
	at = last + 1
	if at <= #list then return nil end
	list, trucks = nil, n
	return trucks > 0
end

local function total() -- beds with a gap between them, or with quite different loads, are different beds
	local sum, last, any, most = 0, nil, false, 0
	for k = 0, 2 * LONG do
		local v = values[k]
		if v then
			any = true
			most = math.max(most, v)
			if not last then sum += v
			elseif math.abs(v - last) > math.max(0.3, 0.25 * math.max(v, last)) then sum += v end
		end
		last = v
	end
	if trucks == 1 then sum = most end -- one truck alone has one bed: while it rolls it can be met twice in one sweep
	return if any then sum else nil
end

local again = nil -- the points of the second look
local function holes() -- no answer, between two that had one: a gap between two trucks, or a question that went lost. Asked once more before it counts
	local list, from = {}, nil
	for k = 0, 2 * LONG do
		if values[k] then
			if from and k - from > 1 and k - from <= 5 then for j = from + 1, k - 1 do table.insert(list, j) end end
			from = k
		end
	end
	return list
end

function step(dt)
	local grid, plant = stl_grid, cz_asphalt
	if not grid or not grid.weigh then return end
	local p = body:position()
	wait -= dt
	if wait > 0 then return end
	if column == 0 and spot == 0 and try == 0 then
		if not plant or not plant.load then grid.weigh(p.x, p.z, 3, 0, "") wait = 2 return end
		local is = occupied()
		if is == nil then return end
		if not is then grid.weigh(p.x, p.z, 0, 0, "") wait = 0.5 return end
		values = {}
	end
	-- CZ answers at its next tick: a batch is asked, and asked again to hear the answers
	local f = body:forward()
	try += 1
	local top = #HEIGHTS * #ACROSS
	for k = spot, math.min(spot + AT_ONCE, top) - 1 do
		local z, y, x = column - LONG, HEIGHTS[k % #HEIGHTS + 1], ACROSS[k // #HEIGHTS + 1]
		local wx, wz = p.x + f.x * z + f.z * x, p.z + f.z * z - f.x * x
		local ok, v = pcall(plant.load, wx, p.y + y, wz)
		if ok and type(v) == "number" and v == v then
			values[column] = math.max(0, v)
			if v > 0.1 and plant.what then
				local good, name = pcall(plant.what, wx, p.y + y, wz)
				if good and type(name) == "string" then values.what = name end
			end
			spot = top
			break
		end
	end
	if spot < top then
		if try < TRIES then return end
		spot += AT_ONCE
	end
	try = 0
	if spot >= top then
		spot = 0
		if again then column = table.remove(again) or 2 * LONG + 1 else column += 1 end
		if column > 2 * LONG and not again then again = holes() column = table.remove(again) or 2 * LONG + 1 end
	end
	if column > 2 * LONG then
		again = nil
		local sum = total()
		if sum then seen = 0 else seen += 1 end
		if seen == 4 and grid.note then grid.note("a scale: " .. onIt .. " stands on it, but CZ finds no truck bed over the deck") end
		grid.weigh(p.x, p.z, if sum then 2 else 1, sum or 0, values.what or "")
		column, spot, wait = 0, 0, 0.4
	end
end
