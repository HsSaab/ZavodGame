extends Node2D
# Один пакет на все окна. Цвета и растровые маски взяты из ресурсов 0.3.
const FONT := preload("res://art/font.png")
const STRIDE := 7
var primitives := PackedInt32Array()

func show_batch(data: PackedInt32Array, factor: float):
	primitives = data
	scale = Vector2.ONE * factor
	position = Vector2(640, 360) * (1.0 - factor)
	queue_redraw()

func _draw():
	for i in range(0, primitives.size(), STRIDE):
		var dest := Rect2(primitives[i], primitives[i + 1], primitives[i + 2], primitives[i + 3])
		var color := Color.hex((primitives[i + 4] << 8) | primitives[i + 5])
		var glyph := primitives[i + 6]
		if glyph < 0:
			draw_rect(dest, color)
		else:
			var source := Rect2(glyph % 16 * 18, glyph / 16 * 20, dest.size.x * 20.0 / dest.size.y, 20)
			draw_texture_rect_region(FONT, dest, source, color)
