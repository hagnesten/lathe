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