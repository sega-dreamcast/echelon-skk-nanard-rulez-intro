#!/usr/bin/env bash
# Removes the build outputs in src/.
set -e
cd "$(dirname "$0")/src"
make clean
