extends RefCounted

var game
var failed := 0
var folder := ""
var frames := 0

func check(ok: bool, reason: String):
	if not ok:
		failed += 1
		push_error(reason)

func key(code: int, control := false, unicode := 0):
	var event := InputEventKey.new()
	event.physical_keycode = code
	event.ctrl_pressed = control
	event.unicode = unicode
	event.pressed = true
	game.handle(event)

func click(x: int, y: int, drag_to := Vector2.ZERO):
	var event := InputEventMouseButton.new()
	event.position = Vector2(x,y)
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = true
	game.handle(event)
	if drag_to != Vector2.ZERO:
		var motion := InputEventMouseMotion.new()
		motion.position = drag_to
		motion.button_mask = MOUSE_BUTTON_MASK_LEFT
		game.handle(motion)
	event.pressed = false
	event.position = Vector2(-1,-1)
	game.handle(event)

func to_tick(goal: int):
	var left: int = goal - game.core.status().tick
	while left > 0:
		var n := mini(4,left)
		if game.core.advance_us(n * 50000) != n:
			check(false, "Время остановилось до шага %d" % goal)
			break
		left -= n
	game.state = game.core.status()
	check(game.state.tick == goal, "Неверный шаг %d" % goal)

func shot(id: String):
	game.present()
	if folder.is_empty(): return
	await RenderingServer.frame_post_draw
	var frame: Image = game.get_viewport().get_texture().get_image()
	check(frame.get_size() == Vector2i(1280,720), "Размер кадра")
	check(frame.save_png(folder.path_join(id + ".png")) == OK, "Снимок " + id)
	print("SHOT ", id, " day=", game.state.day, " tick=", game.state.tick, " cash=",game.state.cash)
	frames += 1

func baseline():
	var f := FileAccess.open("res://tests/baseline.csv.txt", FileAccess.READ)
	if not f:
		check(false, "Нет эталона 0.3")
		return
	var columns := f.get_csv_line()
	var count := 0
	while f.get_position() < f.get_length():
		var row := f.get_csv_line()
		if row.size() != columns.size():
			check(false, "Неполный эталон")
			break
		var goal := row[1].to_int()
		if not goal:
			check(game.core.scenario("manual" if row[0] == "0" else "auto"), "Старт")
		to_tick(goal)
		if goal in [5350,6400]:
			click(146,89)
			click(624,386)
			click(624,386)
			key(KEY_ESCAPE)
		var snap: Dictionary = game.core.checkpoint()
		for j in columns.size():
			var k := columns[j]
			check(snap.has(k) and int(snap[k]) == row[j].to_int(), "%d / %s" % [goal,k])
		count += 1
	check(count == 24 and columns.size() == 20, "Две таблицы по 12 точек")
	for rate in [1,2,4]:
		var expected := {}
		for fps in [15,30,60,144]:
			game.core.scenario("auto")
			key(KEY_0 + rate)
			for i in range(10 * fps):
				game.core.advance_us((i+1)*1000000/fps - i*1000000/fps)
			var snap: Dictionary = game.core.checkpoint()
			if expected.is_empty(): expected = snap
			check(snap.tick == 200 * rate and expected == snap, "Зависимость от FPS")
			key(KEY_SPACE)
			check(game.core.advance_us(150000) == 0, "Пауза")
			key(KEY_SPACE)
			check(game.core.checkpoint() == snap, "Состояние после паузы")
	game.core.scenario("auto")
	check(game.core.advance_us(49999) == 0, "Неполный шаг")
	key(KEY_SPACE)
	game.core.advance_us(180000)
	key(KEY_SPACE)
	check(game.core.advance_us(1) == 1 and game.core.advance_us(1000000) == 4, "Лимит интервала")
	print("BASELINE rows=",count," fields=",columns.size()," rates=3 fps=4")

func run(scene, capture: String, directory: String) -> int:
	game = scene
	folder = capture
	if not folder.is_empty():
		if DisplayServer.get_name() == "headless" or not folder.is_absolute_path(): return 2
		if DirAccess.make_dir_recursive_absolute(folder) != OK: return 3
	check(game.state.screen == 1 and game.state.slots == 0,"Главное меню")
	await shot("menu")
	click(190,308)
	check(game.state.screen == 2, "Новое предприятие")
	key(KEY_A,false,1040)
	key(KEY_BACKSPACE)
	click(820,438)
	check(game.state.panel == 4 and game.state.company == "Цех N 7","Старт и ввод текста")
	await shot("paper")
	click(640,626)
	await shot("start")
	var before := game.core.checkpoint() as Dictionary
	game.cursor = Vector2(740, 410)
	game.camera(Vector2.ZERO, 1)
	var camera: Vector3 = game.state.camera
	check(is_equal_approx(camera.z, 1.15), "Масштаб колеса")
	check(is_equal_approx(camera.x + 100.0/camera.z, 740.0), "Клетка под курсором")
	game.camera(Vector2(50, -20))
	check(game.state.camera.x > camera.x and game.state.camera.y < camera.y, "Сдвиг камеры")
	key(KEY_HOME)
	check(game.state.camera == Vector3(640, 360, 1) and before == game.core.checkpoint(), "Сброс камеры")
	key(KEY_SPACE)
	check(game.core.advance_us(100000) == 0,"Пауза")
	key(KEY_SPACE)
	to_tick(5350)
	check(game.state.stock == 64,"Первая партия")
	await shot("melting")
	click(146,89)
	check(game.state.panel == 1, "Рынок")
	await shot("shipping")
	click(624,386)
	check(game.state.truck == 60, "Отгрузка")
	key(KEY_ESCAPE)
	click(56,92)
	check(game.state.panel == 2,"НИИ")
	game.core.scenario("press")
	await shot("institute")
	click(1020,595)
	check(game.state.job >= 0,"Старт исследования")
	key(KEY_ESCAPE)
	click(53,668)
	check(game.state.project, "Старт проекта")
	click(140,268,Vector2(538,273))
	check(game.state.placed == 33, "Протяжка ленты")
	key(KEY_Z,true)
	check(game.state.placed == 23,"Отмена штриха")
	click(140,268,Vector2(538,273))
	await shot("project")
	click(1110,619)
	check(not game.state.project and game.state.placed == 33,"Подтверждение проекта")
	to_tick(14400)
	check(game.state.closed and game.state.press and game.state.sold == 60, "Закрытие дня")
	await shot("summary")
	click(630,549)
	check(game.state.day == 1 and game.state.panel == 4, "Следующий день")
	key(KEY_ESCAPE)
	key(KEY_F5)
	check(game.state.slots == 4, "Три автосохранения и быстрое")
	key(KEY_F9)
	check(game.state.day == 1 and not game.state.speed, "Загрузка на паузе")
	key(KEY_ESCAPE)
	click(720,242)
	check(game.state.screen == 3, "Архив")
	click(570,158)
	check(FileAccess.file_exists(directory.path_join("saves03/manual1.sav")), "Ручной слот")
	key(KEY_ESCAPE)
	key(KEY_ESCAPE)
	check(game.core.scenario("advanced"),"Многолинейный цех")
	await shot("route3")
	for id in ["recipe","choice","logistics","combiner","power","dispatch","heat","detail","accounts","month"]:
		check(game.core.scenario(id), "Сценарий " + id)
		await shot(id)
	check(game.state.history == 30,"Восстановление истории")
	baseline()
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--legacy="):
			var src: String = arg.trim_prefix("--legacy=").path_join("quick.sav")
			check(DirAccess.copy_absolute(src,directory.path_join("saves03/quick.sav")) == OK, "Копия DP03")
			game.core.scenario("auto")
			key(KEY_F9)
			check(game.state.tick == 5360 and not game.state.speed and game.state.job >= 0 and game.state.truck == 59,"DP03 из 0.3")
			key(KEY_SPACE)
			to_tick(5950)
			check(game.state.sold == 60,"Рейс из 0.3")
			print("LEGACY DP03 tick=",game.state.tick," sold=",game.state.sold)
	if not folder.is_empty(): check(frames == 19, "Комплект кадров")
	print("DIRTY_PROFIT days=30 frames=",frames," failures=",failed)
	return 0 if not failed else 1
