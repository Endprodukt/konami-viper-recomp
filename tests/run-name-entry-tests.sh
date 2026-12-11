#!/bin/sh
# The rankings' name entry of runtime/enhanced.c, without ROMs: the keyboard's letters, a steering
# wheel picking them by its position, a key over the wheel. Once per layout of the hook (the index
# in a register alone: Code One Dispatch; also kept in a field: Thrill Drive 2).
set -eu
cd "$(dirname "$0")/.."
TEMP_TEST_DIR=$(mktemp -d)
trap 'rm -rf "$TEMP_TEST_DIR"' EXIT HUP INT TERM
case $(uname -s) in
    Darwin) GC_SECTIONS=-Wl,-dead_strip ;;
    *) GC_SECTIONS=-Wl,--gc-sections ;;
esac
for GAME in code1d thrild2; do
    mkdir -p "$TEMP_TEST_DIR/$GAME"
    python3 - "$TEMP_TEST_DIR/$GAME" "$GAME" <<'PYCONFIG'
import sys
sys.path.insert(0, 'tools')
import game
game.write_config_header(game.load(sys.argv[2]), sys.argv[1])
PYCONFIG
    ${CC:-cc} -std=c11 -D_DEFAULT_SOURCE -D_DARWIN_C_SOURCE -Wall -Wextra -Wno-missing-field-initializers \
        -ffunction-sections -fdata-sections -Iruntime -I"$TEMP_TEST_DIR/$GAME" \
        tests/test_name_entry.c "$GC_SECTIONS" -lm -o "$TEMP_TEST_DIR/$GAME/name"
    "$TEMP_TEST_DIR/$GAME/name"
done
