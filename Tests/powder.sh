#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
runner=$(mktemp "${TMPDIR:-/tmp}/ural-snow.XXXXXX")
trap 'rm -f "$runner"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -ISource/ALongLife Tests/powder.cpp -o "$runner"
node -e 'require("./Content/Rules/rescue.js"); console.log(Rescue.pack([[-1,-1,5],[0,0,-12],[4,-4,150],[-7200,7200,19],[7123,-7012,-25]]))' | "$runner"
node Tests/run.js Rescue.spec.js Deformation.spec.js
