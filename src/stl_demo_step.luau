-- The showcase starter: orders every piece of the list and has it set down in its place. What stands already is left alone, so it can go on after a break.
local body = machine.body("body")
local LIST = {
--LIST
}
local LABELS = {
--LABELS
}
local k, wait, ordered, tries, missed, inRow, began, shown, done = 1, 0, false, 0, 0, 0, 0, 0, false
local round = 1 -- the second time it only looks whether all of it still stands
local came, asked, why = 0, false, "" -- an order on its way; what the game said to the last one
local function spot(x, y, z)
	local p, f = body:position(), body:forward()
	local s = math.sqrt(f.x * f.x + f.z * f.z)
	local fx, fz = f.x / s, f.z / s
	return p.x + x * fz + z * fx, p.y + y, p.z - x * fx + z * fz, math.atan2(fx, fz)
end
function step(dt)
	if not loader or not stl_grid or not stl_grid.place or not stl_grid.order then return end
	if loader.is_host and not loader.is_host() then return end
	-- the names over the displays round you
	shown -= dt
	if shown <= 0 and began > 12 then
		shown = 0.5
		local me = loader.player_pos()
		if me then
			local near = {}
			for i, l in LABELS do
				local x, y, z = spot(l[2], l[3], l[4])
				local d = math.sqrt((x - me.x) ^ 2 + (z - me.z) ^ 2)
				if d < 32 then table.insert(near, { d, i, x, y, z, l[1] }) end
			end
			table.sort(near, function(a, b) return a[1] < b[1] end)
			for j = 1, math.min(12, #near) do local q = near[j] loader.marker("stl_demo" .. q[2], q[3], q[4], q[5], q[6], 0.8) end
		end
	end
	if done then return end
	began += dt
	if began < 12 then loader.show("stl_demo", string.format("Showcase: starts in %d s. Stand behind the sign. Demolish the sign to stop it", math.ceil(12 - began)), 0.5) return end
	loader.show("stl_demo", string.format(if round == 1 then "Showcase: %d of %d pieces%s" else "Showcase: looking it over, %d of %d%s", k - 1, #LIST, if why ~= "" then ". The game says: " .. why elseif missed > 0 then string.format(", %d did not come", missed) else ""), 0.5)
	wait -= dt
	if wait > 0 then return end
	local q = LIST[k]
	if not q and round == 1 then round = 2 k = 1 ordered, asked, tries, inRow, came, wait = false, false, 0, 0, 0, 4 return end
	if not q then done = true loader.toast(if missed > 0 then "The showcase stands, but for " .. missed .. " pieces: see modloader.log" else "The showcase stands. Save your game") return end
	local x, y, z, yaw = spot(q[2], q[3], q[4])
	local s = stl_grid.place(q[1], x, y, z, yaw + q[5])
	if s == 2 then k += 1 ordered, asked, tries, inRow, why = false, false, 0, 0, "" return end
	if s == 0 then
		if ordered and came < 6 then came += dt return end -- it is on the site, but not seen yet
		if not asked and tries >= 4 then
			loader.log("showcase: " .. q[1] .. " did not come")
			missed += 1 inRow += 1 k += 1 ordered, tries = false, 0
			if inRow >= 4 then done = true loader.toast("The showcase stopped: " .. (if why ~= "" then why else "nothing comes") .. ". See modloader.log") end
			return
		end
		if world and world.money and world.add_money and world.money() < 100000 then world.add_money(500000) end
		local r, text = stl_grid.order(q[1]) -- 1 asked, 2 it came, 3 refused, 4 this game cannot be asked
		if r == 1 then asked = true return end
		asked = false
		if r == 2 then ordered = true came = 0 tries += 1 why = "" return end
		why = text or ""
		if r == 4 then done = true loader.toast("The showcase cannot start: " .. why) return end
		wait = 2
		if not string.find(why, "seat") then tries += 1 end -- from a seat the game brings nothing: get out, and it goes on
		return
	end
	if s == 1 then
		if not ordered then ordered, asked, came = true, false, 0 tries = math.max(1, tries) end -- it can be here before the answer to the order is
		tries += dt / 6 -- it came, but does not settle in its place
		if tries > 3 then loader.log("showcase: " .. q[1] .. " did not get to its place") missed += 1 inRow += 1 k += 1 ordered, asked, tries = false, false, 0
			if inRow >= 4 then done = true loader.toast("The showcase stopped: pieces come but do not go to their places. Send modloader.log") end
		end
	end
end
