# Sound

Every sound a game plays goes through Lathe's own mixer: `sound_3d` emitters in the scene ([play.md](play.md#sound-in-3d)) and cues from game code. A text file in the game, the mixer file, says how they are mixed.

## The mixer file

The project names it with `mixer`, a path from the project's folder, like its scene and action file:

```
lathe project 1
name "Ember"
scene "first.scene"
module "../module"
mixer "game.mixer"
```

Set it in the Settings view (Mixer, with a Browse button) or with `project_set field=mixer value="game.mixer"`. A shipped game carries it beside its `.game` file. With no mixer file every sound plays on the master bus.

```
lathe mixer 1
# buses in a tree, under the master
bus music gain -6
bus effects
bus steps parent effects gain -3
bus ui
bus reverb
send effects reverb level -12
voices 256 real 64
limiter ceiling -0.3 release 0.08
```

The first line is `lathe mixer 1`. A `#` starts a comment that runs to the end of its line. Each other line is one of these:

| Line | Meaning |
| --- | --- |
| `bus <name> [parent <bus>] [gain <dB>] [mute] [solo]` | A bus. Its parent must be on a line above it; without one it goes to the master. `gain` is in decibels, from -96 (silent) to 24, 0 by default. `mute` silences it; `solo` silences every bus that is not soloed, not above a soloed bus and not below one. `bus master gain -3` sets the master's own gain |
| `send <from> <to> [level <dB>]` | Sends a share of a bus, after its gain, to another bus as well as to its parent, at a level in decibels (0 by default). A bus has at most four sends. A send that would feed a bus back into itself, through parents or other sends, is refused |
| `voices <count> [real <count>]` | How many sounds may play at once (256) and how many of them are mixed (64); the rest are tracked silently and come back where they would be when they are among the loudest again |
| `limiter [ceiling <dB>] [release <seconds>]` | The master limiter: the level it never lets the output pass (0 dB) and how fast it lets go (0.08 s) |

Bus names are words: letters, digits and `_`, starting with a letter. A mixer holds up to 64 buses with the master. A file with a mistake is refused with the line it is on, for example `the mixer file game.mixer line 4: there is no bus named effcts above this line; a parent comes first`. Starting to play reports it after the play message; the game then plays with the master bus alone.

### Changing it while the game plays

While the game plays, Lathe looks at the mixer file twice a second. When it changes, the new buses, gains, mutes, solos and sends glide in over a few milliseconds and every playing sound carries on: a bus keeps its place by name, a new bus opens, and a removed bus closes and its sounds move to the master. A broken file is not taken; the mixer keeps the last good one and says what is wrong. `voices` and `limiter` take effect the next time the game starts.

## Playing on a bus

A `sound_3d` names its bus in its `bus` field. Empty, or a name the mixer file does not have, is the master bus; changing it moves the playing sound to the new bus without starting it over.

## Game code

The `sounds` parameter of a frame system plays cues and sets buses:

```
void game::menu_music ( lathe::sounds out, lathe::query < const menu& > menus ) {

	for ( auto [ one ] : menus )
		out.bus_gain ( "music", one.open ? -18.0f : 0.0f, 0.5f );

}
```

| Call | Does |
| --- | --- |
| `play ( cue, volume, pitch )` | Plays `sounds/<cue>.wav`, or the file itself when the cue has an extension, on the master bus |
| `play_on ( bus, cue, volume, pitch )` | The same, on a bus |
| `bus_gain ( bus, decibels, seconds )` | Sets a bus's gain, gliding over `seconds` (0 is at once, at most 60) |
| `bus_mute ( bus, mute )` | Mutes a bus or lets it be heard |

A gain or mute set from game code holds until the mixer file changes that same bus. Sound is output only: none of these feed back into tick state, so replays and rollback never depend on them.