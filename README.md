# Mario Party Trinity Online

Mario Party 1, 2 and 3 in one game, to play **over the internet with up to 4 people**, one or more on each PC, with Linux
and Windows in the same match. It is a native game: no emulator and no screen streaming.

> **In development.** There is a [test version](https://github.com/GuilhermeRosini/mario-party-trinity-recomp-online/releases/tag/v0.9.13)
> for Linux and Windows. Friends in different homes have played together with an earlier version, v0.9.5, but it is little tried yet, so expect problems.

## How to play online

1. **[Download the game](https://github.com/GuilhermeRosini/mario-party-trinity-recomp-online/releases/tag/v0.9.13)** for
   Linux or Windows. Everyone needs the same version.
2. **Add your own ROMs**, the USA releases of Mario Party 1, 2 and 3. Each player uses their own; this project provides
   none.
3. **One person creates the room**: *Multiplayer Online*, then *Create room*. Copy the code and send it to your friends.
4. **The others join**: *Multiplayer Online*, then *Join room*, type the code and press *Ready*.
5. **Whoever created the room starts the match**, and each person plays with their own keyboard or controller.

### Two people on one PC

Online, two couples can play from two homes: one keyboard and one controller on each PC, say. In the room, on each PC,
press *Players on this PC*; each person then presses a key, or a button on their controller, and *Done*. Everyone gets a
place in the match, up to 4 in all, and bots take the rest.

Without the internet, *Local Multiplayer* on the first screen asks the same and starts the game. One person can have the
keyboard, everyone else needs a controller.

### Playing with the keyboard

No controller is needed, online or offline. While you play with the keyboard, the games show **your keys** in place of
the Nintendo 64's buttons, in their texts and in the minigames' instructions:

| Key | Button | | Key | Button |
|---|---|---|---|---|
| W A S D | Control Stick | | Arrow keys | C buttons |
| Space | A | | I J K L | Control Pad |
| Left Shift | B | | Enter | Start |
| Q | Z | | E, R | L, R |

Change any of them on the *Controls* tab of the settings: the pictures follow.

### The mouse

Point and click in the menus, the games' own too: the title screen, your file and name, the party's setup, the
castle, the Mini-Game Room, a minigame's rules, and the messages, choices and pause on a board. The left button chooses
(A), the right one goes back (B) and the wheel moves up and down. Playing stays on the keyboard or a controller: inside a
minigame the mouse does nothing, so nobody gets to aim with it.

### Playing with a controller

Plug it in at any time, even in the middle of a match: whichever you used last, the keyboard or the controller, decides
which buttons the games show. With a **PlayStation controller** they are its own ("press ✕!"); with any other, the
Nintendo 64's. With two people on one PC, a board shows the buttons of whoever's turn it is, and a minigame's rules
show each player's in turn (from v0.9.9 on).

| Nintendo 64 | PlayStation | Xbox | | Nintendo 64 | PlayStation | Xbox |
|---|---|---|---|---|---|---|
| Control Stick | Left stick | Left stick | | Z | L2 | LT |
| A | ✕ | A | | L | L1 | LB |
| B | □ or ○ | X or B | | R | R1 or R2 | RB or RT |
| C buttons | Right stick | Right stick | | Start | Options | Menu |

If Steam or another program makes your DualShock 4 look like an Xbox controller, choose *PlayStation* in *Button Icons*,
on the *General* tab.

### In English or Brazilian Portuguese

From v0.9.6 on, the button at the bottom right of the first screen changes the language at once: the
program's own menus, and what the three games say in their message boxes, in the games' own pixel letters. The same
choice is *Language*, on the *General* tab. Names people know (characters, items, boards, minigames, spaces) stay in
English, and so does what the games draw as a picture, such as titles. The players in a room can each use their own
language.

### Good to know

You don't need four people. The game's own computer players take every place nobody has, and the room shows which ones,
so you can start with one, two or three.

- The match uses the Mario Party 3 save of whoever created the room, and Mario Party 1 and 2 start on new ones. Nobody's
  own saves are changed.
- **If someone's game closes or their internet drops, the match waits 1 minute for them.** They open the game again and
  press *Return to your match*: no code to type, everyone keeps their place, and the party goes on from the start of the
  latest turn (in the first turn, it starts again). This also works for whoever created the room. If they don't come
  back, the match ends for everyone.
- The PCs connect directly to each other, so players in a room may see each other's IP address, over IPv6 where both have it. The game asks each
  router to let the match in (UPnP). Some networks block this kind of connection all the same: if joining fails, let
  another player create the room, turn UPnP on in a router you can change, and let UDP port 7100 in through your PC's
  firewall (on Linux with ufw, `sudo ufw allow 7100/udp`; on Windows, allow the game when Windows asks).

## Status

| Part | Status |
|---|---|
| Linux and Windows in the same match | Works between two copies on one PC, Windows run through Wine: a board of each game and some of Mario Party 1's and 2's minigames. Whole matches are not tried on a real Windows PC yet |
| Room with a code, in the menu | Works between copies on one PC, through the real room-code service on the internet |
| Computer players in the places nobody has | Works with one, two and three people |
| Keys shown in place of the buttons | Works in the three games' texts, boards, instructions and pause screens. |
| Controllers | Tested with simulated controllers only: a PlayStation one plugged in, used in turn with the keyboard and unplugged in the middle of an online match, and an Xbox one offline. A player has used a real DualShock 4 in the menus on Windows, and no more is known yet. |
| Three and four players | Works on one PC, two of the four copies on Windows through Wine: turns and minigames on a board |
| Coming back to a match after closing the game | Works on one PC, with up to four copies, Linux and Windows through Wine: on a board, in a minigame and in the first turn, for a guest and for whoever created the room |
| A slow or unreliable connection | Works with one simulated on one PC: up to 0.3 s there and back and 8% of the data lost |
| Players with different versions | Refused before the match starts, with a message saying whose game differs |
| A match between two homes | With v0.9.5, players in different homes joined a room by its code, Windows and Linux together, and played a session. That is one group's report: other homes and networks may differ |
| The mouse in the games' menus | Works in the menus from the title to a board, alone and in an online match, on Linux and on Windows through Wine. Choosing items on a board, the results and a duel's setup are not tested yet |

The game is [Mario Party Trinity: Recompiled](https://github.com/n64hub/mario-party-trinity-recomp), by n64hub. Its
online play builds on the work of [drwienerful](https://github.com/drwienerful/mario-party-3-online). GPL-3.0 license.

The rest of this page is the original project's documentation, with this version's names and downloads.

---

## Mario Party Trinity: Recompiled

> **Made with AI.** Almost all of the code, documentation and tests in this repo were written by AI agents
> (Claude), directed and play-tested by people. None of it is offered to the upstream projects it builds on, which
> don't take AI-written code.

Every board and every minigame of Mario Party 1, 2 and 3, played as one game. Mario Party 3 (MP3) runs the party
from start to finish, with its characters, items and rules, and the boards and minigames of its two guests, Mario Party
(MP1) and Mario Party 2 (MP2), are part of it. The guests' minigames are not remade: MP1 and MP2 run in the same
program, unseen until one of theirs comes up, and play it with their own code.

It is a native PC port, not an emulator, built from the three games' own static recompilations
([Mario Party](https://github.com/n64hub/mario-party-recomp),
[Mario Party 2](https://github.com/n64hub/mario-party-2-recomp) and
[Mario Party 3](https://github.com/n64hub/mario-party-3-recomp)). The repo and its releases hold no ROM and nothing made
from one: you supply your own three.

## Getting it

This version's releases are on [its Releases page](https://github.com/GuilhermeRosini/mario-party-trinity-recomp-online/releases),
each with what changed in it:

- **Windows**: unzip the `.zip` and run `MarioPartyTrinityOnline.exe` from that folder. It needs a recent Visual
  C++ 2015-2022 redistributable (x64).
- **Linux (x86-64)**: extract the `.tar.gz` and run `MarioPartyTrinityOnline` in that folder. It needs glibc 2.35 or
  newer (Ubuntu 22.04, Debian 12 or later), a Vulkan driver, and GTK 3 and FreeType, which desktop distributions have;
  it brings its own SDL2.

From v0.9.11 on, once your ROMs are loaded, the game puts the title screen's Mario and friends on its own icon: on
Windows on the `.exe` itself, on Linux on a *Mario Party Trinity Online* shortcut in its folder and in your applications
menu (a Linux program file can't show an icon; in KDE's file manager the folder then shows the shortcut alone). The
launcher's background, with the three games' characters, is made then too. The pictures come from your own ROMs, so the
download doesn't have them.

From v0.9.11 on, the menu shows a green *Update to the latest version* button when a new version is out: it downloads the
version, puts it in place and restarts. Your ROMs, saves and settings stay.

## The ROMs

All three games are needed, each the USA release as a 32 MiB ROM. Other regions are not supported.

| Game | SHA-1 of the `.z64` |
|---|---|
| Mario Party | `1159bd56730094bfc71be30113e1cfc8bacf34f3` |
| Mario Party 2 | `166eda1c05670d337e2c3f15a5db528ae1e5d6e3` |
| Mario Party 3 | `6beb80ff822b96bcf85dcdb512e8b2b7969d8259` |

The launcher has a row for each game. Load ROMs takes them in any order, one or several at a time (a byteswapped `.v64`
or `.n64` too), and says what is wrong with a file it refuses. Single Player shows once all three are in, and a later start
asks for nothing. The version you run is in the bottom left corner.

What's New, over it, has the notes of every recent release. When there is a newer one the button says so, and Update and
Restart on its page downloads it, puts it in the program's place and starts it: your saves, settings and ROMs stay. The
launcher looks at each start; Check for Updates on the General tab turns that off.

Quiver Launcher and RecompLauncher can find the three among your files and hand them to the
program, which then starts with all three in: each release has the `recomplauncher.json` they read, made from the three
games' own by `cmake/inject.cmake`.

The ROMs, settings and saves are kept in the program's own folder, `%LOCALAPPDATA%\MarioPartyTrinityOnline` on
Windows and `~/.config/MarioPartyTrinityOnline` on Linux, or beside the program with a `portable.txt` there. It
shares nothing with an install of the original Trinity or of the single games. A launcher that sets `RECOMPLAUNCHER_DATA` to a folder, as
RecompLauncher and Quiver Launcher do, has everything the program writes kept there instead.

## What's in it

### Boards

Board select has a page for each game, flipped with L and R: MP3's own six, MP2's six and MP1's eight.
Every one is open from the start, MP1's and MP2's each with its own picture, name, difficulty and story.

A guest board has its own game's map, spaces, look, music and events, and computer players decide at those events as
they do there. Chance Time, the Bowser spaces, the party's opening and its Superstar ending are that game's too. MP3's
items work on every board, but for the few a board has no use for (no Koopa Kard where there is no bank).

| Mario Party | Its own events |
|---|---|
| DK's Jungle Adventure | Whomps in the way, coin gates and the boulder |
| Peach's Birthday Cake | Piranha Plants that steal Stars, and the Flower Lottery |
| Yoshi's Tropical Island | Thwomps' tolls, and Toad and Bowser trading islands |
| Wario's Battle Canyon | Cannons between the plateaus, and the Fly Guy's rides |
| Luigi's Engine Room | Red and blue doors, the pipe and the steam |
| Mario's Rainbow Castle | Toad and Bowser taking turns at the top |
| Bowser's Magma Mountain | The eruption, and roulettes for the shortcuts |
| Eternal Star | Seven keepers to duel for their Stars, and the warps |

| Mario Party 2 | Its own events |
|---|---|
| Western Land | The train and the Hootenanny |
| Pirate Land | Thwomps' tolls, the pirates' cannons and Sushi's ride |
| Horror Land | Day and night, the Whomps, Mr. I and Big Boo |
| Space Land | The Bowser Coin Beam and the Snifit Patrol |
| Mystery Land | The warps, the Slow Curse and the UFO rides |
| Bowser Land | Bowser's Parade, his bank and his Item Shop |

The party setup also asks for MP1's extras: the Event Block and the Speed, Slow, Warp, Plus and Minus Blocks. They are
on for MP1's boards until you turn them off, and off for MP2's and MP3's until you turn them on. On an MP1
board it asks for the Item Shop too, off at first: MP3's item shops on the board, which MP1's boards never had. Battle
Spaces there, off at first too, makes three or four of its spaces MP2's and MP3's battle spaces.

### Minigames

- All six of MP3's roulettes (4-player, 1 vs 3, 2 vs 2, Item, Battle and Duel) draw from MP3's and MP2's minigames of
  their kind, and all but Battle and Duel, which MP1 has none of, from MP1's. Each is listed by its own name with its
  game's logo beside it. Party setup's Mini-Game option can leave a game's minigames out, or pick them one by one.
- What a minigame pays goes back to the board: its coins, the Battle's pot, an item or the Duel's stakes.
- The minigames MP2 remade from MP1 (Bumper Balls, Face Lift, Bobsled Run...) are in twice, each game's own version.
- MP1's 1-player minigames (Memory Match, Ground Pound, Bumper Ball Maze...) are in the Item roulette, played alone for
  coins in place of an item.
- MP3's Mini-Game Room holds the guests' minigames too, on pages of their own, MP1's 1-player ones on the Item shelf.
  One opens there once it has come up in a party, and its best times and distances are kept. MP2's Driver's Ed, which no
  party has, is there from the start, its five courses each with their best time.
- A coin bank keeps every party's coins, a Star as 50, and buys minigames not played yet in the Mini-Game Room. The
  green computer in MP3's Peach's Castle shows what is in it, and sells Mario Party 2's five costumes there, to wear on
  any board (L and R on the character select change one character's, Z changes Yoshi's colour), five outfits in a
  board's colours for the whole party (Start on the character select), each once you have played that board, ten colours for Yoshi, and four special banks that can make a
  party's coins more, Mario Party 1's Lucky Box and Casino Box among them.
- The computers in MP3's Peach's Castle have pages for all three games: the minigame records, and each board's games
  played and wins by character.
- The Sound Room there plays the songs and sounds of all three games: MP2's play lists, MP1's Juke Box and its parrot.

### Characters and items

- All eight of MP3's characters play everything. Daisy and Waluigi, whom MP1 and MP2 never had, play those games'
  minigames as themselves, with their own models, faces, names and voices.
- Toad, Baby Bowser and Game Guy can play too, once Party Extras is on (General tab; off by default, from the next
  start): a party's character select has a third row with them, made from your own Mario Party 3.
  They look and sound like themselves in all three games. A few things made for one character in MP1's and MP2's
  minigames (a car, a doll, a bowling pin) are still those of the character whose place each takes. Not in online play.
- Daisy and Waluigi can be played in MP3's Story Mode too, where Luigi, Peach and Wario take the parts they leave open.
- MP2's Bowser Bomb is an item here, on every board, won in MP2's Item minigames. At the end of the round, Bowser comes
  out, rolls three dice and takes every coin of each player he passes. Turn it off at the party's setup to play without.

### On a PC

- Widescreen, high resolutions and high frame rates, in all three games' parts.
- One set of settings for the three, in the menu (Esc), Character Models and 2D Backgrounds among them.
- A gamepad for each player, up to four, or the keyboard for player 1, with its keys shown in place of the games' button
  pictures (Button Icons, on the General tab). To choose who plays which, start with Local
  Multiplayer, or press Assign players on the menu's Controls tab.
- Fast-Forward: hold the right bumper, or Tab, to play the game three times as fast, for the computer players' turns or
  an event seen before. The music and sounds keep their normal speed. The General tab sets its speed (2x to 5x),
  whether it is held or pressed on and off, and how loud the game is meanwhile, down to silent.
- Two more options come with Party Extras on (General tab). Startup Logos goes straight to the title screen, and Mode
  Rules starts Battle Royal, Duel and the Mini-Game Room without asking whether you want to hear the rules.
- Rewind and save states, once Rewind and Save States is on (General tab; off by default, from the next start): hold the
  left stick pressed in, or Backspace, to go back through the last minutes. F5 keeps one moment and F7 returns to it,
  until the program closes. The Controls tab binds them to a gamepad. Not in online play.
- Mods made for Trinity, and RT64 texture packs, from the launcher's Mods. Mods for the three games' own Recompiled
  programs don't load here, but can be ported: `docs/mods.md`.

## Not there yet

- The guests' minigames in MP3's other minigame modes, beyond the Mini-Game Room.

What players have found is in the [issues](https://github.com/n64hub/mario-party-trinity-recomp/issues). When something
looks wrong, open one with the release's version, the board or minigame and a picture or clip.

## Docs

- `docs/vision.md`: what the game should be, and how to choose where nothing is decided yet.
- `docs/decisions.md`: the design decisions, one a line, with what is not built yet and the open questions. A
  change that makes a design call adds it there.
- `docs/boards.md`: how another game's board is rebuilt in MP3, and how to test one.
- `docs/menus.md`: MP3's menus and how they hold every board and minigame.
- `docs/characters.md`: Daisy and Waluigi in the guest games and in Story Mode.
- `docs/mods.md`: installing mods, making them for Trinity, and porting an MP3 mod.

## Building

Clone with the games' recomps:

    git clone --recursive https://github.com/n64hub/mario-party-trinity-recomp

The build reads the three ROMs, which never go into git. Put them in `roms/` as `marioparty.us.z64`,
`marioparty2.us.z64` and `marioparty3.us.z64`, or under the same names in each game's own `roms/`
(`lib/mario-party-recomp/roms/`, `lib/mario-party-2-recomp/roms/` and `lib/mario-party-3-recomp/roms/`).

### Linux

    tools/build.sh

Run it in MP3's Linux build image (`lib/mario-party-3-recomp/tools/docker/Dockerfile.linux`), from the
repository's root. The program and what it reads beside it are staged in `build/stage`.
With `CCACHE_DIR` set to a folder that outlives the container, a later build in
another checkout compiles only what changed; the shaders are kept beside it, in `$CCACHE_DIR-dxc`.

### Windows

    tools/build_windows.sh [<jobs>]

Cross-built on Linux with clang-cl and lld-link, in the image `tools/docker/Dockerfile.windows` makes, from the
repository's root:

    docker build -t trinity-windows - < tools/docker/Dockerfile.windows
    docker run --rm -v "$PWD:/src" -v trinity-ccache:/ccache -w /src trinity-windows tools/build_windows.sh

Building the image downloads Microsoft's C runtime and Windows SDK from Microsoft and accepts their license. The
program and its DLLs are staged in `build/windows`.

### Testing

`COMBINED_MP2_ROM` and `COMBINED_MP1_ROM`, set to a ROM's path, are read over the stored MP2 and MP1 ones (and
`marioparty2.us.z64` or `marioparty.us.z64` in the directory it is run from when none is stored). A file that is not
that game is passed over for the next. `COMBINED_MP2=0` plays
MP3's minigames alone, `COMBINED_MP2=2` MP2's alone, `COMBINED_MP1=0` leaves MP1 out, and `COMBINED_MP1=2` with
`COMBINED_MP2=0` plays MP1's alone where it has them. `docs/boards.md` (Testing a board) has the boards' own.

### Releases

    tools/release.sh windows | linux | boot windows | publish [--prerelease]

Each release is a GitHub release with both builds, tagged `v<version>` (`COMBINED_VERSION` in
`cmake/inject.cmake`, which the launcher shows) and its notes in `releases/`. The script's header says how.

## How it's built

- **The three games** are their own recomps, unchanged, each at its own pin in `lib/`. All three pin the same
  N64ModernRuntime, RT64 and RecompFrontend.
- **One runs at a time.** `runtime-patches/slots.patch` gives the runtime a slot for each game. The others are parked
  with their threads waiting, and a switch, a few milliseconds inside a fade to black, swaps the whole state: memory,
  scheduler, timers, overlays, ROM and save.
- **They meet in one file.** `src/combined.cpp` switches to MP1 or MP2 with MP3's players when a minigame or a scene of
  theirs comes up, and brings the outcome back. Its header lists what crosses.
- **The guests' boards are MP3 code.** `mp3-patches/boards.c` and `src/boards.cpp` play one on Chilly Waters' overlay
  with its setup replaced, reading the map, spaces, pictures and music from the guest's ROM as it runs
  (`docs/boards.md`).
- **The rest are patches to each game**, for this program only: `mp3-patches/` (the roulettes, board select, the
  Mini-Game Room, the title, the items), and `mp1-patches/` and `mp2-patches/` for the guests. Each file's header says
  what it does.
- **The games' names never meet.** On Linux each guest is linked into one object with its names made local
  (`tools/build.sh`). Windows has no such partial link, so each guest's names get a prefix, `mp1_` or `mp2_`
  (`tools/build_windows.sh`, `tools/coff_names.py`).

## Thanks

Thanks to [clintosfan](https://github.com/clintosfan), who has played it build after build, reported what was off in
its boards and minigames, and sent fixes for some of it, and to [Fridolin86](https://github.com/Fridolin86), who works
on it too.

## License

GPL-3.0 (`LICENSE`), as the three recomps it is built from.
