#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
runner=$(mktemp "${TMPDIR:-/tmp}/ural-look.XXXXXX")
trap 'rm -f "$runner"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wshadow -Werror -ISource/ALongLife Tests/look.cpp -o "$runner"
"$runner"
python3 -B - <<'PY'
import sys
sys.path.insert(0,'Content/Python')
from alder_daylight import dome
from io import BytesIO

source=BytesIO(dome())
assert source.read(46).startswith(b'#?RADIANCE')
source.seek(0)
assert [source.readline() for _ in range(4)] == [b'#?RADIANCE\n', b'FORMAT=32-bit_rle_rgbe\n', b'\n', b'-Y 128 +X 256\n']
previous=None
for _ in range(128):
    assert source.read(4)==bytes([2,2,1,0])
    channels=[]
    for channel in range(4):
        pixels=bytearray()
        while len(pixels)<256:
            run,value=source.read(2)
            assert run>128
            pixels.extend([value]*(run-128))
        assert len(pixels)==256 and len(set(pixels))==1
        channels.append(pixels[0])
    row=[v * 2.**(channels[-1]-136) for v in channels[:3]]
    assert min(row)>.5 and max(row)<=1
    if previous:
        assert max(abs(p-q) for p,q in zip(previous,row))<.015
    previous=row
assert not source.read()
print('PASS lighting profiles, optional fallback and RGBE sky probe')
PY
