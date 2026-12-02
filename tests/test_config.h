#pragma once

// Every test file includes this instead of doctest.h directly, so doctest is configured the same way everywhere.

// godot-cpp builds without C++ exceptions. doctest notices that by itself; this keeps REQUIRE available anyway
// (a failed REQUIRE then stops the whole run instead of just the current test case, so prefer CHECK).
#define DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS

#include "doctest.h"
