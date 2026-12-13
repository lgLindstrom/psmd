#!/bin/sh
set -eu

cd "$(dirname "$0")/../.."

# Unity comes from the installed ESP-IDF. An activated shell sets IDF_PATH; a
# plain one falls back to the installation EIM has selected.
if [ -z "${IDF_PATH:-}" ]; then
    IDF_PATH=$(python3 -c '
import json, os
path = os.path.expanduser("~/.espressif/tools/eim_idf.json")
state = json.load(open(path))
selected = state["idfSelectedId"]
print(next(i["path"] for i in state["idfInstalled"] if i["id"] == selected))
') || { echo "IDF_PATH is unset and no EIM installation was found" >&2; exit 1; }
    export IDF_PATH
fi

unity="$IDF_PATH/components/unity"
out="${TMPDIR:-/tmp}/psmd_button_test"
mkdir -p "$out"

# PSMD's code is warning-clean; upstream Unity is not, so it is built without
# -Werror. -Wno-unused-parameter matches the IDF build, which does not warn on
# the task argument.
cc -std=c11 -Wall -Wextra -Werror -Wno-unused-parameter \
    -I../../test/host/stub -Iinclude -I../psmd_board/include -I"$unity/unity/src" \
    -c psmd_button.c -o "$out/psmd_button.o"
cc -std=c11 -Wall -Wextra -Werror -Wno-unused-parameter \
    -I../../test/host/stub -Iinclude -I../psmd_board/include -I"$unity/unity/src" \
    -c test/host/button_test.c -o "$out/button_test.o"
cc -std=c11 -I"$unity/unity/src" \
    -c "$unity/unity/src/unity.c" -o "$out/unity.o"
cc -std=c11 -I"$unity/unity/src" \
    -c "$unity/unity_compat.c" -o "$out/unity_compat.o"

cc "$out/psmd_button.o" "$out/button_test.o" "$out/unity.o" "$out/unity_compat.o" \
    -o "$out/button_test"
"$out/button_test"
