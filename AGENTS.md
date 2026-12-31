## Setup
Project uses CMake to generate a build system.
Always use a build subdirectory, called something like "out*" so that Git ignores it.
CMake presets are available and the build system is usually generated into `./out`.
Prefer reusing existing build directories.
`SN_STD_BUILD_TESTS` enables building the test executable `std-tests`.
Tests must execute in `DebugSan` builds (debug with sanitizers enabled).

## Project structure
Source code goes under `/src`, which is formatted using .clang-format using rules in the root directory.
Library files are all under `/src/std`.
`/src/test_exe` contains a library that can be used to generate a test executable that runs every test linked into it.

Data structures and algorithms should go directly into `/src/std`.
Subsystems and multi-file things should go into subdirectories (e.g. JSON types and parser go into `/src/std/json`).
Platform-specific code goes under `/src/std/os`.
Tests are in `/src/std/tests`, except the JSON Test Suite tests which are in `/src/std/json_test_suite`.

Non-templated code must be defined within translation units and not headers, unless inlining them makes sense and does not bloat the caller (e.g. the `countLeadingZeros` function).

## Tests
The test executable can be built with `cmake --build ./out --target std-tests --config DebugSan`.

Running all tests:
- Single-config generators (Makefile, Ninja): `./out/src/std/std-tests`
- Multi-config generators (MSVC, MC Ninja): `./out/src/std/DebugSan/std-tests`

To run a specific suite use the command-line argument `--suite=SuiteName`,
where `SuiteName` comes from
`SN_TEST(SuiteName, testName) { /* ... */ }`.

For MSVC builds, `std-tests.exe` might require `clang_rt.asan_dynamic-x86_64.dll` to be present.
It can be found in the MSVC install,
somewhere under `bin\Hostx64\x64` of the toolchain used to generate the build system.

