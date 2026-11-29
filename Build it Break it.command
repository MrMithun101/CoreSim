#!/bin/sh
# Double-click on macOS, or run from a terminal after building the app.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
for name in build-build-break build; do
    if [ -x "$root/$name/coresim" ] && [ -d "$root/$name/shaders" ]; then
        exec "$root/$name/coresim" --shader-dir "$root/$name/shaders" --scene build-break
    fi
done
printf '%s\n' 'Build first: cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 4'
exit 1
