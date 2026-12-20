project=$(dirname $(realpath $0))
set -eu
cp -n "$project/src/config.h.example" "$project/src/config.h"
cmake -B "$project/build" -S "$project"
cmake --build "$project/build" -j4