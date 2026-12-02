#!/usr/bin/env python
import os
import sys

from methods import print_error


libname = "Phonon2D"
projectdir = "project"

localEnv = Environment(tools=["default"], PLATFORM="")

# Build profiles can be used to decrease compile times.
# You can either specify "disabled_classes", OR
# explicitly specify "enabled_classes" which disables all other classes.
# Modify the example file as needed and uncomment the line below or
# manually specify the build_profile parameter when running SCons.

# localEnv["build_profile"] = "build_profile.json"

customs = ["custom.py"]
customs = [os.path.abspath(path) for path in customs]

opts = Variables(customs, ARGUMENTS)
opts.Update(localEnv)

Help(opts.GenerateHelpText(localEnv))

env = localEnv.Clone()

if not (os.path.isdir("godot-cpp") and os.listdir("godot-cpp")):
    print_error("""godot-cpp is not available within this folder, as Git submodules haven't been initialized.
Run the following command to download godot-cpp:

    git submodule update --init --recursive""")
    sys.exit(1)

# tests=yes compiles the unit tests (tests/*.cpp) into the extension and registers PhononTestRunner.
# Taken out of ARGUMENTS before godot-cpp reads them, so it doesn't warn about an unknown variable.
build_tests = ARGUMENTS.pop("tests", "no").lower() in ["yes", "true", "1", "on"]
# coverage=yes (GCC/Clang only, used by CI on Linux) instruments src/ so a test run writes coverage data (.gcda files).
# On Windows/MSVC no flag is needed: OpenCppCoverage reads the .pdb instead (see `phonon test -Coverage`).
build_coverage = ARGUMENTS.pop("coverage", "no").lower() in ["yes", "true", "1", "on"]

env = SConscript("godot-cpp/SConstruct", {"api_version": 4.3, "env": env, "customs": customs})

env.Append(CPPPATH=["src/"])

if build_coverage:
    if env.get("is_msvc", False):
        print_error("coverage=yes is for GCC/Clang builds. On Windows use `phonon test -Coverage` (OpenCppCoverage).")
        sys.exit(1)
    # Added after godot-cpp is built, so only Phonon2D's own code is instrumented
    env.Append(CCFLAGS=["--coverage"], LINKFLAGS=["--coverage"])
# src/ plus one level of subfolders (server/, nodes/, resources/). gen/ is added below.
sources = Glob("src/*.cpp") + Glob("src/*/*.cpp", exclude=["src/gen/*"])

if build_tests:
    # Only the test files and register_types.cpp see PHONON_TESTS, so switching tests on/off
    # recompiles just those, not the whole of src/.
    tests_env = env.Clone()
    tests_env.Append(CPPDEFINES=["PHONON_TESTS"], CPPPATH=["tests/", "tests/thirdparty/"])
    sources = [s for s in sources if s.name != "register_types.cpp"]
    for test_source in ["src/register_types.cpp"] + Glob("tests/*.cpp"):
        sources.append(tests_env.SharedObject(test_source))

if env["target"] in ["editor", "template_debug"]:
    try:
        doc_data = env.GodotCPPDocData("src/gen/doc_data.gen.cpp", source=Glob("doc_classes/*.xml"))
        sources.append(doc_data)
    except AttributeError:
        print("Not including class reference as we're targeting a pre-4.3 baseline.")

# .dev doesn't inhibit compatibility, so we don't need to key it.
# .universal just means "compatible with all relevant arches" so we don't need to key it.
suffix = env['suffix'].replace(".dev", "").replace(".universal", "")

lib_filename = "{}{}{}{}".format(env.subst('$SHLIBPREFIX'), libname, suffix, env.subst('$SHLIBSUFFIX'))

library = env.SharedLibrary(
    "bin/{}/{}".format(env['platform'], lib_filename),
    source=sources,
)

copy = env.Install("{}/bin/{}/".format(projectdir, env["platform"]), library)

default_args = [library, copy]
Default(*default_args)
