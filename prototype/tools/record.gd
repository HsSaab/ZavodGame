extends SceneTree
# Реальная сцена и команды прототипа. Для записи через --write-movie, 20 к/с.
var game
var frame_index := 0

func _initialize():
	game = load("res://workshop.tscn").instantiate()
	game.scripted = true
	root.add_child(game)

func _process(_delta):
	if game.state.is_empty(): return false
	match frame_index:
		0: game.action("4")
		110:
			# Вырезаем ожидание накопления партии, шаги считаем полностью.
			while game.state.tick < 4944:
				game.update_time(200000)
		149: game.action("trade")
		200: game.action("sell")
		395: game.action("pause")
		420:
			print("DEMO tick=", game.state.tick, " cash=", game.state.cash,
				" sold=", game.state.sold, " payment=", game.state.payment)
			quit(0 if game.state.payment == 128000 else 1)
	if frame_index != 0:
		game.update_time(50000)
	frame_index += 1
	return false
