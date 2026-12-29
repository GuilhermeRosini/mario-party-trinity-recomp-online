#!/usr/bin/env bash
# The SHA-256 of each game's built patches (its patches/patches.bin, the bytes that go into its memory), a line a game.
# The Linux and the Windows build write theirs to build/patches-linux.txt and build/patches-windows.txt. The two must be
# the same file: where they aren't, a Linux and a Windows copy can't stay in step online.
set -euo pipefail
cd "$(dirname "$0")/.."
for game in mario-party-recomp mario-party-2-recomp mario-party-3-recomp; do
    sum=$(sha256sum < "lib/$game/patches/patches.bin")
    echo "$game ${sum%% *}"
done
