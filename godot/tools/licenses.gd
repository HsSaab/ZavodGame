extends SceneTree

func _initialize():
	var path := OS.get_environment("PROBE").path_join("GODOT-NOTICES.txt")
	var out := FileAccess.open(path, FileAccess.WRITE)
	if not out:
		quit(1)
		return
	out.store_line(Engine.get_license_text())
	for item in Engine.get_copyright_info():
		out.store_line("\n" + item.name)
		for part in item.parts:
			for line in part.copyright:
				out.store_line("Copyright " + line)
			out.store_line("License: " + part.license)
	var licenses := Engine.get_license_info()
	for key in licenses:
		out.store_line("\n" + key + "\n" + licenses[key])
	out.close()
	quit()
