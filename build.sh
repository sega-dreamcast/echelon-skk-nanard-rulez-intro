#!/usr/bin/env bash
# Builds the intro in src/ (nanard.elf, nanard.bin).
# Arguments are passed to make, for example:
#   ./build.sh disc GINEXIT=path/to/GINEXIT.BIN
#   ./build.sh bumpmaps logo
set -e
cd "$(dirname "$0")/src"
make "$@"
