# Unit tests

C++ unit tests for Phonon2D, written with [doctest](https://github.com/doctest/doctest) (v2.4.12, single header in `thirdparty/`, MIT licence alongside it).

## Run them

```powershell
phonon test
```

This builds the extension with `tests=yes` and runs every test in headless Godot. It prints doctest's report and exits with 0 if everything passed. Extra arguments go straight to doctest:

```powershell
phonon test --test-case=*pool*        # only tests whose name matches
phonon test --test-suite=PhononHitBuffer
phonon test --success                 # also list passing assertions
```

CI runs the same tests on every push (the `unit-tests` job in `.github/workflows/ci.yml`).

## Coverage

```powershell
phonon test -Coverage     # needs: winget install OpenCppCoverage.OpenCppCoverage
```

Then open `coverage\index.html` to see which lines of `src/` the tests ran. CI produces the same report on every push (see the run's summary, and the **coverage-report** artifact). Full details: `context/runbook.md`, section 6.

Close the Godot editor before running: like `phonon build`, it can't overwrite the DLL while Godot has it open.

## Why they run inside Godot

The code under test uses Godot types (`StringName`, `Object`, ...) that only work while the engine is running, so the tests can't be a standalone `.exe`. Instead:

1. `scons tests=yes` compiles `tests/*.cpp` into the normal extension DLL and registers a `PhononTestRunner` class. Normal builds contain none of this.
2. `project/tests/run.gd` calls `PhononTestRunner.run()` and quits Godot with its result as the exit code.

## Add a test

Create `tests/test_<thing>.cpp` (any `.cpp` in this folder is picked up automatically):

```cpp
#include "test_config.h"   // always this, never doctest.h directly

#include "server/phonon_packet_pool.h"

TEST_SUITE("PhononPacketPool") {

TEST_CASE("an exhausted pool returns nullptr") {
	PhononPacketPool pool(1);
	pool.request_packet();
	CHECK(pool.request_packet() == nullptr);
}

}
```

Use `CHECK` for assertions. `REQUIRE` works too, but because the extension is built without C++ exceptions, a failed `REQUIRE` stops the whole run rather than just that test. Only use it where carrying on would crash (e.g. a null pointer you're about to use).

Note: the "Packet Pool Error: Currently no free phonon packets" line in the output is expected; it comes from the test that empties the pool on purpose.
