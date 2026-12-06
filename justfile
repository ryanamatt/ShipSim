set default-list := true
set shell := ["bash", "-euo", "pipefail", "-c"]

# --- Build ---

# Build ShipSim
[group('build')]
build:
    ./scripts/build.sh

# Optimized build
[group('build')]
release:
    ./scripts/build.sh --release

# Wipe build/ and rebuild from scratch
[group('build')]
rebuild:
    ./scripts/build.sh --clean

# Remove build/
[group('build')]
clean:
    rm -rf build

# --- Run ---

# Run ShipSim
[group('run')]
run:
    GLFW_PLATFORM=wayland ./build/ship

# Rebuild and Then Run Bat-Term
[group('run')]
brun: rebuild run

# --- Quality ---

# Run Format or Check Formatting
[group('quality')]
[arg("check", long="check", value="--check")]
format check="":
    ./scripts/format.sh {{ check }}

# Run clang-tidy on src/, or on files/dirs (e.g. `just lint src/cli src/app/main.cpp`); add `--check` to fail on warnings
[group('quality')]
lint *args: build
    ./scripts/lint.sh {{args}}

