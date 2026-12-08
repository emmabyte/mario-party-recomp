# Minigames

Every minigame in this recomp, by overlay: how it fills a window wider than 4:3, how far it has been played, and its
issues.

- **Widescreen**, with Aspect Ratio Expand. `tools/ci/check_repo.py` checks it against `patches/widescreen.c`'s
  `overlays_4x3` and `short_scenes` (whose comments give each one's reason in full), so a change to either list
  updates this column in the same commit.
  - *fills*: the 3D reaches the window's edges by showing more of the stage, never stretched, with a backdrop as wide
    as the screen stretched with it.
  - *narrower: N*: the stage's 3D ends short, so it is drawn out to an aspect of N:1, with black past it. A 16:9
    window is 1.78:1 and 21:9 is 2.33:1, so a cap above the window's shows no black.
  - *4:3*: drawn at 4:3 with black at the sides, for the reason given, mostly a 2D picture the size of the screen,
    which a stretch would distort and the 3D stands on.
- **Played**: *played*, someone played it in the recomp, to check a fix; *auto*, only the page's shader recording,
  where computer players play it to its end and nobody looks at the picture; *none*, neither. The work that first
  plays a minigame moves it up.
- **Issues**: this repo's issues that name it, open and closed. A reporter may name it otherwise.

| Minigame | Widescreen | Played | Issues |
|---|---|---|---|
| Memory Match (0x00) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Memory+Match%22) |
| Slot Machine (0x02) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Slot+Machine%22) |
| Buried Treasure (0x03) | 4:3: the dirt is a screen-sized picture the digging edits | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Buried+Treasure%22) |
| Treasure Divers (0x04) | 4:3: the 2D sea picture ends at 4:3 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Treasure+Divers%22) |
| Shell Game (0x05) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Shell+Game%22) |
| Hot Bob-omb (0x07) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Hot+Bob-omb%22) |
| Pipe Maze (0x09) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Pipe+Maze%22) |
| Ghost Guess (0x0A) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Ghost+Guess%22) |
| Musical Mushroom (0x0B) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Musical+Mushroom%22) |
| Pedal Power (0x0C) | narrower: 1.8 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Pedal+Power%22) |
| Crazy Cutter (0x0D) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Crazy+Cutter%22) |
| Face Lift (0x0E) | narrower: 2.6 | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Face+Lift%22) |
| Whack-a-Plant (0x0F) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Whack-a-Plant%22) |
| Bash 'n' Cash (0x10) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bash+%27n%27+Cash%22) |
| Bowl Over (0x11) | narrower: 3.1 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bowl+Over%22) |
| Ground Pound (0x12) | narrower: 2.05 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Ground+Pound%22) |
| Balloon Burst (0x13) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Balloon+Burst%22) |
| Coin Block Blitz (0x14) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Coin+Block+Blitz%22) |
| Coin Block Bash (0x15) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Coin+Block+Bash%22) |
| Skateboard Scamper (0x16) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Skateboard+Scamper%22) |
| Box Mountain Mayhem (0x17) | narrower: 1.85 | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Box+Mountain+Mayhem%22) |
| Platform Peril (0x18) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Platform+Peril%22) |
| Teetering Towers (0x19) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Teetering+Towers%22) |
| Mushroom Mix-up (0x1A) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Mushroom+Mix-up%22) |
| Hammer Drop (0x1B) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Hammer+Drop%22) |
| Grab Bag (0x1C) | narrower: 2.65 | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Grab+Bag%22) |
| Bobsled Run (0x1D) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bobsled+Run%22) |
| Bumper Balls (0x1E) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bumper+Balls%22) |
| Tightrope Treachery (0x1F) | narrower: 1.8 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Tightrope+Treachery%22) |
| Knock Block Tower (0x20) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Knock+Block+Tower%22) |
| Tipsy Tourney (0x21) | 4:3: the views and timer lines; the clouds behind zoomed out to the sides | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Tipsy+Tourney%22) |
| Bombs Away (0x22) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bombs+Away%22) |
| Crane Game (0x23) | narrower: 1.6 | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Crane+Game%22) |
| Coin Shower Flower (0x24) | narrower: 2.15 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Coin+Shower+Flower%22) |
| Slot Car Derby (0x25) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Slot+Car+Derby%22) |
| Mario Bandstand (0x26) | narrower: 1.55 | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Mario+Bandstand%22) |
| Desert Dash (0x27) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Desert+Dash%22) |
| Shy Guy Says (0x28) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Shy+Guy+Says%22) |
| Limbo Dance (0x29) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Limbo+Dance%22) |
| Bombsketball (0x2A) | narrower: 1.7 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bombsketball%22) |
| Cast Aways (0x2B) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Cast+Aways%22) |
| Key-pa-Way (0x2C) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Key-pa-Way%22) |
| Running of the Bulb (0x2D) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Running+of+the+Bulb%22) |
| Hot Rope Jump (0x2E) | fills | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Hot+Rope+Jump%22) |
| Handcar Havoc (0x2F) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Handcar+Havoc%22) |
| Deep Sea Divers (0x30) | 4:3: the 2D sea picture ends at 4:3 | auto | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Deep+Sea+Divers%22) |
| Piranha's Pursuit (0x31) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Piranha%27s+Pursuit%22) |
| Tug o' War (0x32) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Tug+o%27+War%22) |
| Paddle Battle (0x33) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Paddle+Battle%22) |
| Bumper Ball Maze 1-3 (0x34) | fills | played | [search](https://github.com/n64hub/mario-party-recomp/issues?q=is%3Aissue+%22Bumper+Ball+Maze+1-3%22) |

Not minigames: Chance Time (0x01), the title and the boot logos are held at 4:3. Overlays 0x06 and 0x08 are unused.
