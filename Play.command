#!/bin/sh
cd "$(dirname "$0")" || exit 1
export PYTHONUTF8=1
for interp in "${UE_ROOT:-/Users/Shared/Epic Games/UE_5.5}/Engine/Binaries/ThirdParty/Python3/Mac/bin/python3" python3; do
    if command -v "$interp" >/dev/null 2>&1; then exec "$interp" Tools/unreal.py "$@"; fi
done
echo "Для запуска укажите папку движка в UE_ROOT или установите Python 3."
exit 1
