#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tempdir=$(mktemp -d "${TMPDIR:-/tmp}/ural-wardrobe.XXXXXX")
trap 'rm -rf "$tempdir"' EXIT
# The stand-in math types live in the test. Exercise the real procedural mesh code.
touch "$tempdir/CoreMinimal.h" "$tempdir/ProceduralMeshComponent.h"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -I"$tempdir" -ISource/ALongLife Tests/wardrobe.cpp -o "$tempdir/test"
"$tempdir/test"
