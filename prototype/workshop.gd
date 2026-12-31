extends "res://field.gd"

var core := ProfitLine.new()
var modal := ""
var limit := 60
var confirm_loss := false
var previous_us := 0
var scripted := false
var offer: Dictionary

func _ready():
	for i in 15:
		fire.append(load("res://art/fire_%02d.png" % i))
	refresh()
	previous_us = Time.get_ticks_usec()
	for arg in OS.get_cmdline_user_args():
		if arg == "--test":
			scripted = true
			get_tree().quit(preload("res://tests/check_line.gd").new().run(self))
			return
		if arg.begins_with("--capture="):
			scripted = true
			var test = preload("res://tests/capture.gd").new()
			var result = await test.run(self, arg.trim_prefix("--capture="))
			get_tree().quit(result)
			return

func refresh():
	state = core.snapshot()
	offer = core.quote(limit)
	if state.closed: modal = "end"
	queue_redraw()

func update_time(elapsed_us: int):
	# Рынок и снабжение соответствуют Shop из src/floor.h.
	if modal in ["", "market", "supply"] and core.advance_us(elapsed_us):
		refresh()

func advance():
	var now := Time.get_ticks_usec()
	if not scripted: update_time(now - previous_us)
	previous_us = now

func _process(_delta):
	advance()

func _input(event):
	if event is InputEventMouseMotion:
		pointer = event.position
		queue_redraw()
	elif event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
		for key in targets:
			if targets[key].has_point(event.position):
				action(key)
				return
	elif event is InputEventKey and event.pressed and not event.echo:
		if event.keycode == KEY_ESCAPE:
			action("menu" if modal.is_empty() else "close")
		elif event.keycode == KEY_SPACE and modal in ["market", "supply"]:
			action("pause")
		elif modal.is_empty():
			match event.keycode:
				KEY_SPACE: action("pause")
				KEY_1, KEY_2, KEY_4: action(str(event.keycode - KEY_0))
				KEY_M: action("market")

func action(key: String):
	if key in ["open_market", "trade"]: key = "market"
	if key == "open_supply": key = "supply"
	if key == "back": key = "close"
	advance()
	if state.closed and key not in ["reset", "quit"]: return
	if key != "sell": confirm_loss = false
	match key:
		"pause": core.toggle_pause()
		"1", "2", "4": core.set_speed(int(key))
		"market", "supply", "menu", "cash", "help", "restart":
			modal = key
			limit = 60
		"close": modal = ""
		"auto": core.toggle_order()
		"less": limit = maxi(1, limit - 1)
		"more": limit = mini(60, limit + 1)
		"all": limit = 60
		"sell":
			if offer.net < 0 and not confirm_loss:
				confirm_loss = true
			elif core.sell(limit, confirm_loss):
				modal = ""
				confirm_loss = false
		"reset":
			core = ProfitLine.new()
			modal = ""
			limit = 60
		"quit": get_tree().quit()
	targets.clear()
	refresh()

func clock_face():
	var c := Vector2(640, 36)
	draw_circle(c, 36, INK)
	draw_circle(c, 34, Color("b9a888"))
	draw_circle(c, 31, Color("35312b"))
	for j in 12:
		draw_circle(c + (Vector2.UP.rotated(j * TAU / 12) * 26).round(), 1 if j % 3 else 2, CREAM)
	for minute in [false, true]:
		var angle: float = state.tick * TAU / (600.0 if minute else 7200.0)
		var offset = Vector2.UP.rotated(angle) * (23 if minute else 15)
		draw_line(c, c + offset.round(), CREAM if minute else GOLD, 2)
	draw_circle(c, 3, GOLD)

func header():
	box(0, 0, 1280, 62, COAL)
	box(0, 61, 1280, 2, Color("b69256"))
	label(19, 7, "ДЕНЬ 1", GOLD)
	label(19, 30, state.date)
	button("pause", Rect2(163, 13, 48, 36), "II", state.speed == 0)
	for i in 3:
		var rate = [1, 2, 4][i]
		button(str(rate), Rect2(216 + i * 53, 13, 48, 36), "x%d" % rate, state.speed == rate)
	label(493, 20, state.company if state.speed else "ПАУЗА", GOLD, 1)
	clock_face()
	label(688, 21, "%02d:%02d" % [state.tick / 600, state.tick % 600 / 10])
	button("cash", Rect2(769, 13, 206, 36), money(state.available))
	plate(Rect2(984, 13, 175, 36))
	label(1071, 21, "%.1f / %d кВт" % [state.load_kw, state.power_kw], CREAM, 1)
	button("menu", Rect2(1168, 13, 99, 36), "Меню")
	button("open_market", Rect2(12, 77, 100, 34), "Рынок")
	button("open_supply", Rect2(117, 77, 125, 34), "Снабжение")
	button("help", Rect2(247, 77, 100, 34), "Помощь")
	plate(Rect2(999, 77, 268, 34), COAL)
	label(1133, 84, "DIRTY PROFIT  /  0.3.1  ТЕСТ", MUTED, 1)

func dashboard():
	box(0, 589, 1280, 131, Color("28251f"))
	box(0, 589, 1280, 2, Color("a48a62"))
	for x in [13, 432, 851]:
		plate(Rect2(x, 602, 405, 106), Color("362f27"), Color("80694c"))
		box(x + 13, 640, 379, 1, Color("64503c"))
	draw_texture(ORE, Vector2(27, 613))
	label(53, 612, "ПРИЁМ 01", GOLD)
	label(403, 612, "Руда   %d / 120" % state.ore, CREAM, 2)
	label(28, 651, "Автозаказ" if state.auto_order else "Без автозаказа", GREEN if state.auto_order else MUTED)
	label(403, 651, ("В машине   %d" % state.ore_truck) if state.ore_truck else "На ленте   %d" % state.belt_ore, CREAM, 2)
	bar(28, 686, 375, state.ore / 120.0, GREEN, 7)
	label(447, 612, "ПЕЧЬ I", GOLD)
	label(821, 612, "Выпуск   %d" % state.iron_made, CREAM, 2)
	var statuses = ["Ожидание", "Нет рецепта", "Ждёт руду", "Выход занят", "Нет мощности", "Плавка железа", "Долг за энергию"]
	label(447, 651, statuses[state.state], GREEN if state.oven_in_progress else MUTED)
	label(821, 651, "Вход   %d / %d" % [state.oven_ore, state.capacity], CREAM, 2)
	bar(447, 686, 375, 1.0 - float(state.left) / state.total if state.oven_in_progress else 0, GOLD, 7)
	draw_texture(IRON, Vector2(866, 613))
	label(891, 612, "ОТГРУЗКА 01", GOLD)
	label(1241, 612, "Железо   %d / 120" % state.iron_dock, CREAM, 2)
	if state.iron_truck:
		label(866, 651, "Погрузка   %d / %d" % [state.order_size - state.iron_truck, state.order_size], CYAN)
		label(1241, 651, money(state.expected), CREAM, 2)
		bar(866, 686, 375, 1.0 - float(state.iron_truck) / state.order_size, CYAN, 7)
	else:
		var left_text = "Продано   %d" % state.sold if state.sold else "%d р. за слиток" % state.unit
		label(866, 661, left_text)
		var caption = "На рынок" if not state.wait else "Перерыв   %d с" % ceili(state.wait / 20.0)
		button("trade", Rect2(1045, 652, 196, 43), caption, offer.ready, state.wait == 0)
	if state.paid_at >= 0 and state.tick - state.paid_at < 400:
		plate(Rect2(431, 516, 418, 44), COAL, GREEN)
		label(640, 528, "Рейс завершён     " + ("+" if state.payment > 0 else "") + money(state.payment), GREEN if state.payment > 0 else RED, 1)

func trade_panel():
	draw_texture(IRON, Vector2(355, 251))
	label(386, 250, "Железо   /   %d р. за единицу" % state.unit)
	label(927, 250, "В доке   %d / 120" % state.iron_dock, CREAM, 2)
	bar(354, 281, 572, state.iron_dock / 120.0, GOLD)
	button("less", Rect2(354, 306, 44, 38), "-", false, limit > 1)
	label(497, 315, "До %d ед." % limit, CREAM, 1)
	button("more", Rect2(596, 306, 44, 38), "+", false, limit < 60)
	button("all", Rect2(648, 306, 130, 38), "Полная")
	label(927, 315, "Груз   %d" % offer.count, GOLD, 2)
	for i in 3:
		label(354, 362 + 26 * i, ["Выручка", "Перевозка", "К зачислению"][i], MUTED)
		var value = [offer.gross, offer.net - offer.gross, offer.net][i]
		label(927, 362 + 26 * i, money(value), (GREEN if value >= 0 else RED) if i == 2 else CREAM, 2)
	var text = "Отправить груз"
	if not offer.count: text = "Дождитесь железа в правом доке"
	if state.wait: text = "Перерыв между рейсами"
	if state.iron_truck: text = "Идёт погрузка"
	if offer.ready and offer.net < 0: text = "Подтвердить убыток" if confirm_loss else "Убыточная партия / продолжить?"
	button("sell", Rect2(354, 455, 572, 43), text, offer.ready, offer.ready)

func overlay():
	targets.clear()
	box(0, 0, 1280, 720, Color("18130ed0"))
	panel(Rect2(324, 172, 632, 376))
	var title = {"market":"РЫНОК   /   ОТГРУЗКА 01", "cash":"СЧЁТ   /   ПЕРВАЯ СМЕНА",
		"supply":"СНАБЖЕНИЕ   /   ПРИЁМ 01", "menu":"DIRTY PROFIT   /   ПРОТОТИП 0.3.1",
		"help":"УПРАВЛЕНИЕ   /   ПЕРВАЯ ЛИНИЯ", "end":"ИТОГ СМЕНЫ", "restart":"НАЧАТЬ ЗАНОВО?"}
	label(354, 196, title[modal], GOLD)
	if modal != "end": button("back", Rect2(885, 190, 41, 32), "X")
	box(352, 232, 576, 1, Color("937754"))
	match modal:
		"market": trade_panel()
		"supply":
			label(354, 260, "Железная руда   /   запас %d из 120" % state.ore)
			bar(354, 300, 572, state.ore / 120.0, GREEN)
			label(354, 331, "В машине   %d        На ленте   %d" % [state.ore_truck, state.belt_ore])
			label(354, 382, "Текущий рейс завершится даже при отключении.", MUTED)
			button("auto", Rect2(354, 440, 572, 48), "Автозаказ: 60 ед." if state.auto_order else "Включить автозаказ", state.auto_order)
		"help":
			var lines = ["Пробел     Пауза и продолжение", "1   2   4        Скорость времени", "M                Рынок, как и щелчок по правому доку", "Esc              Закрыть окно или открыть меню", "", "Накопите 60 слитков и отправьте груз через рынок.", "Оплата поступит после погрузки. Заказ руды уже включён." ]
			for i in lines.size(): label(354, 252 + 33 * i, lines[i], CREAM if i < 4 else MUTED)
		"menu":
			button("close", Rect2(354, 258, 572, 48), "Продолжить", true)
			button("restart", Rect2(354, 322, 572, 48), "Начать заново")
			button("quit", Rect2(354, 386, 572, 48), "Выйти")
			label(640, 470, "Одна смена без записи сохранений.", MUTED, 1)
		"restart":
			label(640, 296, "Текущая смена будет потеряна.", CREAM, 1)
			button("reset", Rect2(354, 374, 272, 46), "Начать заново", true)
			button("menu", Rect2(654, 374, 272, 46), "Отмена")
		"cash", "end":
			var rows = ["Продажи", "Закупки руды", "Транспорт", "Электричество", "Касса", "Доступно"]
			var sums = [state.sales, -state.raw, -state.shipping, -state.electric, state.cash, state.available]
			for i in rows.size():
				label(354, 252 + i * 31, rows[i], MUTED)
				label(927, 252 + i * 31, money(sums[i]), GREEN if i == 5 else CREAM, 2)
			if state.closed:
				button("reset", Rect2(354, 460, 272, 46), "Начать заново", true)
				button("quit", Rect2(654, 460, 272, 46), "Выйти")
			else:
				label(354, 464, "Электричество спишется в конце смены.", MUTED)
	if modal in ["market", "supply"]:
		var pace = "Скорость x%d" % state.speed if state.speed else "Пауза"
		label(640, 512, pace + "     /     Пробел - пауза     /     Esc - в цех", MUTED, 1)
	elif modal != "end":
		label(640, 512, "Время остановлено     /     Esc - в цех", MUTED, 1)

func _draw():
	targets.clear()
	field()
	header()
	dashboard()
	if not modal.is_empty(): overlay()
