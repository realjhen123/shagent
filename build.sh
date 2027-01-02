#!/bin/sh
set -eu
project=$(dirname $(realpath -- "$0"))
if [[ ! -e "$project/include/config.h" ]]; then
	cp "$project/include/config.h.example" "$project/include/config.h"
	${EDITOR:-vim} "$project/include/config.h"
fi
cmake -B "$project/build" -S "$project"
cmake --build "$project/build" -j4
ln -fs "$project/build/compile_commands.json" "$project/compile_commands.json"
