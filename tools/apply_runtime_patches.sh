#!/usr/bin/env bash
# Patches the three games' runtimes: N64Recomp-browser's patches into each game's lib/ (as each game's own build does),
# then runtime-patches/slots.patch into the host game's N64ModernRuntime (MP3's), which the combined program links,
# runtime-patches/launcher.patch into MP3's main.cpp: its launcher calls src/launcher.cpp's, which asks for all three
# ROMs, and the launcher shows the program's own version (COMBINED_VERSION), where cmake/inject.cmake defines
# COMBINED_LAUNCHER (a plain MP3 build of the same checkout keeps its own), and the games' pad is src/menu_mouse.cpp's, the
# player's with what the mouse presses in their menus, and runtime-patches/config.patch into MP3's
# config.cpp: its Graphics tab gets src/settings.cpp's options too, where inject.cmake defines COMBINED_SETTINGS.
# runtime-patches/renderer.patch goes into MP3's RecompFrontend: its set_render_to_ram, read once as the renderer starts,
# is read before each display list, so src/room_books.cpp can have a few frames copied to RDRAM. And its set_button_pack
# puts one more folder of textures over the games' (src/key_icons.cpp), and COMBINED_DUMP_TEXTURES=<folder> has the
# textures drawn written there.
# runtime-patches/stick-repeat.patch goes into MP3's RecompFrontend too: recompui's stick repeat remembers the axis
# that started it, so a stick resting slightly off centre stops repeating when released instead of staying latched.
# runtime-patches/language.patch goes into MP3's RecompFrontend as well: every text of a menu is shown through the program's
# translation (src/language.cpp), and all of them again when the language changes.
# runtime-patches/letters.patch goes there too, and letter-colours.patch into its RmlUi: large texts have a font of their own
# (fonts/, tools/party_font.py), with a colour for each letter (src/party_letters.cpp).
# runtime-patches/modal-backdrop.patch as well: the settings stand on the launcher's picture (src/online_theme.cpp).
# runtime-patches/engine.patch goes into each game's lib/mario-party-engine, until their pins have it: a process whose game
# thread is ended while it runs ends too, which a start over in the same window needs of a guest parked in one.
# runtime-patches/same-math.patch goes into MP3's retarget.cpp: where cmake/inject.cmake defines COMBINED_SAME_MATH, it takes
# its sines and arcs from src/same_math.h, so a Linux and a Windows copy make the same movements.
# runtime-patches/netplay.patch goes into MP3's engine, the one whose netplay the program has: the game check goes by
# tools/compat_id.sh's code of what the program was built from, not its file's, so Linux and Windows can play together,
# and the Online page is for every player (src/launcher.cpp opens it), and looks as src/online_theme.cpp has it. A room by
# code keeps its port on the host's router while it waits, and asks either player's router to open one (UPnP).
# runtime-patches/held-picture.patch goes into MP3's rt64: while an online match waits for a player (src/online.cpp), the
# last picture is presented again, so the box saying so shows over it.
# runtime-patches/written-buttons.patch goes into MP3's rt64 too: src/key_icons.cpp can change a text's picture as it is
# drawn, for the buttons MP1 writes into its texts.
# MP2's and MP1's own lib/ are built only for their game code and headers; the slot patch adds declarations, no
# layouts, so their objects built without it link against MP3's patched runtime. Safe to run again: apply.cmake puts a runtime it finds changed back first, so the patch goes on a clean one.
# The program's own icon (icons/, tools/icon.py) goes over MP3's: the Windows .exe's, the window's and the launcher's.
set -euo pipefail
cd "$(dirname "$0")/.."
# A build host that syncs the checkout runs this too, where there may be no cmake: tools/build.sh runs it again in its
# image, which has one, so nothing is lost by leaving it to that.
command -v cmake > /dev/null || { echo "apply_runtime_patches.sh: no cmake here; tools/build.sh patches in its image"; exit 0; }
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp lib/mario-party-recomp; do
    (cd "$game" && cmake -P lib/N64Recomp-browser/patches/apply.cmake lib)
done
apply() { # <checkout> <patch> [<files the patch alone changes>...]
    local patch="$PWD/runtime-patches/$2" kept
    # The patch as it went in is kept in the checkout's git dir: one changed since (a newer Trinity) is taken out first.
    kept="$(git -C "$1" rev-parse --absolute-git-dir)/trinity-$2"
    if [ -f "$kept" ] && ! cmp -s "$kept" "$patch" && git -C "$1" apply --reverse --check "$kept" 2> /dev/null; then
        git -C "$1" apply --reverse --whitespace=nowarn "$kept"
        echo "$2: changed since it went in, so the old one is out"
    fi
    if git -C "$1" apply --reverse --check "$patch" 2> /dev/null; then
        echo "$2: in already"
    else
        # A checkout kept from an earlier build may hold the patch as it was then: that file back to its commit first.
        # Only where the patch doesn't go on as the file is, since that drops a change being tried in the same file.
        if [ $# -ge 3 ] && ! git -C "$1" apply --check "$patch" 2> /dev/null; then
            echo "$2: doesn't go on as ${*:3} is, so that is put back to its commit first"
            git -C "$1" checkout -q -- "${@:3}"
        fi
        git -C "$1" apply --whitespace=nowarn "$patch"
        echo "$2: applied"
    fi
    cp "$patch" "$kept"
}
apply lib/mario-party-3-recomp/lib/N64ModernRuntime slots.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend renderer.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend stick-repeat.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend language.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend letters.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend modal-backdrop.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend/recompui/lib/RmlUi letter-colours.patch
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp lib/mario-party-recomp; do
    # a pin that has the change already takes no patch
    git -C $game/lib/mario-party-engine grep -q reason_terminated HEAD -- src/process_threads.cpp ||
        apply $game/lib/mario-party-engine engine.patch src/process_threads.cpp
done
apply lib/mario-party-3-recomp/lib/rt64 held-picture.patch
apply lib/mario-party-3-recomp/lib/rt64 written-buttons.patch
apply lib/mario-party-3-recomp launcher.patch src/main/main.cpp
apply lib/mario-party-3-recomp config.patch src/game/config.cpp
apply lib/mario-party-3-recomp same-math.patch src/game/retarget.cpp
apply lib/mario-party-3-recomp/lib/mario-party-engine netplay.patch src/netplay/engine_native.cpp \
    src/netplay/engine_native.h src/netplay/lobby.cpp src/netplay/lobby.h src/netplay/menu.cpp src/netplay/menu.h \
    src/netplay/netplay.h src/netplay/punch.cpp src/netplay/punch.h src/netplay/relaunch.cpp src/netplay/relaunch.h src/netplay/room_code.cpp \
    src/netplay/room_code.h src/netplay/room_pages.cpp src/netplay/session.cpp
font=lib/mario-party-3-recomp/assets/PartyLetters.ttf
cmp -s fonts/PartyLetters.ttf $font || { cp fonts/PartyLetters.ttf $font; echo "PartyLetters.ttf: among the assets"; }
for icon in 512.png app.ico icon.bmp; do
    cmp -s "icons/$icon" "lib/mario-party-3-recomp/icons/$icon" && continue
    cp "icons/$icon" "lib/mario-party-3-recomp/icons/$icon"
    # The build looks at app.rc alone, not at the app.ico it names.
    [ $icon != app.ico ] || touch lib/mario-party-3-recomp/icons/app.rc
    echo "$icon: the program's own"
done
