extends Node2D

const CENTER := Vector2(640, 360)
const KEYS = preload("res://keys.gd")
var core := ProfitSession.new()
var state: Dictionary
var scripted := false
var previous_us := 0
var dirty := true
var last_window := Vector3i(-1, -1, -1)
var scan_codes := KEYS.bindings()
var cursor := Vector2(-1, -1)
var held := false
var field_texture: ImageTexture

func _ready():
	var args := OS.get_cmdline_user_args()
	var capture := ""
	for arg in args:
		if arg.begins_with("--capture="): capture = arg.trim_prefix("--capture=")
	scripted = "--test" in args or not capture.is_empty()
	var root := "user://"
	if scripted:
		root += "verification-%d-%d/" % [OS.get_process_id(), Time.get_ticks_usec()]
	var labels := {}
	for key in scan_codes:
		labels[scan_codes[key]] = OS.get_keycode_string(key)
	var directory := ProjectSettings.globalize_path(root)
	core.open(directory, labels, scripted)
	state = core.status()
	previous_us = Time.get_ticks_usec()
	if scripted:
		var suite = preload("res://tests/integration.gd").new()
		var result: int = await suite.run(self, capture, directory)
		get_tree().quit(result)
	else:
		present()

func apply_window():
	var options: Vector3i = state.window
	if scripted or last_window == options or DisplayServer.get_name() == "headless": return
	last_window = options
	var win := get_window()
	win.mode = Window.MODE_FULLSCREEN if options.y else Window.MODE_WINDOWED
	if not options.y:
		win.size = Vector2i(1280,720) + options.x * Vector2i(320,180)
		win.move_to_center()
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if options.z else DisplayServer.VSYNC_DISABLED)

func present():
	state = core.status()
	if not state.running:
		get_tree().quit()
		return
	apply_window()
	$Yard.visible = state.title
	$Factory.visible = not state.title
	if not state.title:
		var view: Vector3 = state.camera
		if DisplayServer.get_name() != "headless":
			var frame := Image.create_from_data(1280,720,false,Image.FORMAT_RGBA8,core.workshop_pixels())
			if not field_texture:
				field_texture = ImageTexture.create_from_image(frame)
				$Factory.texture = field_texture
			else:
				field_texture.update(frame)
		$Factory.scale = Vector2.ONE * view.z
		$Factory.position = CENTER - Vector2(view.x, view.y) * view.z
	$Panels.show_batch(core.interface_batch(), state.scale)
	dirty = false

func send(kind: String, data := Vector4.ZERO, text := ""):
	core.command(kind, data, text)
	state = core.status()
	dirty = true

func pointer(point: Vector2, button: int, down: bool):
	cursor = point
	held = down
	var local := CENTER + (point - CENTER) / float(state.scale)
	send("pointer", Vector4(local.x, local.y, button, 1 if down else 0))

func camera(pan: Vector2, steps := 0.0):
	if state.screen or state.panel: return
	var old: Vector3 = state.camera
	var factor := clampf(old.z * pow(1.15, steps), 0.75, 2.5)
	var at := Vector2(old.x, old.y) + pan / old.z
	at += (cursor - CENTER) * (1.0 / old.z - 1.0 / factor)
	send("camera", Vector4(at.x, at.y, factor, 0))

func update_time(elapsed: int):
	var tip: String = state.tip
	var moved := core.advance_us(elapsed)
	if moved or not tip.is_empty():
		state = core.status()
		dirty = dirty or moved > 0 or state.tip != tip

func advance():
	if scripted: return
	var now := Time.get_ticks_usec()
	var elapsed := now - previous_us
	previous_us = now
	if not state.screen and not state.panel:
		var move := Vector2(int(Input.is_physical_key_pressed(KEY_D)) - int(Input.is_physical_key_pressed(KEY_A)),
			int(Input.is_physical_key_pressed(KEY_S)) - int(Input.is_physical_key_pressed(KEY_W)))
		if move != Vector2.ZERO:
			camera(move * minf(elapsed / 1000000.0, 0.2) * 140.0 * (state.sensitivity + 1))
	update_time(elapsed)

func _process(_delta):
	if scripted: return
	advance()
	if dirty: present()

func _notification(what):
	if what == NOTIFICATION_WM_WINDOW_FOCUS_OUT and held and not state.is_empty():
		pointer(cursor, 0, false)

func _input(event):
	if state.is_empty() or scripted: return
	advance()
	handle(event)

func handle(event: InputEvent):
	if event is InputEventMouseMotion:
		if event.button_mask & MOUSE_BUTTON_MASK_MIDDLE:
			camera(-event.relative)
		pointer(event.position, 0, bool(event.button_mask & MOUSE_BUTTON_MASK_LEFT))
	elif event is InputEventMouseButton:
		cursor = event.position
		match event.button_index:
			MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN:
				if event.pressed: camera(Vector2.ZERO, 1 if event.button_index == MOUSE_BUTTON_WHEEL_UP else -1)
			MOUSE_BUTTON_LEFT: pointer(cursor, 1 if event.pressed else 0, event.pressed)
			MOUSE_BUTTON_RIGHT:
				if event.pressed: pointer(cursor, 2, held)
	elif event is InputEventKey and event.pressed:
		var code: int = event.physical_keycode if event.physical_keycode else event.keycode
		if not event.echo and scan_codes.has(code):
			send("key", Vector4(scan_codes[code], int(event.ctrl_pressed), 0, 0))
		if state.screen == 2 and event.unicode >= 32 and not event.ctrl_pressed:
			send("text", Vector4.ZERO, String.chr(event.unicode))
