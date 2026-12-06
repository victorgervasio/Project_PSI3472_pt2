# Environment/dependency setup and generic frontend to CMake.
# Executables, libraries, build rules, and run targets are owned by CMake.
SHELL := /bin/bash
.ONESHELL:
.SHELLFLAGS := -e -o pipefail -c
.DEFAULT_GOAL := all

ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_ROOT ?= $(ROOT_DIR)/build
BUILD_TYPE ?= Release
BUILD_DIR ?= $(BUILD_ROOT)/$(BUILD_TYPE)
DATA_DIR ?= $(ROOT_DIR)/data
RESULTS_DIR ?= $(ROOT_DIR)/results

# GAPP: Git submodule source + configuration-specific local installation.
GAPP_SUBMODULE ?= lib/cpp/gapp
GAPP_ROOT ?= $(ROOT_DIR)/$(GAPP_SUBMODULE)
GAPP_BUILD_DIR ?= $(BUILD_ROOT)/lib/cpp/gapp/build/$(BUILD_TYPE)
GAPP_INSTALL_DIR ?= $(BUILD_ROOT)/lib/cpp/gapp/install/$(BUILD_TYPE)
GAPP_BUILD_SHARED ?= OFF

# Python venv
PYTHON ?= python3
VENV_DIR ?= $(BUILD_DIR)/.venv
VENV_PYTHON ?= $(VENV_DIR)/bin/python
PY_REQUIREMENTS ?= $(ROOT_DIR)/scripts/requirements.txt

CMAKE ?= cmake
GIT ?= git

# Forward user-provided options to CMake without naming application targets here.
# Examples: CMAKE_FLAGS="-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"
#           CMAKE_BUILD_FLAGS="--verbose"
#           CMAKE_GAPP_FLAGS="-DGAPP_BUILD_EXAMPLES=OFF"
CMAKE_FLAGS ?=
CMAKE_BUILD_FLAGS ?=
CMAKE_GAPP_FLAGS ?=
JOBS ?= $(shell getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)
BUILD_TESTS ?= ON
RUN_ARGS ?=
TARGET ?=

# Keep quoted arguments intact for CMake's separate_arguments().
CMAKE_RUN_ARGS := $(subst ",\",$(RUN_ARGS))

.PHONY: all configure build run test plot target clean distclean help
.PHONY: ensure-gapp ensure-venv gapp-rebuild update-gapp

# The default 'make' compiles once and always runs all six fitness experiments.
all: run

# Checks out the parent repository's pinned submodule revision and builds /
# installs it only if the expected install is missing or out of date.
ensure-gapp:
	@if [[ "$(GAPP_ROOT)" == "$(ROOT_DIR)/$(GAPP_SUBMODULE)" ]]; then
		echo '==> Initializing GAPP submodule'
		$(GIT) -C "$(ROOT_DIR)" submodule update --init --recursive -- "$(GAPP_SUBMODULE)"
	else
		echo '==> Using external GAPP checkout: $(GAPP_ROOT)'
	fi

	if [[ ! -f "$(GAPP_ROOT)/CMakeLists.txt" ]]; then
		echo 'ERROR: GAPP sources missing (CMakeLists.txt not found): $(GAPP_ROOT)' >&2
		echo 'Register the GAPP submodule or provide GAPP_ROOT pointing to a checkout.' >&2
		exit 1
	fi

	# A genuine checkout is required for revision-based installation caching.
	GAPP_TOP="$$( $(GIT) -C "$(GAPP_ROOT)" rev-parse --show-toplevel 2>/dev/null || true )"
	if [[ -z "$$GAPP_TOP" || "$$(cd "$(GAPP_ROOT)" && pwd -P)" != "$$(cd "$$GAPP_TOP" && pwd -P)" ]]; then
		echo 'ERROR: GAPP_ROOT must be a separate Git checkout/submodule.' >&2
		exit 1
	fi
	GAPP_COMMIT="$$( $(GIT) -C "$(GAPP_ROOT)" rev-parse HEAD )"
	GAPP_DIRTY="$$( $(GIT) -C "$(GAPP_ROOT)" status --porcelain --untracked-files=no )"
	STAMP="$(GAPP_INSTALL_DIR)/.flight_planner_gapp_installed"

	# One installation per configuration; include relevant build choices in
	# the stamp so a change of options invalidates the cached installation.
	EXPECTED_STAMP="$$(printf '%s\n' \
		"commit=$$GAPP_COMMIT" \
		"build_type=$(BUILD_TYPE)" \
		"build_shared=$(GAPP_BUILD_SHARED)" \
		"cxx=$${CXX:-}" \
		"generator=$${CMAKE_GENERATOR:-}")"
	OLD_STAMP=''
	if [[ -f "$$STAMP" ]]; then OLD_STAMP="$$(cat "$$STAMP")"; fi

	# The stamp alone is not proof that install artifacts still exist.
	INSTALLED_CONFIG=''
	INSTALLED_LIBRARY=''
	if [[ -d "$(GAPP_INSTALL_DIR)" ]]; then
		INSTALLED_CONFIG="$$(find "$(GAPP_INSTALL_DIR)" -type f -name 'gapp-config.cmake' -print -quit)"
		INSTALLED_LIBRARY="$$(find "$(GAPP_INSTALL_DIR)" -type f \
			\( -name 'libgapp.a' -o -name 'libgapp.so*' -o -name 'libgapp.dylib' -o -name 'gapp.lib' \) -print -quit)"
	fi

	if [[ "$$OLD_STAMP" == "$$EXPECTED_STAMP" && -z "$$GAPP_DIRTY" \
	      && -n "$$INSTALLED_CONFIG" && -n "$$INSTALLED_LIBRARY" ]]; then
		echo "==> GAPP already installed: $$GAPP_COMMIT ($(BUILD_TYPE))"
		exit 0
	fi

	if [[ -n "$$GAPP_DIRTY" ]]; then
		echo '==> GAPP has uncommitted tracked changes: ensuring a fresh incremental build'
	elif [[ -z "$$OLD_STAMP" ]]; then
		echo '==> GAPP is not installed yet'
	elif [[ "$$OLD_STAMP" != "$$EXPECTED_STAMP" ]]; then
		echo "==> GAPP revision or build options changed: $$GAPP_COMMIT"
	else
		echo '==> GAPP installation artifacts are missing: reinstalling'
	fi

	echo '==> Configuring GAPP'
	$(CMAKE) -S "$(GAPP_ROOT)" -B "$(GAPP_BUILD_DIR)" \
		-DCMAKE_BUILD_TYPE:STRING="$(BUILD_TYPE)" \
		-DCMAKE_INSTALL_PREFIX:PATH="$(GAPP_INSTALL_DIR)" \
		-DBUILD_SHARED_LIBS:BOOL="$(GAPP_BUILD_SHARED)" \
		-DBUILD_TESTING:BOOL=OFF \
		-DGAPP_BUILD_TESTS:BOOL=OFF \
		-DGAPP_BUILD_EXAMPLES:BOOL=OFF \
		-DGAPP_BUILD_BENCHMARKS:BOOL=OFF \
		$(CMAKE_FLAGS) $(CMAKE_GAPP_FLAGS)

	echo '==> Building and installing GAPP'
	$(CMAKE) --build "$(GAPP_BUILD_DIR)" --config "$(BUILD_TYPE)" \
		--target install --parallel "$(JOBS)" \
		$(CMAKE_BUILD_FLAGS)

	INSTALLED_CONFIG="$$(find "$(GAPP_INSTALL_DIR)" -type f -name 'gapp-config.cmake' -print -quit)"
	INSTALLED_LIBRARY="$$(find "$(GAPP_INSTALL_DIR)" -type f \
		\( -name 'libgapp.a' -o -name 'libgapp.so*' -o -name 'libgapp.dylib' -o -name 'gapp.lib' \) -print -quit)"
	if [[ -z "$$INSTALLED_CONFIG" || -z "$$INSTALLED_LIBRARY" ]]; then
		echo 'ERROR: GAPP install completed without expected CMake package/library artifacts' >&2
		exit 1
	fi
	mkdir -p "$(GAPP_INSTALL_DIR)"
	printf '%s\n' "$$EXPECTED_STAMP" > "$$STAMP"
	if [[ -n "$$GAPP_DIRTY" ]]; then
		echo '==> GAPP contains uncommitted changes; next make will recheck the build'
	fi

# Create the Python virtual environment and install dependencies.
ensure-venv:
	@if [[ ! -f "$(PY_REQUIREMENTS)" ]]; then
		echo 'ERROR: Python requirements not found: $(PY_REQUIREMENTS)' >&2
		exit 1
	fi

	if [[ ! -x "$(VENV_PYTHON)" || ! -f "$(VENV_DIR)/pyvenv.cfg" ]]; then
		echo '==> Creating Python virtual environment: $(VENV_DIR)'
		$(PYTHON) -m venv "$(VENV_DIR)"
	fi

	STAMP="$(VENV_DIR)/.flight_planner_requirements_installed"
	REQUIRED_HASH="$$(sha256sum "$(PY_REQUIREMENTS)" | cut -d' ' -f1)"
	CACHED_HASH=''
	if [[ -f "$$STAMP" ]]; then CACHED_HASH="$$(cat "$$STAMP")"; fi

	if [[ "$$REQUIRED_HASH" == "$$CACHED_HASH" ]] && \
	   "$(VENV_PYTHON)" -m pip --version >/dev/null 2>&1; then
		echo '==> Python requirements already installed'
	else
		echo '==> Installing Python requirements in $(VENV_DIR)'
		PIP_DISABLE_PIP_VERSION_CHECK=1 \
			"$(VENV_PYTHON)" -m pip install -r "$(PY_REQUIREMENTS)"
		printf '%s\n' "$$REQUIRED_HASH" > "$$STAMP"
	fi

# Explicit maintenance operations; normal builds never advance the submodule.
gapp-rebuild:
	@rm -f "$(GAPP_INSTALL_DIR)/.flight_planner_gapp_installed"
	$(MAKE) -C "$(ROOT_DIR)" ensure-gapp BUILD_TYPE="$(BUILD_TYPE)" BUILD_ROOT="$(BUILD_ROOT)" \
		GAPP_ROOT="$(GAPP_ROOT)" GAPP_SUBMODULE="$(GAPP_SUBMODULE)" GAPP_BUILD_DIR="$(GAPP_BUILD_DIR)" \
		GAPP_INSTALL_DIR="$(GAPP_INSTALL_DIR)" GAPP_BUILD_SHARED="$(GAPP_BUILD_SHARED)"

update-gapp:
	@$(GIT) -C "$(ROOT_DIR)" submodule update --init --recursive --remote -- "$(GAPP_SUBMODULE)"
	@echo 'Updated GAPP checkout. Review/test and commit the new gitlink in the parent repository.'

configure: ensure-gapp ensure-venv
	@$(CMAKE) -S "$(ROOT_DIR)" -B "$(BUILD_DIR)" \
		-DCMAKE_BUILD_TYPE:STRING="$(BUILD_TYPE)" \
		-DPython3_EXECUTABLE:FILEPATH="$(VENV_PYTHON)" \
		-DCMAKE_EXPORT_COMPILE_COMMANDS:BOOL=ON \
		-DGAPP_INSTALL_DIR:PATH="$(GAPP_INSTALL_DIR)" \
		-DBUILD_TESTING:BOOL="$(BUILD_TESTS)" \
		-DFLIGHT_PLANNER_DATA_DIR:PATH="$(DATA_DIR)" \
		-DFLIGHT_PLANNER_RESULTS_DIR:PATH="$(RESULTS_DIR)" \
		-D"FLIGHT_PLANNER_RUN_ARGS:STRING=$(CMAKE_RUN_ARGS)" \
		$(CMAKE_FLAGS)

build: configure
	@$(CMAKE) --build "$(BUILD_DIR)" --config "$(BUILD_TYPE)" --parallel "$(JOBS)" $(CMAKE_BUILD_FLAGS)

# CMake owns every runnable executable and the aggregate run target.
run: configure
	@$(CMAKE) --build "$(BUILD_DIR)" --config "$(BUILD_TYPE)" --target run --parallel "$(JOBS)" $(CMAKE_BUILD_FLAGS)

test: configure
	@$(CMAKE) --build "$(BUILD_DIR)" --config "$(BUILD_TYPE)" --target check --parallel "$(JOBS)" $(CMAKE_BUILD_FLAGS)

plot: configure
	@$(CMAKE) --build "$(BUILD_DIR)" --config "$(BUILD_TYPE)" --target plot --parallel "$(JOBS)" $(CMAKE_BUILD_FLAGS)

target: configure
	@if [[ -z "$(TARGET)" ]]; then
		echo 'Missing TARGET. Use: make target TARGET=<cmake-target>' >&2
		exit 2
	fi
	$(CMAKE) --build "$(BUILD_DIR)" --config "$(BUILD_TYPE)" --target "$(TARGET)" --parallel "$(JOBS)" $(CMAKE_BUILD_FLAGS)

clean:
	@if [[ -f "$(BUILD_DIR)/CMakeCache.txt" ]]; then
		$(CMAKE) --build "$(BUILD_DIR)" --config "$(BUILD_TYPE)" --target clean $(CMAKE_BUILD_FLAGS)
	else
		echo 'Nothing configured at $(BUILD_DIR)'
	fi

distclean:
	@BUILD_REAL="$$(realpath -m -- "$(BUILD_ROOT)")"
	ROOT_REAL="$$(realpath -m -- "$(ROOT_DIR)")"

	if [[ "$$BUILD_REAL" == "/" ]]; then
		echo "Refusing to remove filesystem root" >&2
		exit 2
	fi

	case "$$ROOT_REAL/" in
		"$$BUILD_REAL/"*)
			echo "Refusing to remove project directory or its ancestors" >&2
			exit 2
			;;
	esac

	echo "Removing build directory: $$BUILD_REAL"
	$(CMAKE) -E rm -rf -- "$$BUILD_REAL"

help:
	@printf '%s\n' \
	  'Make prepares GAPP and delegates all application targets to CMake.' \
	  '  make                            Build and run all six fitness experiments' \
	  '  make configure                  Setup GAPP and configure the project' \
	  '  make run [RUN_ARGS="..."]       Rerun all six fitness experiments' \
	  '  make target TARGET=<name>       Build any CMake target (or run-<name>)' \
	  '  make test                       Build and run CTest suite' \
	  '  make plot                       Recreate all experiment plots' \
	  '  make build                      Build only (no experiments)' \
	  '  make gapp-rebuild               Force configure/build/install of GAPP' \
	  '  make update-gapp                Explicitly advance submodule to remote branch' \
	  '  make clean                      Clean application build artifacts only' \
	  '  make distclean                  Delete application and GAPP build/install trees' \
	  'Variables: BUILD_TYPE, BUILD_ROOT, BUILD_DIR, GAPP_ROOT, GAPP_BUILD_DIR,' \
	  '           GAPP_INSTALL_DIR, GAPP_BUILD_SHARED, BUILD_TESTS, JOBS, RUN_ARGS,' \
	  '           CMAKE_FLAGS, CMAKE_BUILD_FLAGS, CMAKE_GAPP_FLAGS'
