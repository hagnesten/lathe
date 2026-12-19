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
| `smooth` | on | Draw between the last two ticks ([below](#drawing-between-ticks)) |

Change them on the Project page of the Settings view (`settings_show page=project`; the picture above is `lathe --editor --project <file> --act "settings_show page=project" --shot docs/media/settings-project.png --size 1920x1080`), or with `project_set field=tick_rate value=128` from the console, `lathe do` or MCP. They are kept in the project file as one line, written only when something differs from the defaults:

```
simulation rate 128 catch_up 5 speed 1.0 smooth 1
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

## Drawing between ticks

Frames rarely line up with ticks: at 20 ticks a second on a 144 Hz screen, seven frames show each tick. With `smooth` on, which is the default, the engine keeps where every entity with a `position` was at the start of the newest tick, and each frame draws it part of the way from there to where it is now, by how far the clock has got toward the next tick. Motion looks as smooth as the screen allows at any tick rate, at the cost of showing the world up to one tick late.

Only drawing is blended. Tick systems, physics, collisions and game code always see the world exactly as the last tick left it, so the simulation is the same whether smoothing is on or off. Position, turn and size are blended; a turn takes the shorter way round. An entity made since the tick before is drawn where it is. While the game is paused, stepped or rewound, or while a test feeds the window, every frame shows the newest tick exactly.

Game code that draws for itself reads how far between ticks the frame is from the `view` resource: `blend` goes from 0, the tick before, to 1, the newest tick. The engine's own drawing of shapes, sprites, tile maps, solids, models, particles, cameras and lights already uses it.

The tests `smoothing_mixes_place_turn_and_size`, `smoothing_draws_between_the_last_two_ticks` and `smoothing_play_keeps_the_tick_before` cover the blending, new entities, reused slots and play keeping the tick before.

## Sub-tick input

A tick sees more than the state of the buttons at its start. The editor's window and the shipped runner stamp every key, mouse button and mouse movement with the time the system reported it, and each tick takes the changes inside its own stretch of wall-clock time, from its start to the start of the next one. Ticks that run several to a frame to catch up still get the changes that belong to each; a change that arrives after its tick already ran goes to the next tick at its start.

Each change of a key or mouse button bound to a button action becomes an event in the tick's `input`:

| Field | Meaning |
| --- | --- |
| `event_count` | how many of the eight `events` are used, in the order they happened |
| `events [ i ].action` | the action's bit, as in `buttons` |
| `events [ i ].down` | 1 for a press, 0 for a release |
| `events [ i ].fraction` | how far through the tick it happened, from 0 to 1 |
| `events [ i ].look` | the raw mouse movement from the tick's start to that moment |

`buttons` and `pressed` still say what is held and what went down during the tick, so code that does not care about the moment works as before. A shooter fires at the moment the button went down rather than at the tick: `rays.cast_3d_seen_by ( shooter, eye, aim, range, found, layers, ignore, events [ i ].fraction )` on a server rewinds the other players to where the shooter saw them at that fraction of the tick, blending the two kept ticks around it (see [networking.md](networking.md#lag-compensation)).

The events are part of the input, so rewinding in the editor and replay files keep them, and a replay plays them back at the same fractions. Clients send them with their commands; fractions travel to a 65536th of a tick.

The tests `subtick_events_land_in_their_ticks`, `play_ticks_fill_sub_tick_events`, `replays_keep_sub_tick_events`, `input_commands_carry_sub_tick_events` and `lag_compensation_rewinds_to_the_fraction` cover them.

## Systems at their own rate

Every system, the engine's and the game's, can run every tick, once every few ticks, or not at all. A strategy game might plan its units' routes every 10 ticks while physics runs every tick; a game that does its own movement can turn the engine's physics off and write its own.

The Project page of the Settings view lists every system the game will run, the engine's (`lathe_handover`, `lathe_physics`, `lathe_flatten`, `lathe_navigation`, `lathe_animate`, `lathe_draw_shapes`, `lathe_draw_meshes`, `lathe_hear`) and the game code's, each with the phase it runs in, how many ticks apart it runs, and whether it is on. The same is one action:

| Do | Action |
| --- | --- |
| Run navigation once every 6 ticks | `system_set name=lathe_navigation every=6` |
| Spread two slow systems over different ticks | `system_set name=game::plan every=4 offset=2` |
| Turn the engine's physics off | `system_set name=lathe_physics on=off` |
| Back to every tick | `system_set name=lathe_navigation` |

A system set to run every n ticks runs on the ticks whose number, less its offset, divides by n: every 3 runs on ticks 3, 6 and 9, and with an offset of 1 on ticks 1, 4 and 7. Systems in the frame and draw phases run every frame whatever their rate, and only off stops them. A system that does not run on a tick keeps its place in the order, so the others still run before and after it as they declare.

The rules are kept in the project file, one line each, and copied into shipped games:

```
system "lathe_navigation" every 6
system "lathe_physics" off
```

They apply from the next Play, and at once to a game that is playing. A rule for a system the game does not have does nothing, so rules survive renaming code until the name comes back. Systems that run less often see the `tick` resource's `step` as usual, so a system that runs every 6 ticks and wants real time multiplies by `now.step * 6`.

The tests `timing_systems_run_at_their_own_rate`, `timing_system_rules_are_kept_and_applied` and `timing_system_set_writes_the_project` cover the rule, offsets, drawing, turning off, the project file, play applying the rules and the action.