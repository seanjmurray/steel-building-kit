-- Taco Valley: the showcase map of the Steel Building Kit. This sign sets the valley up, keeps its tips filled, drills its wells, and keeps the list of
-- the places you have found. It works on the map "Taco Valley 2" only: the places are given in the map's own metres.

local LIST = { -- piece, x, height over its stop's ground, z, turned, stop, the ground's height the map was made with
--LIST
}
local STOPS = { -- key, name, x, z, near enough, ground, what it does, what to try, 1 if it counts
--STOPS
}
local FILL = { -- where a pile is kept up: x, z, radius, what, how high, ground, stop
--FILL
}
local WELLS = { -- x, z, turned, ground, stop, then where on it the pumpjack and the derrick stand
--WELLS
}
local SAMPLE = { gravel = { --GRAVEL }, duff = { --DUFF } }
local KEEP = KEEPER -- true in the map board: it runs the valley. The sign only builds it, and may be demolished afterwards
local DRILL, WHO = 200, "stl_demo"
local grid = stl_grid
local wellNow
local phase, k, wait, ordered, tries, missed, inRow, began, came, asked, why, round = "look", 1, 0, false, 0, 0, 0, 0, 0, false, "", 1
local shownAt, fillAt, wellAt, found, counted, dy, mats, drillFrom = 0, 0, 0, {}, 0, {}, {}, {}
for _, s in STOPS do if s[9] == 1 then counted += 1 end end
local ALL = counted
local up, have, need, lookAt = nil, {}, {}, 0 -- which stops stand: the valley can be set up in parts

local function off(n) -- how far this stop's ground is from what the map was made with
	if dy[n] then return dy[n] end
	local s = STOPS[n]
	local h = terrain.height(s[3], s[4])
	if not h then return 0 end
	dy[n] = if math.abs(h - s[6]) < 1.2 then h - s[6] else 0
	return dy[n]
end
local function here() -- is this the valley?
	local fits, asked_ = 0, 0
	for _, s in STOPS do
		if s[9] == 1 and s[1] ~= "bridge" and s[1] ~= "intake" and s[1] ~= "wheel" then
			local h = terrain.height(s[3], s[4])
			if h then asked_ += 1 if math.abs(h - s[6]) < 4 then fits += 1 end end
		end
	end
	return asked_ > 0 and fits >= asked_ - 2 and terrain.height(LAKE_X, LAKE_Z) ~= nil and math.abs(terrain.height(LAKE_X, LAKE_Z) - LAKE_Y) < 3
end
-- the game stops a script for good that does more than 10000 steps in a tick. So the kit's own code looks for pieces, and the list is gone through bit by bit
local function near(name, x, z, within) return (grid.find(name, x, z, within)) end -- a piece of this kind at this place
local ck, cn = 1, 0
local function count() -- how many of the list stand already; nil: not through yet
	if ck == 1 then cn, have, need = 0, {}, {} end
	local last = math.min(#LIST, ck + 39)
	for k = ck, last do
		local q = LIST[k]
		need[q[6]] = (need[q[6]] or 0) + 1
		if grid.find(q[1], q[2], q[4], 2) then cn += 1 have[q[6]] = (have[q[6]] or 0) + 1 end
	end
	ck = last + 1
	if ck <= #LIST then return nil end
	ck, up, counted = 1, {}, 0
	for i, s in STOPS do
		up[i] = need[i] ~= nil and (have[i] or 0) >= need[i] * 0.8
		if up[i] and s[9] == 1 then counted += 1 end
	end
	return cn
end
local function set(q) -- one piece: ordered, then set down. true when it stands or cannot come
	local x, y, z, yaw = q[2], q[7] + q[3] + off(q[6]), q[4], q[5]
	local s = grid.place(q[1], x, y, z, yaw)
	local function nextOne() ordered, asked, tries, came = false, false, 0, 0 return true end
	if s == 2 then inRow, why = 0, "" return nextOne() end
	if s == 0 then
		if ordered and came < 6 then return false end -- on the site, but not seen yet
		if not asked and tries >= 4 then loader.log("Taco Valley: " .. q[1] .. " did not come") missed += 1 inRow += 1 return nextOne() end
		if world and world.money and world.add_money and world.money() < 200000 then world.add_money(1000000) end
		local r, text = grid.order(q[1]) -- 1 asked, 2 it came, 3 refused, 4 this game cannot be asked
		if r == 1 then asked = true return false end
		asked = false
		if r == 2 then ordered = true came = 0 tries += 1 why = "" return false end
		why = text or ""
		if r == 4 then phase = "stopped" return false end
		wait = 2
		if not string.find(why, "seat") then tries += 1 end -- from a seat the game brings nothing: get out, and it goes on
	elseif s == 1 then
		if round == 1 and phase == "build" and grid.sent and grid.sent() == 1 then inRow, why = 0, "" return nextOne() end -- it settles while the next one comes; the second round looks at it again
		if not ordered then ordered, asked, came = true, false, 0 tries = math.max(1, tries) end
		tries += 1 / 360
		if tries > 3 then loader.log("Taco Valley: " .. q[1] .. " did not get to its place") missed += 1 inRow += 1 return nextOne() end
	end
	return false
end
local function keepUp() -- the tips and the bunker never run dry
	for _, f in FILL do
		if up and not up[f[7]] then continue end
		local h = terrain.height(f[1], f[2])
		local m = mats[f[4]]
		if m == nil then
			local p = SAMPLE[f[4]]
			local g = terrain.height(p[1], p[2])
			local name, id
			if g then name, id = terrain.material(p[1], g - 0.1, p[2]) end
			m = if name and id and string.find(string.lower(name), f[4], 1, true) then id else false
			mats[f[4]] = m
			if not m then loader.log("Taco Valley: no " .. f[4] .. " to copy, there lies " .. tostring(name)) end
		end
		if h and m and h < f[6] + f[5] - 0.5 then terrain.fill(f[1], f[2], f[3], 0.5, m) end
	end
end
local function wells() -- a derrick for three minutes, then a pumpjack
	for i, w in WELLS do
		if drillFrom[i] ~= "done" and near("stl_well_f", w[1], w[2], 3) then
			if near("stl_pjack", w[1], w[2], 5) then drillFrom[i] = "done"
			else
				local rig = near("stl_derrick", w[1], w[2], 5)
				if rig and not drillFrom[i] then drillFrom[i] = began end
				if rig and began - drillFrom[i] > DRILL then world.remove(rig) drillFrom[i] = "pump"
				elseif not rig then
					if drillFrom[i] == "pump" then return { "stl_pjack", w[1] + w[6], w[7], w[2] + w[8], w[3], w[5], w[4] } end
					if not drillFrom[i] then return { "stl_derrick", w[1] + w[9], w[10], w[2] + w[11], w[3], w[5], w[4] } end
				end
			end
		end
	end
	return nil
end
local DIR = { "south", "south-east", "east", "north-east", "north", "north-west", "west", "south-west" }
local function guide(me)
	local n, at, todo, dist = 0, nil, nil, 1e9
	for i, s in STOPS do
		if s[9] == 1 and (not up or up[i]) then
			local d = math.sqrt((s[3] - me.x) ^ 2 + (s[4] - me.z) ^ 2)
			if d < s[5] and not found[i] then
				found[i] = true
				if store then store.set(WHO, s[1], true) end
				local c = 0
				for j, t in STOPS do if t[9] == 1 and found[j] and (not up or up[j]) then c += 1 end end
				loader.toast(if c == counted then "Found: " .. s[2] .. (if counted < ALL then ". That is all that stands. F6 > Site sets up more of the valley" else ". That is all of Taco Valley. Now build your own") else string.format("Found: %s. %d of %d", s[2], c, counted))
			end
			if found[i] then n += 1 elseif d < dist then todo, dist = i, d end
			if d < s[5] and (not at or d < at[2]) then at = { i, d } end
			if d > s[5] * 0.7 and (found[i] and d < 110 or not found[i] and d < 200) then loader.marker(WHO .. i, s[3], s[6] + off(i) + 14, s[4], if found[i] then s[2] else "?", 0.9) end
		end
	end
	local line = string.format("Taco Valley: %d of %d places found", n, counted)
	if todo then
		local s = STOPS[todo]
		local a = math.atan2(s[3] - me.x, s[4] - me.z)
		line ..= string.format(". The next is %d m %s", math.floor(dist / 10 + 0.5) * 10, DIR[(math.floor(a / (math.pi / 4) + 0.5) % 8) + 1])
	end
	loader.show(WHO, line, 0.9)
	if at then
		local s = STOPS[at[1]]
		loader.show(WHO .. "a", s[2] .. ". " .. s[7], 0.9)
		loader.show(WHO .. "b", "Try: " .. s[8], 0.9)
	end
end
function step(dt)
	if not loader or not terrain or not terrain.height or not grid or not grid.place or not grid.order then return end
	if not grid.find then loader.show(WHO, "Taco Valley needs the Steel Building Kit 1.2.25 or newer", 0.5) return end
	began += dt
	came += dt
	local me = loader.player_pos()
	if phase == "look" then
		if began < 3 then return end
		local fits = here()
		if KEEP and grid.map and grid.map(if fits then 1 else 0) == 1 then -- it was only sent to look at the map, and this is another one
			phase = "elsewhere"
			for _, m in world.machines() do if string.sub(m.name, 1, 24) == "delivered_stl_demo_board" then world.remove(m.name) end end
			return
		end
		if not fits then phase = "elsewhere" loader.toast('This sign belongs on the map "Taco Valley 2"') return end
		if ck == 1 and store then for i, s in STOPS do if store.get(WHO, s[1]) then found[i] = true end end end
		local n = count()
		if n == nil then return end
		phase = if KEEP then (if counted > 0 then "stands" else "later") else (if n > #LIST * 0.8 then "done" else "wait")
		began = 0
		return
	end
	if phase == "elsewhere" then loader.show(WHO, 'This sign belongs on the map "Taco Valley 2". Nothing is built here', 0.5) return end
	local host = not loader.is_host or loader.is_host()
	if phase == "done" then return end
	local laying = grid.count and grid.count("laying") == 1 -- the kit is still setting pieces down: nothing else is ordered until it is through
	if phase == "later" then if laying then began, ck = 0, 1 elseif began > 5 then
			local n = count()
			if n then began = 0 if counted > 0 then phase = "stands" lookAt = 30 loader.log("Taco Valley: " .. n .. " of " .. #LIST .. " pieces stand, " .. counted .. " of " .. ALL .. " places. The map board keeps them running") end end
		end return end
	if phase == "wait" and host then
		if began < 10 then loader.show(WHO, string.format("Taco Valley: starts in %d s. Stay on foot and stand clear. Demolish the sign to stop it", math.ceil(10 - began)), 0.5) return end
		if store then store.clear(WHO) end
		found, phase = {}, "build"
		return
	end
	wait -= dt
	if phase == "build" and host then
		loader.show(WHO, string.format(if round == 1 then "Taco Valley: %d of %d pieces%s" else "Taco Valley: looking it over, %d of %d%s", k - 1, #LIST, if why ~= "" then ". The game says: " .. why elseif missed > 0 then string.format(", %d did not come", missed) else ". Stay on foot"), 0.5)
		if wait > 0 then return end
		local q = LIST[k]
		if not q then
			if round == 1 then round, k, wait, inRow = 2, 1, 4, 0 return end
			phase = "done"
			loader.toast(if missed > 0 then "The valley stands, but for " .. missed .. " pieces: see modloader.log" else "The valley stands. Save your game, then go exploring. You can demolish the starter sign now")
			return
		end
		if set(q) then k += 1 end
		if inRow >= 4 then phase = "stopped" end
		if phase == "stopped" then loader.toast("The valley stopped: " .. (if why ~= "" then why else "pieces do not come") .. ". Send modloader.log") end
		return
	end
	if phase == "stopped" then return end
	if KEEP then
		if laying then phase, began, ck = "later", 0, 1 return end -- another part comes: look again when it is through
		lookAt -= dt
		if lookAt <= 0 and count() then lookAt = 30 end
	end
	if host then
		fillAt -= dt
		if fillAt <= 0 then fillAt = 4 keepUp() end
		if wait <= 0 and not laying then
			wellAt -= dt
			if not wellNow and wellAt <= 0 then wellAt = 3 wellNow = wells() ordered, asked, tries, came = false, false, 0, 0 end
			if wellNow and set(wellNow) then wellNow = nil wellAt = 3 end
		end
	end
	shownAt -= dt
	if shownAt <= 0 and me then shownAt = 0.5 guide(me) end
end
