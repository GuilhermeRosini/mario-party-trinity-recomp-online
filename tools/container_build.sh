#!/usr/bin/env bash
# Builds the program in its image, with podman or docker, whichever is there (podman first: it needs no root service):
#
#     tools/container_build.sh linux      # tools/build.sh in MP3's Linux image: build/stage
#     tools/container_build.sh windows    # tools/build_windows.sh in the Windows image: build/windows
#
# The image is made at the first run, and again when its Dockerfile changes. Making the Windows one downloads Microsoft's
# C runtime and SDK and accepts their license, which is the user's to do, so it asks for ACCEPT_MICROSOFT_LICENSE=1.
# JOBS=<n> keeps the build to n processors (all of them otherwise): each may take a gigabyte or more.
# What is compiled is kept in the volume trinity-ccache, so a later build compiles only what changed. Build the two
# systems in two checkouts: the patches' objects are in the games' own folders, and one would find the other's.
set -euo pipefail
cd "$(dirname "$0")/.."
system=${1:-}
case "$system" in
linux) file=lib/mario-party-3-recomp/tools/docker/Dockerfile.linux script=tools/build.sh ;;
windows) file=tools/docker/Dockerfile.windows script=tools/build_windows.sh ;;
*) echo "usage: tools/container_build.sh linux | windows" >&2; exit 1 ;;
esac
run=$(command -v podman || command -v docker) || { echo "container_build.sh: install podman or docker first" >&2; exit 1; }
other=$([ $system = linux ] && echo build/windows || echo build/stage)
[ ! -e $other ] || { echo "container_build.sh: this checkout has built the other system ($other): use another" >&2; exit 1; }

sum=$(sha256sum < $file)
image=localhost/trinity-$system:${sum:0:12}
if ! "$run" image inspect "$image" > /dev/null 2>&1; then
    if [ $system = windows ] && [ "${ACCEPT_MICROSOFT_LICENSE:-}" != 1 ]; then
        echo "The Windows image downloads Microsoft's C runtime and SDK and accepts their license" >&2
        echo "(https://go.microsoft.com/fwlink/?LinkId=2086102). If you accept it: ACCEPT_MICROSOFT_LICENSE=1 $0 windows" >&2
        exit 1
    fi
    "$run" build -t "$image" - < $file
fi
jobs=${JOBS:-$(nproc)}
exec "$run" run --rm -v "$PWD:/src" -v trinity-ccache:/ccache -e CCACHE_DIR=/ccache/ccache -w /src "$image" \
    taskset -c "0-$((jobs - 1))" bash $script
