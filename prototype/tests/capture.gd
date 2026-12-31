extends RefCounted

var scene
var directory: String
var failed := false

func check(ok: bool, message: String):
	if not ok:
		failed = true
		push_error(message)

func to_tick(goal: int):
	var left = goal - scene.state.tick
	while left > 0:
		var n = mini(4, left)
		var advanced = scene.core.advance_us(n * 50000)
		if advanced != n:
			check(false, "Скорость прогона")
			break
		left -= n
	scene.refresh()
	check(scene.state.tick == goal, "Неверное время кадра")

func save(name: String):
	await RenderingServer.frame_post_draw
	var image: Image = scene.get_viewport().get_texture().get_image()
	check(image != null and image.get_size() == Vector2i(1280, 720), "Кадр %s" % name)
	check(image.save_png(directory.path_join(name + ".png")) == OK, "Запись %s" % name)
	print("CAPTURE ", name, " tick=", scene.state.tick, " cash=", scene.state.cash)

func click(target: String):
	check(scene.targets.has(target), "Нет кнопки " + target)
	if not scene.targets.has(target): return
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = true
	event.position = scene.targets[target].get_center()
	scene._input(event)
	await RenderingServer.frame_post_draw

func run(game, path: String) -> int:
	scene = game
	directory = path
	if DisplayServer.get_name() == "headless" or not path.is_absolute_path(): return 2
	DirAccess.make_dir_recursive_absolute(path)
	await save("01-start")
	await click("4")
	check(scene.state.speed == 4, "Кнопка x4")
	await click("pause")
	check(scene.state.speed == 0, "Пауза")
	await click("pause")
	check(scene.state.speed == 4, "Возобновление")
	await click("1")
	to_tick(301)
	await save("02-first")
	to_tick(5350)
	await save("03-melting")
	await click("trade")
	check(scene.modal == "market" and scene.offer.net == 128000, "Рынок")
	await save("04-market")
	await click("sell")
	check(scene.modal.is_empty() and scene.state.iron_truck == 60, "Отгрузка")
	to_tick(5650)
	await save("05-truck")
	to_tick(5949)
	check(scene.state.sales == 0, "Преждевременная оплата")
	to_tick(5950)
	check(scene.state.cash == 1564000, "Касса после оплаты")
	await save("06-payment")
	await click("cash")
	await save("07-account")
	await click("back")
	to_tick(14400)
	await save("08-end")
	await click("reset")
	check(scene.state.tick == 0 and scene.state.cash == 1600000, "Повтор смены")
	print("PROFIT_CAPTURE failures=", int(failed))
	return 1 if failed else 0
