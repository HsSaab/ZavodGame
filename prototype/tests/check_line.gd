extends RefCounted

# Проверки выполняются и при экспорте, поэтому не полагаемся на assert().
var failures := 0

func check(ok: bool, message: String):
	if not ok:
		failures += 1
		push_error(message)

func press(scene, code: Key):
	var event := InputEventKey.new()
	event.keycode = code
	event.pressed = true
	scene._input(event)

func run(scene) -> int:
	var file = FileAccess.open("res://tests/baseline.csv.txt", FileAccess.READ)
	if file == null:
		push_error("Нет таблицы контрольных значений 0.3")
		return 1
	var columns = file.get_csv_line()
	var line = ProfitLine.new()
	var count := 0
	while file.get_position() < file.get_length():
		var row = file.get_csv_line()
		if row.size() != columns.size():
			push_error("Неполная строка эталона")
			return 1
		var goal := row[1].to_int()
		if goal == 0:
			line = ProfitLine.new()
			if row[0] == "0":
				line.toggle_order()
		var steps: int = goal - line.snapshot().tick
		while steps > 0:
			var n = mini(steps, 4)
			check(line.advance_us(n * 50000) == n, "Неполный шаг")
			steps -= n
		if goal == 5350 or goal == 6400:
			check(line.quote(60).net == 128000, "Расчёт партии")
			check(line.sell(60, false), "Продажа")
			check(not line.sell(60, false), "Повторная продажа")
		var state: Dictionary = line.snapshot()
		for j in columns.size():
			var key = columns[j]
			check(state.has(key) and int(state[key]) == row[j].to_int(),
				"%d / %s / %s вместо %s" % [goal, key, state.get(key), row[j]])
		if goal == 5950 or goal == 7000:
			check(state.payment == 128000 and state.paid_at == goal, "Отметка платежа")
		if state.closed:
			check(line.advance_us(50000) == 0 and line.snapshot() == state, "Закрытие дня")
		count += 1
	check(count == 24 and columns.size() == 20, "Размер таблицы 0.3")

	# Точное целое число микросекунд за одинаковые 10 секунд.
	for rate in [1, 2, 4]:
		var expected := {}
		for fps in [15, 30, 60, 144]:
			line = ProfitLine.new()
			check(line.set_speed(rate), "Скорость")
			for i in range(10 * fps):
				line.advance_us((i + 1) * 1000000 / fps - i * 1000000 / fps)
			var state: Dictionary = line.snapshot()
			check(state.tick == 200 * rate, "Время при %d FPS" % fps)
			if expected.is_empty():
				expected = state
			check(state == expected, "Состояние при %d FPS" % fps)
			line.toggle_pause()
			var paused: Dictionary = line.snapshot()
			check(line.advance_us(150000) == 0 and line.snapshot() == paused, "Пауза")
			line.toggle_pause()
			check(line.snapshot() == state, "Возобновление")
	line = ProfitLine.new()
	check(not line.set_speed(3), "Недопустимая скорость")
	check(not line.sell(60, true), "Пустая машина")
	check(line.advance_us(49999) == 0, "Остаток времени")
	line.toggle_pause()
	line.advance_us(180000)
	line.toggle_pause()
	check(line.advance_us(1) == 1, "Остаток после паузы")
	check(line.advance_us(1000000) == 4, "Лимит длинного кадра 0.3")
	for i in range(74):
		line.advance_us(200000)
	check(line.quote(60).net < 0 and not line.sell(60, false), "Предупреждение об убытке")
	check(line.sell(60, true), "Подтверждённая малая партия")
	press(scene, KEY_4)
	press(scene, KEY_M)
	scene.update_time(50000)
	check(scene.modal == "market" and scene.state.tick == 4, "Время на рынке")
	press(scene, KEY_SPACE)
	scene.update_time(50000)
	press(scene, KEY_ESCAPE)
	check(scene.state.speed == 0 and scene.state.tick == 4, "Пауза на рынке")
	press(scene, KEY_SPACE)
	scene.action("supply")
	scene.update_time(50000)
	check(scene.state.tick == 8, "Время в снабжении")
	press(scene, KEY_ESCAPE)
	press(scene, KEY_ESCAPE)
	scene.update_time(50000)
	check(scene.modal == "menu" and scene.state.tick == 8, "Пауза в меню")
	print("PROFIT_TEST rows=%d fields=%d rates=3 fps=4 failures=%d" % [count, columns.size(), failures])
	return 0 if failures == 0 else 1
