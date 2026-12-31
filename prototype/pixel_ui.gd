extends Node2D
# Палитра, шрифт и геометрия панелей исходного цеха.
const INK := Color("291e1a")
const CREAM := Color("ffebbd")
const GOLD := Color("ffbd54")
const GREEN := Color("b9db80")
const CYAN := Color("96dddc")
const MUTED := Color("b9a78d")
const RED := Color("ff876a")
const COAL := Color("26231f")
const FONT := preload("res://art/font.png")
const WIDTH := preload("res://art/metrics.gd").WIDTH
var pointer := Vector2(-1, -1)
var targets := {}

func box(x, y, w, h, color):
	draw_rect(Rect2(x, y, w, h), color)

func frame(r: Rect2, color, size := 1):
	draw_rect(r.grow(-size * 0.5), color, false, size)

func plate(r: Rect2, color := Color("42362c"), rim := Color("95805f")):
	draw_rect(r.grow_individual(1, 1, 1, 2), INK)
	draw_rect(r, rim)
	draw_rect(r.grow(-1), color)
	box(r.position.x + 2, r.position.y + 2, r.size.x - 4, 1, color.lerp(CREAM, 0.137))

func panel(r: Rect2):
	draw_rect(Rect2(r.position + Vector2(6, 6), r.size), Color("211b18"))
	plate(r, Color("312c26"), Color("b2946c"))
	frame(r.grow(-4), Color("61513f"))
	for x in [r.position.x + 10, r.end.x - 11]:
		for y in [r.position.y + 10, r.end.y - 11]:
			draw_circle(Vector2(x, y), 3, INK)
			draw_circle(Vector2(x, y - 1), 2, Color("a18b69"))
			box(x - 1, y - 1, 3, 1, INK)

func bar(x, y, w, fraction, color, h := 5):
	box(x, y, w, h, Color("191714"))
	box(x, y, int(w * clampf(fraction, 0.0, 1.0)), h, color)

func glyph(code: int) -> int:
	if code >= 1040 and code <= 1103: return code - 1040 + 128
	if code == 1025: return 192
	if code == 1105: return 193
	return code if code < 128 else 45

func label(x, y, message: String, color := CREAM, align := 0):
	var pos := int(x)
	if align:
		var width := 0
		for i in message.length():
			width += WIDTH[glyph(message.unicode_at(i))]
		pos -= width / 2 if align == 1 else width
	for i in message.length():
		var k = glyph(message.unicode_at(i))
		var region = Rect2(k % 16 * 18, k / 16 * 20, 18, 20)
		draw_texture_rect_region(FONT, Rect2(pos, y, 18, 20), region, color)
		pos += WIDTH[k]

func button(key: String, r: Rect2, text: String, active := false, enabled := true):
	var hot := r.has_point(pointer) and enabled
	if enabled: targets[key] = r
	var bg := Color("9b5828") if active else Color("42362c")
	if hot: bg = Color("ac632a") if active else Color("65523b")
	plate(r, bg if enabled else Color("322d27"), GOLD if active or hot else Color("95805f"))
	label(r.get_center().x, r.get_center().y - 10, text, (GOLD if active else CREAM) if enabled else MUTED, 1)

func money(value: int) -> String:
	var raw := str(absi(value) / 100)
	var result := ""
	for i in raw.length():
		if i and (raw.length() - i) % 3 == 0: result += " "
		result += raw[i]
	if value % 100: result += ",%02d" % (absi(value) % 100)
	return ("-" if value < 0 else "") + result + " р."
