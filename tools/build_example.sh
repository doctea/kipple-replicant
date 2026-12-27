#!/usr/bin/env bash
# Builds and runs an example with the library, for checking it works here.
#   tools/build_example.sh [example] [seconds] [actions]
#   tools/build_example.sh hello 3 "b b"
# CXX picks the compiler (default g++). On Windows (MSYS2 or Git Bash with MinGW) it links Winsock
# and WinMM too.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
name="${1:-hello}"
seconds="${2:-3}"
actions="${3:-b b}"
cxx="${CXX:-g++}"
out="$root/build/$name"
mkdir -p "$out"

libs=()
case "$(uname -s)" in
	MINGW*|MSYS*|CYGWIN*) libs=(-lws2_32 -lwinmm -static) ;;
esac

"$cxx" -std=gnu++17 -O1 -g -Wall -Wno-unused-function -DDESKTOP_SIM \
	-I"$root/include" \
	"$root/examples/$name/main.cpp" "$root"/src/*.cpp \
	-o "$out/$name" "${libs[@]}"

cd "$out"
"./$name" "$seconds" "$actions"
ls
