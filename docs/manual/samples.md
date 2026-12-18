# Sample games

`samples` holds the games that prove each stage. They are built into `lathe.exe` for now and start with `lathe --play <name>`; from stage 2 they are game modules.

## Ember

![Ember mid-run, level 6 with a five-spark combo](../media/ember.png)

The stage 1 game, written directly against the engine before the world exists: a window and surface, the canvas (shapes and Lathe Pixel text), the mixer with sounds made by code, keyboard and gamepad input with rumble, and a fixed 60 Hz tick.

You are an ember in a dark arena. Heat drains all the time; sparks give it back. Taking sparks quickly builds a combo up to five times the points. Every eighth spark raises the level, which brings two more cold drifters, makes them faster and drains heat faster. Touching a drifter costs heat and knocks the ember away, with a moment of safety after. A dash throws the ember forward, passes through drifters and costs a little heat. The run ends when the heat runs out.

| Key | Gamepad | Does |
| --- | --- | --- |
| WASD or arrows | Left stick or d-pad | Move |
| Space, Shift or J | A, either shoulder or the right trigger | Dash |
| Esc, P or Pause | Start | Pause; Esc on the title screen quits |
| Enter or Space | A or Start | Start, go on, play again |
| Q | B | Leave a paused run for the title |
| Esc | B | From the end of a run, back to the title |
| F11 | | Full screen |

Any XInput pad works, plugged in before or during play. The stick has a round dead zone of 0.22 and is scaled to full speed past it; the pad rumbles briefly when a drifter hits, softly on a new level, and longer when the ember goes out.

```
lathe --play ember
lathe --play ember --seed 42 --record run.rep
lathe --play ember --replay run.rep
lathe --play ember --pilot
lathe --play ember --shot ember.png --size 1920x1080 --ticks 2400
```

`--record` writes the run's replay when it ends or is left; `--replay` plays one back and says whether it ends in the recorded state. `--pilot` lets the autopilot play, which is also what plays behind the title screen. `--shot` draws a frame of play (or the title with `--title`) without a window, on the GPU or with `--reference` on the processor. `--frames N` runs that many frames in a window kept behind the others with the autopilot playing and no sound, and prints the frame time; it is the smoke test. `--quiet` turns the sound off.

### How it is built

| Folder | Holds |
| --- | --- |
| `samples/ember/arena` | The rules: the state as plain data with fixed arrays, `arena_step ( state, input )` once a tick, `arena_hash` over every field, `arena_sane` for the fuzz test |
| `samples/ember/pilot` | The autopilot: steers to the nearest safe spark, away from drifters it would meet in ten ticks and away from the walls, and dashes through a drifter about to hit |
| `samples/ember/replay` | Replays: the seed, three bytes a tick (two stick axes and the buttons) and the final hash |
| `samples/ember/sounds` | The sounds, made at start: plucked tones from a rotating phasor with harmonics, a falling sine and filtered noise for the hit, swept noise for the dash, note runs for the level and the end, and an eight-second hum with whole cycles so its loop has no seam. Events from each tick pick the sound, the combo picks the pitch and the ember's place picks the pan |
| `samples/ember/paint` | Drawing the arena, the ember, sparks, drifters and motes with shapes (radial gradients for the glows), interpolated between the last two ticks, and the heat bar, score and level in Lathe Pixel at whole multiples of 8 pixels |
| `samples/ember/game` | The screens (title, play, paused, over), keys and pads, the tick loop, sound, rumble, replays and the offscreen shot |

The rules use only float adds, multiplies, divides and square roots, Lathe's own random streams (`stock::random_state`) and a fixed tick, so a run is the same on every build: the self-test records a whole autopilot run and checks its final hash against a constant, in debug and release.

Input is one `arena_input` a tick. The dash button acts when it goes down, so a held button dashes once, and the button that started the run cannot dash until it has been let go.

### Tests

`ember_arena_is_deterministic`, `ember_rules_hold`, `ember_random_input_keeps_the_arena_sane`, `ember_replay_round_trips`, `ember_replay_refuses_damaged_files`, `ember_sounds_are_made_by_code`, `ember_events_play_through_the_mixer`, `ember_pads_steer_dash_and_pick`, `ember_draws_on_the_reference`.

## Ember as modules

The same game written again as game code: plain components and resources, systems in phases, drawing through the SDK, built by clang into a module and changed while it runs. It needs clang and lld ([build.md](build.md)).

```
lathe --play ember --modules
lathe --play ember --modules --seed 5 --record run.tape
lathe --play ember --modules --replay run.tape
lathe --play ember --modules --pilot
```

While it runs, save any file in `samples/ember/module` and the change is built in the background and swapped in at the next tick: every spark, drifter and mote stays where it is, along with the heat, the score and the level ([live.md](live.md)). A change that does not build prints clang's messages and the old code keeps running; a change whose first tick makes a number that is not finite is rolled back. Esc pauses, Q leaves from the pause, F11 is full screen. A recording stops at a code change, since a replay plays one version of the code.

`--replay` plays a recording without a window and checks every tick's world hash against the one recorded; it prints `the replay matches its recording` or the first tick that differs.

| Folder | Holds |
| --- | --- |
| `samples/ember/module/parts` | The components (`body`, the `player` tag, `spark`, `drifter`, `mote`), the `arena_state` resource with the random stream, the `pilot_state` frame resource and the `happened` event |
| `samples/ember/module/rules` | The tick systems: `rules_begin` starts or restarts a run and remembers last positions, `rules_steer` moves and dashes, `rules_take` takes sparks, `rules_meet` meets drifters, `rules_settle` ends the run, `rules_drift` and `rules_age` move drifters and age sparks, `rules_refill` places new ones and `rules_fade` moves and ends motes. Spawning goes through deferred commands |
| `samples/ember/module/chance` | A PCG random stream kept in the `arena_state` resource, so it is part of the world and of every replay |
| `samples/ember/module/noises` | An after-tick system that turns `happened` events into sound cues |
| `samples/ember/module/pilot` | The autopilot as an input-phase system that writes the `input` resource |
| `samples/ember/module/look` | The draw system: the arena, sparks, drifters, motes and the ember interpolated with the `view` resource's blend, the heat bar, score, level and the end of a run |
| `samples/ember/live` | The engine side: building and loading the module, keys and pads into the `input` resource through the action file `ember.actions` ([input.md](input.md)), the canvas and the sound bank behind the module's output, the watcher, swapping and settling, recording and replaying |
| `samples/ember/project` | Ember's project file and its empty scene: `lathe --editor --project samples/ember/project/ember.project` opens it in the editor, and `lathe ship --project samples/ember/project/ember.project` ships it ([ship.md](ship.md)). A shipped Ember is silent for now, since its sounds are made by the engine side above |

The module's files include each other from the module folder (`parts/parts.h`) and see only `lathe.h`. They are not part of `lathe.exe`.

### Tests

`ember_modules_replay_identically` builds the module, lets the autopilot play 1,800 ticks while recording, replays the recording in a second world with every tick's hash the same, and plays the same seed again without the recording to the same final world. `ember_modules_change_while_running` changes a rule in a copy of the module after 300 ticks, rebuilds only that file, swaps it in with every entity, the score and the tick kept, and checks that the next spark scores by the new rule.