extends "res://pixel_ui.gd"
# Экранная проекция не участвует в расчёте портов или транспорта.
const ORIGIN := Vector2(112, 150)
const TILE := Vector2(44, 36)
const FLOOR := preload("res://art/workshop.png")
const BELT := preload("res://art/belt.png")
const ORE := preload("res://art/ore.png")
const IRON := preload("res://art/iron.png")
const TRUCK := preload("res://art/truck.png")
const FURNACE := preload("res://art/furnace.png")
const INLET := preload("res://art/inlet.png")
const OUTLET := preload("res://art/outlet.png")
const INPUT := preload("res://art/dock_in.png")
const OUTPUT := preload("res://art/dock_out.png")
const SHUT := preload("res://art/dock_closed.png")
var fire: Array[Texture2D] = []
var state: Dictionary

func grid(x, y) -> Vector2:
	return ORIGIN + Vector2(x, y) * TILE

func draw_dock(outgoing: bool, id: int):
	var x := 1176 if outgoing else 12
	var y := 151 + int(state.gates[id]) * 36
	var active := id == 0
	var dock_rect := Rect2(x, y, 92, 69)
	draw_texture((OUTPUT if outgoing else INPUT) if active else SHUT, Vector2(x - 3, y - 1))
	if active:
		var stock: int = state.iron_dock if outgoing else state.ore
		var loaded: int = state.iron_truck if outgoing else state.ore_truck
		if loaded:
			draw_texture(TRUCK, Vector2(x + 18, y + 12))
		else:
			for i in mini(6, (stock + 9) / 10):
				draw_texture(IRON if outgoing else ORE, Vector2(x + 18 + i % 3 * 19, y + 20 + i / 3 * 15))
		bar(x + 9, y + 58, 74, stock / 120.0, GOLD if outgoing else GREEN)
		if dock_rect.has_point(pointer): frame(dock_rect.grow(-4), GOLD, 2)
		targets["market" if outgoing else "supply"] = dock_rect
	else:
		label(x + 46, y + 22, "+ ", MUTED, 1)
	box(x + 24, y + 1, 44, 19, INK)
	label(x + 46, y, "%02d" % (id + 1), CREAM if active else MUTED, 1)

func draw_port(data: Vector4i, sprite: Texture2D):
	draw_texture(sprite, grid(data.x, data.y) + Vector2(16 + data.z * 19, 12 + data.w * 15))

func field():
	draw_texture(FLOOR, Vector2.ZERO)
	var shade = int(32 + 31 * cos(TAU * state.tick / state.day_ticks))
	box(0, 61, 1280, 530, Color("182338", shade / 255.0))
	for id in state.gates.size():
		draw_dock(false, id)
		draw_dock(true, id)
	var belts: PackedInt32Array = state.belts
	for i in range(0, belts.size(), 4):
		var pos = grid(belts[i], belts[i + 1])
		draw_texture(BELT, pos + Vector2(0, 6))
		if belts[i + 2]:
			var offset = belts[i + 3] * 36 / 1000 - 18
			draw_texture(ORE if belts[i + 2] == 1 else IRON, pos + Vector2(13 + offset, 9))
	var f = grid(state.furnace.x, state.furnace.y)
	var burning: bool = state.oven_in_progress != 0
	draw_texture(fire[state.tick / 2 % fire.size()] if burning else FURNACE, f - Vector2(0, 14))
	draw_port(state.inlet, INLET)
	draw_port(state.outlet, OUTLET)
	if burning: bar(f.x + 20, f.y + 58, 47, 1.0 - float(state.left) / state.total, GREEN, 4)
