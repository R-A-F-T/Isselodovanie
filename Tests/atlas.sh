#!/bin/sh
# From the project root run "sh Tests/atlas.sh". Requires Node and a C++17 compiler.
# The same JS files and road header are used in the game. No UE/Slate stubs.
set -eu
cd "$(dirname "$0")/.."
runner=$(mktemp "${TMPDIR:-/tmp}/ural-atlas.XXXXXX")
trap 'rm -f "$runner"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -O2 -ISource/ALongLife Tests/atlas.cpp -o "$runner"
node <<'JS' | "$runner"
const fs=require('node:fs'),vm=require('node:vm');
globalThis.window=globalThis;
const bridge=fs.readFileSync('Source/ALongLife/AlderSimulation.cpp','utf8');
for(const [,file] of bridge.matchAll(/TEXT\("([a-z]+\.js)"\)/g))
  vm.runInThisContext(fs.readFileSync('Content/Rules/'+file,'utf8'),{filename:file});
const s=Life.create(74),w=Life.world(s);
console.log(s.player.x,s.player.z,w.roads.length,w.sites.length);
for(const r of w.roads)console.log(r.x1,r.z1,r.x2,r.z2,r.width);
for(const v of w.sites)console.log(v.id,v.x,v.z);
JS
