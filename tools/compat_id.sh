#!/usr/bin/env bash
# What the program plays by, as one code: two copies may play online together where it is the same. It takes the place of
# the engine's code of the program's own file (runtime-patches/netplay.patch), which no Linux and Windows copy share.
#
#     tools/compat_id.sh sources               # the code of what the program is built from
#     tools/compat_id.sh header <code> <file>  # the C header with the whole code, once the games' patches are built
#
# The sources are the files that go into the program, as they are in this checkout, committed or not, and the commit of
# each game's recomp. A change made by hand inside lib/ is not seen, so build what others will play from a clean
# checkout. The games' built patches are in it too (tools/patches_id.sh): were a compiler to make them another way on
# one system, the two would refuse each other, not fall out of step.
# cmake/inject.cmake runs both.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
case "${1:-}" in
sources)
    {
        git ls-files -z -c -o --exclude-standard -- cmake mp1-patches mp2-patches mp3-patches runtime-patches src |
            sort -zu | while IFS= read -r -d '' f; do [ ! -f "$f" ] || sha256sum -- "$f"; done
        for game in mario-party-recomp mario-party-2-recomp mario-party-3-recomp; do
            echo "$game $(git -C "lib/$game" rev-parse HEAD)"
        done
    } | sha256sum | cut -d' ' -f1
    ;;
header)
    patches=$(bash tools/patches_id.sh)
    code=$(printf '%s\n%s\n' "$2" "$patches" | sha256sum | cut -d' ' -f1)
    printf '// tools/compat_id.sh\n#define COMBINED_COMPAT_ID "%s"\n#define COMBINED_COMPAT_SHORT "%s"\n' "$code" "${code:0:8}" > "$3"
    echo "compat id $code"
    ;;
*) echo "usage: tools/compat_id.sh sources | header <code> <file>" >&2; exit 1 ;;
esac
