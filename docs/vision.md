# Vision

What Mario Party Trinity: Recompiled should be, and how to choose when a question about it has no answer yet.
`docs/decisions.md` has the concrete decisions, by number. Where a decision there differs from a line here, the decision
holds, with its reason. A new thought about where the game is going goes here; what it means for one screen, board or
minigame goes there.

## One game

- It feels like one game, never three in a box: no loading, no change of window, sound or controls that gives a switch
  away (4).
- The three games are respected, and tweaked where that makes sense. A board or minigame plays as in its own game, and a
  tweak has its reason written down (22).
- It looks like Mario Party 3 because that was the practical way to start. Over time it should look no more like 3 than
  like 1 or 2: about halfway a mix of the three, halfway its own (92). "Mario Party 3 has it so" is no reason of its own
  for how a new or changed screen looks. A screen changes when it is worked on, and the game never looks like two at once.
- The same everywhere: what is decided for one minigame, board or screen holds for every one of its kind, in all three
  games. An exception has its reason in the decisions (53, 71). A fault is fixed in every place that shares its cause.

## Good choices before options

- A good choice made for the players comes before making them choose. Some options are still needed, and wanted (93).
- An option is weighed before it is built, also one that is asked for: how many would use it, and which other options it
  meets, since every pair that can meet has to be tested.
- What a game had is on as that game has it. What adds to or changes how it plays starts off (25, 80). A better picture
  starts on.
- What shapes a party is chosen at the party's setup or bought in the coin bank (37, 76). The settings' tabs are for the
  picture, the sound and the controls.
- No two options do the same thing, one that needs another is greyed out while that is off, and a plain fix gets none.

## The picture

- It fills the window, whatever its shape, and nothing is distorted to do it. 3D shows more of the scene, in each view of
  a split screen too. A flat backdrop is tiled, zoomed or mirrored. Bars are only for where every way to fill looks wrong.
  A place still held at 4:3 is unfinished, not meant.
- What belongs at the edge is at the window's edge: panels in the corners, wipes over all of it, and what slides in
  comes from outside. What a wide view shows by accident is hidden by the camera or by more scene, not by bars.
- Motion is smooth at every frame rate, also where the originals moved in steps. A flicker, a jump or a missing piece is
  a fault even on a single frame.
- It may be better than the console's. A flaw that is easy to see is put right even if the original has it, and one you
  have to look for is left. Where the program shows less than the console did, the console is right.
- A button is answered as fast as possible. The goal is one frame, and minigames come first.

## What is in the game

- Rules, timing, events and the characters' own design are the three games' own.
- Boards are open from the start (38). Minigames are earned, or bought early (63, 76).
- New characters, costumes and colours are part of the game, not a list of add-ons: picked, earned or bought where the
  game's own are (82, 88, 89). They are made on the player's PC from the three ROMs (73), so a character from another
  game stays out.
- What the three games already hold comes before anything made up.

## What gets built

- What it costs to build and to test is weighed against how many players it is for.
- Small and finished before large and half done: what is there is polished before more is added.
- A crash or a freeze doesn't wait for polish.
- A wish waits until somebody asks for it in an issue. For a large addition few would use, a pull request is welcome.
