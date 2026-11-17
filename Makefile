# psi3472 project top-level build interface
#
# The Makefile is intentionally a wrapper around CMake. It also owns
# local tool/dependency setup that must happen before CMake is configured.

SHELL := /bin/bash
.ONESHELL:
.DEFAULT_GOAL := all

ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_ROOT ?= $(ROOT_DIR)/build
PROJECT_TARGET ?= all
BUILD_DIR ?= $(BUILD_ROOT)/build
SIM_OUTPUT_DIR ?= $(BUILD_DIR)/sim
DATASET_LOG_DIR ?= # to generate dataset for specific target's log (default is the latest)
BACKUP_LOG_DIR ?= $(ROOT_DIR)/backup/log

# GAPP lib
# GAPP is kept as a project-local dependency.  Replace this default with the
# URL of your fork, or invoke make with GAPP_REPO=....
#GAPP_REPO ?= https://github.com/victorgervasio/gapp.git
#GAPP_BRANCH ?= project_devel
GAPP_ROOT ?= $(ROOT_DIR)/lib/cpp/gapp
GAPP_BUILD_DIR ?= $(BUILD_ROOT)/lib/cpp/gapp
GAPP_INSTALL_DIR ?= $(BUILD_ROOT)/lib/cpp/install

# Python environment used by the project simulation scripts.
SIM_SOURCE_DIR ?= $(ROOT_DIR)/sim
SIM_BUILD_DIR ?= $(BUILD_ROOT)/sim
SIM_VENV ?= $(SIM_BUILD_DIR)/venv
SIM_PYTHON ?= $(SIM_VENV)/bin/python3
SIM_REQUIREMENTS ?= $(SIM_SOURCE_DIR)/requirements.txt

CMAKE ?= cmake
GIT ?= git
CMAKE_BUILD_TYPE ?= Release # RelWithDebInfo for getting debug symbols

NPROCS := $(shell nproc)
NPAR := $(shell expr $(NPROCS) - 1)
ifeq ($(NPAR),0)
    NPAR := 1
endif

.PHONY: all build configure ensure-etl ensure-sim-venv
.PHONY: build-project
.PHONY: project
.PHONY: simulate simulate-project
.PHONY: dataset-project dataset
.PHONY: analyze-project analyze
.PHONY: backup-logs
.PHONY: clean distclean
.PHONY: format lint help

all: PROJECT_TARGET=all
all: configure 
	$(CMAKE) --build "$(BUILD_DIR)" --target all -j$(NPAR) -- --output-sync=line

build: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target build -j$(NPAR) -- --output-sync=line

configure: ensure-gapp ensure-sim-venv
	$(CMAKE) -S "$(ROOT_DIR)" -B "$(BUILD_DIR)" \
		-DGAPP_ROOT="$(GAPP_ROOT)" \
		-DGAPP_INSTALL_DIR="$(GAPP_INSTALL_DIR)" \
		-DPROJECT_TARGET="$(PROJECT_TARGET)" \
		-DPython3_EXECUTABLE="$(SIM_PYTHON)" \
		-DSIM_OUTPUT_DIR="$(SIM_OUTPUT_DIR)" \
		-DDATASET_LOG_DIR="$(DATASET_LOG_DIR)" \
		-DCMAKE_BUILD_TYPE="$(CMAKE_BUILD_TYPE)" \
        -DCMAKE_C_FLAGS="-fdiagnostics-color=always" \
        -DCMAKE_CXX_FLAGS="-fdiagnostics-color=always" \
        -DCMAKE_COLOR_DIAGNOSTICS=ON

ensure-gapp:
	echo "==> Initializing gapp submodule"
	$(GIT) submodule update --init --recursive "$(GAPP_ROOT)"

	if [[ ! -f "$(GAPP_ROOT)/CMakeLists.txt" ]]; then
		echo "ERROR: gapp source at $(GAPP_ROOT) does not contain CMakeLists.txt" >&2
		echo "Make sure the gapp submodule is initialized correctly." >&2
		exit 1
	fi

	GAPP_COMMIT="$$( $(GIT) -C "$(GAPP_ROOT)" rev-parse HEAD )"
	gapp_STAMP="$(GAPP_INSTALL_DIR)/.project_gapp_installed"

	echo "==> gapp submodule revision: $$GAPP_COMMIT"

	GAPP_INSTALLED_COMMIT=""
	if [[ -f "$$GAPP_STAMP" ]]; then
		GAPP_INSTALLED_COMMIT="$$(cat "$$GAPP_STAMP")"
	fi

	if [[ "$$GAPP_INSTALLED_COMMIT" != "$$GAPP_COMMIT" ]]; then
		if [[ -n "$$GAPP_INSTALLED_COMMIT" ]]; then
			echo "==> gapp revision changed:"
			echo "    installed: $$GAPP_INSTALLED_COMMIT"
			echo "    requested: $$GAPP_COMMIT"
		else
			echo "==> gapp has not been installed yet"
		fi

		echo "==> Configuring gapp"
		$(CMAKE) -S "$(GAPP_ROOT)" -B "$(GAPP_BUILD_DIR)" \
			-DCMAKE_INSTALL_PREFIX="$(GAPP_INSTALL_DIR)"

		echo "==> Building/installing gapp"
		$(CMAKE) --build "$(GAPP_BUILD_DIR)" --target install \
			-j$(NPAR) -- --output-sync=line

		mkdir -p "$(GAPP_INSTALL_DIR)"
		printf '%s\n' "$$GAPP_COMMIT" > "$$GAPP_STAMP"
	else
		echo "==> gapp already built/installed for commit $$GAPP_COMMIT"
	fi

ensure-sim-venv:
	$(SOURCE_TCE)
	if [[ ! -d "$(SIM_VENV)" ]]; then
		echo "==> Creating Python virtual environment: $(SIM_VENV)"
		python3 -m venv "$(SIM_VENV)"
	fi

	if [[ ! -x "$(SIM_PYTHON)" ]]; then
		echo "ERROR: Python virtual environment is missing: $(SIM_PYTHON)" >&2
		exit 1
	fi

	if [[ ! -f "$(SIM_REQUIREMENTS)" ]]; then
		echo "ERROR: Python requirements file not found: $(SIM_REQUIREMENTS)" >&2
		exit 1
	fi

	echo "==> Activating Python virtual environment"
	source "$(SIM_VENV)/bin/activate"

	echo "==> Installing Python dependencies"
	"$(SIM_PYTHON)" -m pip install -r "$(SIM_REQUIREMENTS)"

build-project: PROJECT_TARGET=project
build-project: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target build-project -j$(NPAR) -- --output-sync=line

project: PROJECT_TARGET=project
project: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target project -j$(NPAR) -- --output-sync=line

simulate: PROJECT_TARGET=all
simulate: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target simulate -j$(NPAR) -- --output-sync=line

simulate-project: PROJECT_TARGET=project
simulate-project: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target simulate-project -j$(NPAR) -- --output-sync=line

dataset-project: PROJECT_TARGET=project
dataset-project: configure
	$(SOURCE_TCE)
	$(CMAKE) --build "$(BUILD_DIR)" --target dataset-project -j$(NPAR) -- --output-sync=line

build: BUILD_DIR=$(BUILD_ROOT)/all
build: PROJECT_TARGET=all
dataset: configure
	$(SOURCE_TCE)
	$(CMAKE) --build "$(BUILD_DIR)" --target dataset -j$(NPAR) -- --output-sync=line

analyze: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target analyze -j$(NPAR) -- --output-sync=line

format: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target format -j$(NPAR) -- --output-sync=line

lint: configure
	$(CMAKE) --build "$(BUILD_DIR)" --target lint -j$(NPAR) -- --output-sync=line

backup-logs:
	@echo "==> Backing up simulation logs"
	@if [[ ! -d "$(BUILD_ROOT)" ]]; then \
		echo "ERROR: build directory does not exist: $(BUILD_ROOT)" >&2; \
		exit 1; \
	fi
	@mkdir -p "$(BACKUP_LOG_DIR)/project"

	find "$(BUILD_ROOT)" -type d -path '*/sim/log' -print0 | \
	while IFS= read -r -d '' logdir; do \
		rel="$${logdir#$(BUILD_ROOT)/}"; \
		dest="$(BACKUP_LOG_DIR)/project/$$(dirname "$$rel")/log"; \
		echo "    $$logdir -> $$dest"; \
		mkdir -p "$$dest"; \
		rsync -a "$$logdir/" "$$dest/"; \
	done

	@echo "==> Logs backed up to:"
	@echo "    $(BACKUP_LOG_DIR)/project"

clean:
	for dir in "$(BUILD_ROOT)"/*; do
		if [[ -d "$$dir" ]]; then
			$(CMAKE) --build "$$dir" --target clean -j$(NPAR) -- --output-sync=line
		fi
	done

# Remove the CMake build tree.
distclean:
	rm -rf "$(BUILD_ROOT)"

help:
	@echo "project build targets:"
	@echo "  make / make all          		  Configure dependencies and build everything"
	@echo "  make build               		  Build everything"
	@echo "  make build-project       		  Build project"
	@echo "  make project             		  Build project and run it"
	@echo "  make simulate / simulate-project Run an already configured simulation project"
	@echo "  make dataset / dataset-project   Generate performance CSVs"
	@echo "  make analyze / analyze-project   Run analysis"
	@echo "  make backup-logs         		  Backup simulation logs outside build tree"
	@echo "  make clean               		  Clean CMake build artifacts"
	@echo "  make distclean           		  Remove the CMake build tree"
	@echo ""
	@echo "Configuration variables:"
	@echo "  GAPP_ROOT=$(GAPP_ROOT)"
	@echo "  BUILD_DIR=$(BUILD_DIR)"
	@echo "  SIM_VENV=$(SIM_VENV)"
	@echo "  SIM_PYTHON=$(SIM_PYTHON)"
