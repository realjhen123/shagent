project=$(dirname $(realpath $0))
set -eu
cp -n "$project/include/config.h.example" "$project/include/config.h"
cmake -B "$project/build" -S "$project"
cmake --build "$project/build" -j4
ln -fs "$project/build/compile_commands.json" "$project/compile_commands.json"
