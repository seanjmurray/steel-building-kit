-- The beam shear: while the jaws are being closed on something, it tells the Steel Building Kit's code where they are. The code knows which piece that is, how
-- long it holds out, what it is cut into and what comes down with it. This runs on the game of whoever works the excavator.
local rotor = machine.body("rotor")
local _, shut = machine.joint_range("jaw")
local told = 0
local done = false -- it cut something: the jaws have to be let go before they bite again. What they hold can be carried meanwhile

function step(dt)
	told -= dt
	if machine.lever("jaws") < 0.3 then done = false return end
	if done then return end
	local grid = stl_grid
	if not loader or not loader.show then return end
	if not grid or not grid.shear then
		if told <= 0 then told = 20 loader.show("stl_shear", "The beam shear needs the Steel Building Kit 1.2.30 and Grid and Contracts", 6) end
		return
	end
	local at = machine.joint("jaw")
	-- closing on something: the ram pushes, the jaw stands, and it is not simply shut
	if at > shut - 1.5 or machine.joint_load("jaw") < 0.35 or math.abs(machine.joint_speed("jaw")) > 12 then return end
	local p = rotor:position() + rotor:forward() * 1.30 - rotor:up() * 0.02
	local a = rotor:forward()
	local state, text, name, pay = grid.shear(p.x, p.y, p.z, a.x, a.y, a.z)
	if text and text ~= "" then loader.show("stl_shear", text, if state == 1 then 0.3 else 3) end
	if state and state >= 2 then done = true end
	if state == 3 and name and world and world.remove and (not loader.is_host or loader.is_host()) then
		if world.remove(name) and world.add_money and pay and pay > 0 then world.add_money(pay) end
	end
end
