extends SceneTree

# Runs the C++ unit tests (tests/*.cpp) and exits with 0 if they all passed, 1 otherwise.
#   godot --headless --path project --script res://tests/run.gd
# Anything after "--" is passed to doctest, e.g.  -- --test-case=*pool*
# Needs a `tests=yes` build of the extension (`phonon test` does that for you).


func _init() -> void:
	if not ClassDB.class_exists("PhononTestRunner"):
		push_error("PhononTestRunner not found: the extension wasn't built with tests=yes (or didn't load).")
		quit(2)
		return

	var result: int = ClassDB.class_call_static("PhononTestRunner", "run", OS.get_cmdline_user_args())
	quit(0 if result == 0 else 1)
