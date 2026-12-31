# mod-fly-in-old-world

Fork of [mod-fly-in-old-world](https://github.com/trackmastersteve/mod-fly-in-old-world) by trackmastersteve, which lets players fly in Eastern Kingdoms and Kalimdor, the two original continents. This fork drops the tome: riding trainers teach a spell for it, like Cold Weather Flying in Northrend.

<!-- screenshot: A flying mount above Stormwind (docs/mod-fly-in-old-world.png) -->

- Flight needs Homeland Flying (900100) by default, a spell of the Tofu Worldview server that is not in this repo. Set `FlyInOldWorld.RequiredSpell` to 54197 (Cold Weather Flying) or 0 without it.
- A player's own characters need the spell as bots too. Random and addclass playerbots fly without it.
- When only the skill is missing, the error names it, in the old world and in Northrend. The texts are in the addon Tofu UI.
- `tools/gen_areatable.py` writes the server SQL, a revert script, and the client `AreaTable.dbc` from your stock file.
- GM Island also becomes a sanctuary (no PvP) and a rest zone for both factions, and gets sound: a beach's ambience, and Dalaran's music and intro.

## Install

Clone into your AzerothCore source: `git clone https://github.com/Tofu-Worldview-AzerothCore/mod-tofu-fly-in-old-world modules/mod-fly-in-old-world`, re-run CMake, and rebuild. Copy `conf/mod_fly_in_old_world.conf.dist` to `mod_fly_in_old_world.conf`.

Requires the mod-playerbots fork of AzerothCore and a client patch with the `AreaTable.dbc` from `gen_areatable.py --dbc`.

License: MIT. Maintained for [Tofu Worldview](https://github.com/Tofu-Worldview-AzerothCore).
