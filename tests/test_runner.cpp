// This file owns doctest's implementation (DOCTEST_CONFIG_IMPLEMENT); every other test file just includes the header.
#define DOCTEST_CONFIG_IMPLEMENT
#include "test_config.h"

#include "test_runner.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <sstream>
#include <string>
#include <vector>

using namespace godot;

int PhononTestRunner::run(const PackedStringArray &p_args) {
	// doctest wants argc/argv, so keep the strings alive and point into them
	std::vector<std::string> storage;
	storage.reserve(p_args.size() + 1);
	storage.emplace_back("phonon_tests");
	for (int64_t i = 0; i < p_args.size(); i++) {
		storage.emplace_back(p_args[i].utf8().get_data());
	}
	std::vector<const char *> argv;
	for (const std::string &s : storage) {
		argv.push_back(s.c_str());
	}

	// Collect doctest's report and print it through Godot, so it shows up wherever Godot's output goes
	// (terminal on Linux/CI, --log-file on Windows where the plain Godot .exe has no console).
	std::ostringstream report;
	doctest::Context context(static_cast<int>(argv.size()), argv.data());
	context.setCout(&report);
	context.setOption("no-colors", true);

	const int result = context.run();

	UtilityFunctions::print(String::utf8(report.str().c_str()));
	return result;
}

void PhononTestRunner::_bind_methods() {
	ClassDB::bind_static_method("PhononTestRunner", D_METHOD("run", "args"), &PhononTestRunner::run);
}
