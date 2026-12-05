#!/bin/sh
# Build the PS5 payload inside Docker (works on macOS / Apple Silicon & Linux).
set -e
cd "$(dirname "$0")"
docker build -t gtavi-ps5-sdk .
# the whole repo: src/Makefile embeds ../ui/index.html (the Web UI)
docker run --rm --platform=linux/amd64 -v "$PWD:/repo" -w /repo/src gtavi-ps5-sdk make
ls -la src/*.elf
