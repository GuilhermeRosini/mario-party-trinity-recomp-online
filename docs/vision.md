# Vision

What Mario Party Trinity: Recompiled should be, and how to choose when a question about it has no answer yet.
`docs/decisions.md` has the concrete decisions, by number. Where a decision there differs from a line here, the decision
holds, with its reason. A new thought about where the game is going goes here; what it means for one screen, board or
minigame goes there.

Neither page is written in stone. The game is alive and grows, and a decision can be made over when there is a better
one, with care for what players already have (Playing alone, and progress).

The page is shared by those who steer the game, and a pull request is how it changes. What they haven't settled, or may
see differently, is at the end (To be settled).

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
- Boards are open from the start (38), a choice made with the party in mind. Minigames are earned, or bought early (63,
  76).
- New characters, costumes and colours are part of the game, not a list of add-ons: picked, earned or bought where the
  game's own are (82, 88, 89). They are made on the player's PC from the three ROMs (73), so a character from another
  game stays out.
- What the three games already hold comes before anything made up.

## Playing alone, and progress

- The party came first, and the decisions so far were made for it. What there is to do alone, and something to work
  towards, get more of the attention from here on.
- The two will pull against each other in places: a board that is open from the start (38) is not one to earn. Such a
  decision may be walked back. It is taken up by itself, with what it gives and what it costs, not changed in passing.
- What players have been given is respected. Changing it or taking it away is weighed carefully first.
- The coin bank (76), which clintosfan has thought a lot about, is the foundation to try first: what a player does earns
  coins, and coins open things.

## Online

- Online play is to be a complete experience, not a party with parts missing.
- It is built, but people have not tested it yet. Until they have, it is not called finished, and what they find comes
  before anything new for it.
- Each player brings what they have unlocked themselves, kept apart from the others', and what they do in a match counts
  towards their own progress at home. Half of that is there: a match pays into each player's own bank and opens its
  minigames for everyone in it (63, 76). What can be used in a match is still the host's (46, 82, 89, 99).

## What gets built

- Stability and fixes come before new content.
- What it costs to build and to test is weighed against how many players it is for.
- Small and finished before large and half done: what is there is polished before more is added. One complete experience
  is better than many loose pieces.
- A crash or a freeze doesn't wait for polish.
- A wish waits until somebody asks for it in an issue. For a large addition few would use, a pull request is welcome.

## To be settled

Where this page says too little, where the game is not yet what it says, and where the people who steer the game may
want different things. None of it is a fault: it is what to talk through. To settle one, change the lines above to say
what was agreed and take the point out here, in one pull request. Until then the decisions hold as they are, and work
that depends on a point asks first. A number in brackets is a decision's.

### Too little said

1. **What there is to do alone.** Today it is Mario Party 3's Story Mode and duels, and a party against computers. Is
   more wanted, and which first: Mario Party 1's Mini-Game Island, Mario Party 2's Coaster and Stadium
   ([#491](https://github.com/n64hub/mario-party-trinity-recomp/issues/491), on hold for stability), or something of
   Trinity's own? Is it played as in its own game, or rebuilt for all three?
2. **What progress is.** What is earned by playing, what is bought, and is there an end to reach? Stars turn into coins
   and have no use of their own (76).
3. **How long the bank should last.** All it sells but minigames comes to 12,600 coins (82, 88, 89, 99). What should a
   party bring, and how many parties should it take to have it all?
4. **Whose progress it is.** The bank and the opened minigames are one for all save files (76), so everyone who plays on
   one PC shares them. Is that meant, or should progress belong to a save file or a player?
5. **What complete means online.** Which modes, boards and options have to work, and what happens when a player drops
   out or wants back in?
6. **When online counts as tested.** How many people, on which boards, for how long, before it is shown to everyone?
7. **What the game's own half looks like** (92). The mix of the three can be pointed at. The other half has no
   description yet.
8. **The rest of the plan for coins.** clintosfan's proposal for the bank
   ([#512](https://github.com/n64hub/mario-party-trinity-recomp/issues/512)) calls it a foundation for later unlocks.
   What comes after what it sells today belongs on this page.

### Not yet as this page says

9. **Playing alone earns little.** Story Mode and duels put nothing in the bank (76), and costumes aren't worn there
   (82, 84). A story finished as Daisy or Waluigi isn't kept (75).
10. **More to do alone has waited.** Guest minigames in Mario Party 3's other minigame modes are "low priority, maybe
    after launch" (47), written before this page put more weight there.
11. **Boards can't be earned.** They are open from the start (38), and players were told they stay so
    ([#484](https://github.com/n64hub/mario-party-trinity-recomp/issues/484)). To lock one now takes something away. New
    things to earn would not.
12. **Online is hidden and untested.** The launcher shows it only when started with a special setting.
13. **Players can't bring their unlocks online.** Room, costume, Yoshi's colour and special bank are the host's (46, 82,
    89, 99).
14. **Much is new at once.** Item shops, Battle Spaces, the bank and the choice of minigames came within days, and need
    whole boards played with them on ([#546](https://github.com/n64hub/mario-party-trinity-recomp/issues/546)). That
    comes before more is added.
15. **The look is still mostly Mario Party 3's** (92).

### Where views may differ

What each has said so far, as far as it is written down. If it is put wrongly here, correct it.

16. **Costumes, together or each their own.** clintosfan chose one costume for everybody, as in Mario Party 2
    ([#484](https://github.com/n64hub/mario-party-trinity-recomp/issues/484)). amazingalek wants each player to bring
    their own unlocks online. Does one player's costume dress all four, does each wear their own, or is it different
    online?
17. **Extras online, all or the safe ones.** clintosfan would keep a new extra out of online at first, or have it follow
    the host's setting, so that no match falls apart
    ([#520](https://github.com/n64hub/mario-party-trinity-recomp/issues/520)). amazingalek wants online to have
    everything. Is offline first a step on the way, and what ends it?
18. **When something gets a setting.** clintosfan has often asked for one
    ([#176](https://github.com/n64hub/mario-party-trinity-recomp/issues/176),
    [#498](https://github.com/n64hub/mario-party-trinity-recomp/issues/498),
    [#500](https://github.com/n64hub/mario-party-trinity-recomp/pull/500)), and has also said when none is needed
    ([#579](https://github.com/n64hub/mario-party-trinity-recomp/issues/579)). amazingalek would first look for one
    choice that is good for everybody (93). Where is the line?
19. **How much of the Party Extras to take in.** nreezs offers new items, changed boards and quicker play
    ([#488](https://github.com/n64hub/mario-party-trinity-recomp/issues/488)). clintosfan wants them one at a time and
    off at first. Which of them make the game more complete, and which are loose pieces?
20. **New characters, there or earned.** For Mario Party 3's recomp clintosfan wants Toad and others from the ROM on
    squares of their own, off until well tested, and later unlocked through the bank ([its
    #565](https://github.com/n64hub/mario-party-3-recomp/pull/565)). This page has new characters as part of the game,
    "picked, earned or bought". Which is it in Trinity, and does a switch stay?
21. **How far the look may go.** clintosfan wants everything authentically Mario, with no real-world themes
    ([#583](https://github.com/n64hub/mario-party-trinity-recomp/issues/583)). amazingalek wants about half of it to be
    the game's own (92). The two can go together, once it is said what the game's own half may be.
22. **Computers' coins.** clintosfan's proposal banked the human players' coins alone
    ([#512](https://github.com/n64hub/mario-party-trinity-recomp/issues/512)). As built, all four players' go in (76),
    which also decides how fast everything is bought.
23. **Boards to earn.** EmotionalDaisy, who asked for the bank, suggested putting some boards behind it, with a switch
    for those who want everything open ([#484](https://github.com/n64hub/mario-party-trinity-recomp/issues/484)).
    amazingalek chose open boards with the party in mind, and no "unlock all" for minigames (63). What clintosfan thinks
    isn't written down.
24. **drwienerful's view.** drwienerful made [online play for Mario Party
    3](https://github.com/n64hub/mario-party-3-recomp/issues/314), where every PC runs the same game in step. What they
    think of extras and each player's own unlocks in a match isn't written down, and would help most there.
