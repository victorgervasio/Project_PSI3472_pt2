# PSI3472 — Flight planning / genetic algorithm

A **CMake-driven build-system scaffold**, not a genetic algorithm implementation.

## Requirements

- GNU Make (optional convenience frontend)
- CMake **3.21+**
- A **C++20** compiler, suitable for the version of GAPP in use
- A GAPP Git checkout/fork at `lib/cpp/gapp` (or `make GAPP_ROOT=/path/to/gapp`)

Register your fork as a submodule **once** (only if it is not already
registered), and commit `.gitmodules` and the gitlink in the parent project.
For an existing local nested clone, first check whether it is already tracked
(`git ls-files --stage lib/cpp/gapp` returns mode `160000` for a submodule),
and preserve any local edits before converting it to a submodule.

For an existing **registered** submodule, `make` automatically executes
`git submodule update --init --recursive -- lib/cpp/gapp` to check out the
revision pinned by the parent repository. It **does not** advance the branch,
replace the remote, or update the Git submodule pointer to a newer commit.

The first `make` (per Debug/Release configuration) configures, builds and
installs the GAPP source under `build/lib/cpp/gapp/install/<config>/`. Subsequent
`make` runs skip the GAPP build while the stamp and installed library/package
are valid. Tracked uncommitted modifications to the GAPP checkout trigger an
incremental rebuild each time, so edits are not silently ignored.

**No sudo or system-wide installation is required.** CMake then imports the
exact local installation with `find_package(gapp CONFIG ...)`.

## Commands

```sh
make                                  # Initialize/build/install GAPP as needed, then build app(s)
make ensure-gapp                      # Prepare GAPP without building the application
make gapp-rebuild                     # Force reconfiguration and install of GAPP
make update-gapp                      # Explicitly fetch/use the submodule's remote tracking branch
make run                              # Build and run ALL registered applications
make target TARGET=flight_planner     # Build one named executable
make target TARGET=run-flight_planner # Build and run one named executable
make test                             # Build test programs and run CTest
make BUILD_TYPE=Debug                 # Separate Debug build tree
make run RUN_ARGS='--help'            # Same CLI args passed to EACH registered application
make clean                            # Clean selected CMake build directory
make distclean                        # Remove application and GAPP builds/installations
```

The GAPP installation cache is separated by `BUILD_TYPE`, so `make
BUILD_TYPE=Debug` creates a distinct Debug build of the library. `make
GAPP_BUILD_SHARED=ON` requests shared-library linkage instead of static.

`make target TARGET=...` is generic: **no executable name appears in the
Makefile**. Every target (including new application targets) is a CMake target.

The `run` target runs registered applications **sequentially**, and builds
those executables if necessary. It is not a replacement for unit tests.
If applications need different command-line arguments, use individual
`run-<target>` invocations with `RUN_ARGS=...`.

Direct CMake access works too, **after** the GAPP installation has been
prepared (or by providing an existing `GAPP_INSTALL_DIR`):

```sh
make ensure-gapp
cmake -S . -B build/Release -DCMAKE_BUILD_TYPE=Release \
    -DGAPP_INSTALL_DIR="$PWD/build/lib/cpp/gapp/install/Release"
cmake --build build/Release --parallel
cmake --build build/Release --target run
cmake --build build/Release --target run-flight_planner
cmake --build build/Release --target check
```

`BUILD_TESTS=OFF` in Make maps to `-DBUILD_TESTING=OFF` in CMake.
`DATA_DIR`, `RESULTS_DIR`, and `RUN_ARGS` are forwarded as CMake cache variables
(`FLIGHT_PLANNER_DATA_DIR`, `FLIGHT_PLANNER_RESULTS_DIR`,
`FLIGHT_PLANNER_RUN_ARGS`). A registered executable receives data/results
paths as environment variables when run via CMake.

## Files and responsibilities

```text
.
├── Makefile                      # Generic configuration/CMake invocation only
├── CMakeLists.txt                 # Project-wide config and installed GAPP import
├── cmake/ProjectTargets.cmake    # Registration of CMake runnable/check targets
├── src/
│   ├── CMakeLists.txt            # flight_planner_core library
│   ├── core/                     # Reusable .cpp files (no main functions)
│   └── apps/
│       ├── CMakeLists.txt        # Registers application subdirectories
│       └── flight_planner/
│           ├── CMakeLists.txt    # Defines the flight_planner executable
│           └── main.cpp         # Temporary stub
├── include/flight_planner/       # Project headers
├── tests/CMakeLists.txt          # CTest unit tests: test_*.cpp
├── data/                         # TAB_TV and TAB_OD inputs (not yet provided)
├── scripts/                      # Optional plotting script/requirements
├── lib/cpp/gapp/                 # YOUR existing GAPP submodule; excluded from ZIP
├── doc/                          # Assignment PDF remains in your project
└── build/                        # Generated, untracked
    ├── Release/                  # Project Release objects / executables
    ├── Debug/                    # Project Debug objects / executables
    └── lib/cpp/gapp/
        ├── build/Release/        # GAPP Release build tree
        ├── build/Debug/          # GAPP Debug build tree
        ├── install/Release/      # GAPP Release package, library, stamp
        └── install/Debug/        # GAPP Debug package, library, stamp
```

### Adding a new executable

Create `src/apps/analyzer/CMakeLists.txt`:

```cmake
add_executable(analyzer main.cpp)
target_link_libraries(analyzer PRIVATE flight_planner_core)
flight_planner_register_executable(analyzer)
```

Add `add_subdirectory(analyzer)` to **`src/apps/CMakeLists.txt`**, and create
`src/apps/analyzer/main.cpp`. No Makefile changes. CMake automatically provides
`analyzer`, `run-analyzer`, and adds it to `run`:

```sh
make                                  # Builds flight_planner and analyzer
make run                              # Runs flight_planner, then analyzer
make target TARGET=analyzer           # Builds analyzer only
make target TARGET=run-analyzer       # Builds and runs analyzer only
```

Use `flight_planner_register_executable(...)` only for applications you want
included in the aggregate `run` target. Libraries and CTest targets remain
separate.

### Adding core source files

Place `.cpp`, `.cc` or `.cxx` implementation files under `src/core/`. The
`CONFIGURE_DEPENDS` glob discovers them and links them into `flight_planner_core`.
Entry-point source files must stay outside `src/core/` to avoid multiple main
functions in the library. Put headers in `include/flight_planner/`.

### Tests

Add `tests/test_foo.cpp` with its own `main()`. It will be compiled as a
separate executable, linked with `flight_planner_core`, and registered with
CTest. `make test` calls the CMake `check` target (not direct test commands
in the Makefile).

### Optional plots

Once `scripts/plot_results.py` is implemented, CMake automatically defines
`plots` when configured; use `make target TARGET=plots`. Use an external
Python environment for `scripts/requirements.txt` (plotting is not necessary
to build C++). There is no unimplemented plotting target in the default build.

### GAPP integration

`make` depends on `ensure-gapp`, which first checks out the exact recorded
Git submodule commit (for the default in-tree path). It then compares a stamp
containing the commit and selected build options with the installed CMake
package and library. It invokes CMake to compile/install only when necessary.
Because GAPP is an independently installed package, the application root
CMake uses `find_package(gapp CONFIG ... NO_DEFAULT_PATH)` and **does not**
call `add_subdirectory(GAPP_ROOT ...)` — that would compile the dependency a
second time. The application links against the exported `gapp::gapp` target.

A bare `cmake -S . ...` will not clone or build the dependency. To use CMake
without `make`, explicitly build/install GAPP first and set
`GAPP_INSTALL_DIR` to that prefix. Switching compiler/toolchain or CMake
generator after a build should be done with a fresh build tree, e.g.
`make distclean`, then `make` with the new toolchain settings.

An untracked new GAPP source file does not invalidate the commit-based stamp;
commit/add the file or run `make gapp-rebuild` when testing such changes.

### Scope

The temporary `main.cpp` only confirms that the C++ program and GAPP headers
compile. The genetic chromosome representation, crossover, mutation, fitness,
aircraft scheduling, passenger allocation, CSV formats, and report plots are
not implemented in this scaffold.
