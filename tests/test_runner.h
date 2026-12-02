#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

// Runs the doctest unit tests from inside Godot. Only compiled and registered in `tests=yes` builds.
// The tests run in-engine (not as a separate .exe) because the code under test uses Godot types such as
// StringName and Object, which only work while Godot is running.
// Called by project/tests/run.gd; see tests/README.md.
class PhononTestRunner : public godot::Object {
	GDCLASS(PhononTestRunner, godot::Object)

public:
	// p_args are passed straight to doctest (e.g. "--test-case=*pool*"). Returns the process exit code: 0 = all passed.
	static int run(const godot::PackedStringArray &p_args);

protected:
	static void _bind_methods();
};
