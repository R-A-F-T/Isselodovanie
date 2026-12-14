#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
case "$(uname -s)" in
  Darwin) target=Mac ;;
  Linux) target=Linux ;;
  *) echo 'Use node Tests/run.js on this platform.'; exit 1 ;;
esac
runner=$(mktemp "${TMPDIR:-/tmp}/ural-rules.XXXXXX")
trap 'rm -f "$runner"' EXIT
cc Tests/rules_runner.c -IThirdParty/AlderRules/src "ThirdParty/AlderRules/lib/$target/libAlderRules.a" -lm -pthread -o "$runner"
"$runner" Content/Rules/fleet.js Content/Rules/things.js Content/Rules/pastimes.js Content/Rules/tract.js Content/Rules/yard.js Content/Rules/nature.js Content/Rules/estate.js Content/Rules/club.js Content/Rules/outing.js Content/Rules/town.js Content/Rules/leisure.js Content/Rules/boat.js Content/Rules/glass.js Content/Rules/winterlife.js Content/Rules/rescue.js Content/Rules/sim.js Content/Rules/entry.js Tests/assert.js Tests/*.spec.js
