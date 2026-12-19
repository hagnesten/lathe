# Simulation

A game's systems run on a fixed tick: each tick advances the world by the same step, so the same inputs give the same world, bit for bit, on Windows and Linux, in Debug and Release. That is what makes snapshots, rewind, replays and networked play exact. How fast the ticks come is the project's choice.

## Tick rate

![The Project page of the Settings view: name, scene, code, controls, window size and compiler, then the tick rate, catch-up and speed](../media/settings-project.png)

The tick rate is how many ticks run each second, from 1 to 1000; 60 by default. A slow strategy game can tick 10 or 20 times a second and spend the saved time on more units; a competitive shooter ticks 64 or 128 times a second so movement and hits are finer.

| Setting | Default | Meaning |
| --- | --- | --- |
| `tick_rate` | 60 | Ticks a second. Each tick's step is 1 / rate seconds |
| `catch_up` | 5 | The most ticks one frame runs when frames come late, from 1 to 120. Past that the game slows down instead of freezing to catch up |
| `speed` | 1 | How fast play runs against the clock, from 0.01 to 100. 0.5 is half speed. The step stays the same, so slow motion plays the same game, tick for tick |

Change them on the Project page of the Settings view (`settings_show page=project`; the picture above is `lathe --editor --project <file> --act "settings_show page=project" --shot docs/media/settings-project.png --size 1920x1080`), or with `project_set field=tick_rate value=128` from the console, `lathe do` or MCP. They are kept in the project file as one line, written only when something differs from the defaults:

```
simulation rate 128 catch_up 5 speed 1.0
```

The editor uses them from the next Play, and `lathe ship` copies them into the shipped game's `.game` file, so a shipped game runs at the rate it was made at.

## Reading the rate in game code

The `tick` resource holds the step in seconds, the tick number and the rate:

```cpp
[[lathe::system ( tick )]]
void fall ( lathe::query < lathe::position&, const falling& > things, const lathe::tick& now ) {

	for ( auto [ at, how ] : things )
		at.value.y -= how.speed * now.step;

}
```

Systems that multiply by `now.step` keep real time at any rate. The engine's own systems (physics, animation, navigation, particles) all do. Physics also has its own solver substeps inside each tick, set in the physics settings resource ([physics.md](physics.md)).

The test `timing_play_runs_at_the_project_rate` drops a ball for one second at 30 and at 120 ticks a second and checks that it falls about 4.9 meters either way.