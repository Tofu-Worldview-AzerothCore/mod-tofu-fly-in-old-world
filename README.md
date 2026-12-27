# mod-fly-in-old-world

Fork of [mod-fly-in-old-world](https://github.com/trackmastersteve/mod-fly-in-old-world) by trackmastersteve, which lets players fly in Eastern Kingdoms and Kalimdor, the two original continents. This fork drops the tome and uses Northrend's rule instead.

<!-- screenshot: A flying mount above Stormwind (docs/mod-fly-in-old-world.png) -->

- Flight needs Cold Weather Flying by default. The spell can be changed or dropped.
- Playerbots fly when their owner may.
- `tools/gen_areatable.py` writes the server SQL, a revert script, and the client `AreaTable.dbc` from your stock file.
- GM Island also becomes a sanctuary (no PvP) and a rest zone for both factions.

## Install

Clone into your AzerothCore source: `git clone https://github.com/Tofu-Worldview-AzerothCore/mod-tofu-fly-in-old-world modules/mod-fly-in-old-world`, re-run CMake, and rebuild. Copy `conf/mod_fly_in_old_world.conf.dist` to `mod_fly_in_old_world.conf`.

Requires the mod-playerbots fork of AzerothCore and a client patch with the `AreaTable.dbc` from `gen_areatable.py --dbc`.

License: MIT. Maintained for [Tofu Worldview](https://github.com/Tofu-Worldview-AzerothCore).
