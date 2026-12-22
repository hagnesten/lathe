# Sound

Every sound a game plays goes through Lathe's own mixer: `sound_3d` emitters in the scene ([play.md](play.md#sound-in-3d)) and sounds played by game code. A text file in the game, the mixer file, says how they are mixed.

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
voices 256 mixed 64
limiter ceiling -0.3 release 0.08
```

The first line is `lathe mixer 1`. A `#` starts a comment that runs to the end of its line. Each other line is one of these:

| Line | Meaning |
| --- | --- |
| `bus <name> [parent <bus>] [gain <dB>] [mute] [solo]` | A bus. Its parent must be on a line above it; without one it goes to the master. `gain` is in decibels, from -96 (silent) to 24, 0 by default. `mute` silences it; `solo` silences every bus that is not soloed, not above a soloed bus and not below one. `bus master gain -3` sets the master's own gain |
| `send <from> <to> [level <dB>]` | Sends a share of a bus, after its gain, to another bus as well as to its parent, at a level in decibels (0 by default). A bus has at most four sends. A send that would feed a bus back into itself, through parents or other sends, is refused |
| `voices <count> [mixed <count>]` | How many sounds may play at once (256) and how many of them are mixed (64); the rest are tracked silently and come back where they would be when they are among the loudest again |
| `limiter [ceiling <dB>] [release <seconds>]` | The master limiter: the level it never lets the output pass (0 dB) and how fast it lets go (0.08 s) |
| `effect <bus> <kind> [name <word>] [off] [<setting> <value>]... [key <bus>]` | An effect on a bus, run on everything that reaches the bus before its gain. A bus has at most four, run in the order of their lines. Settings left out keep the values below. `name` tells two effects of one kind on a bus apart; it is the kind by default. `off` keeps it in the file without running it. `key` is for a compressor: it listens to another bus and turns this one down when that one is loud (ducking). The key hears the other bus after its own effects and gain, and cannot be a bus that hears this one |

Bus names are words: letters, digits and `_`, starting with a letter. A mixer holds up to 64 buses with the master. A file with a mistake is refused with the line it is on, for example `the mixer file game.mixer line 4: there is no bus named effcts above this line; a parent comes first`. Starting to play reports it after the play message; the game then plays with the master bus alone.

### Effects

```
bus music gain -4
bus voice
bus world
bus room
send world room level -10
effect music low_shelf frequency 120 gain 3
effect music compressor threshold -30 ratio 6 attack 5 release 300 key voice
effect world high_pass frequency 60
effect room reverb size 0.7 damping 0.4
effect voice delay time 180 feedback 0.25 mix 0.15
```

Here dialogue on `voice` ducks the music, the world sends a share of itself to a reverb on `room`, and the voice gets a short slap echo.

| Kind | Settings (range, default) | What it does |
| --- | --- | --- |
| `low_pass` | `frequency` (10 to 22000 Hz, 1000), `q` (0.1 to 20, 0.7071) | Lets through what is below the frequency, falling 12 dB an octave above it; a `q` of 0.7071 is 3 dB down at the frequency, higher rings there |
| `high_pass` | `frequency` (200), `q` (0.7071) | The same, for what is above |
| `band_pass` | `frequency` (1000), `q` (1) | Keeps a band around the frequency at full level; a higher `q` is a narrower band |
| `peak` | `frequency` (1000), `q` (1), `gain` (-24 to 24 dB, 0) | Lifts or cuts a band around the frequency by `gain` |
| `low_shelf`, `high_shelf` | `frequency` (200 or 4000), `q` (0.7071), `gain` (0) | Lifts or cuts everything below or above the frequency by `gain`, half of it at the frequency |
| `compressor` | `threshold` (-60 to 0 dB, -18), `ratio` (1 to 30, 4), `attack` (0.1 to 500 ms, 10), `release` (5 to 5000 ms, 150), `knee` (0 to 24 dB, 6), `makeup` (0 to 24 dB, 0) | Turns the bus down when it, or its `key` bus, passes the threshold: by `ratio` to 1 above it, easing in over the `knee` around it. `attack` and `release` are the times it takes to make 63 percent of a change. All channels are turned down together |
| `reverb` | `size` (0 to 1, 0.5), `damping` (0 to 1, 0.5), `mix` (0 to 1, 1), `predelay` (0 to 250 ms, 0) | A room. `size` sets how long it rings, from 0.25 seconds to 6 seconds to die away by 60 dB, and how far apart its echoes are; `damping` makes the highs die sooner; `mix` is the share of reverb against the dry sound, so 1 suits a bus fed by sends; `predelay` waits before the room answers |
| `delay` | `time` (1 to 2000 ms, 250), `feedback` (0 to 0.95, 0.35), `mix` (0 to 1, 0.3) | Repeats the sound after `time`, each repeat `feedback` times the last; a new time fades in over a few milliseconds, without a click or a change of pitch |

Every filter is a second-order filter worked out from its settings; the reverb is eight delay lines of prime lengths fed back through an orthogonal mix, each line losing just enough on every pass to die away by 60 dB in the time its size gives. The same input gives the same samples on every system. A bus whose sounds have ended keeps its effects ringing until nothing is left of them, and then stops working on them until the next sound.

### Moods

A mood is a second mix kept in the same file: the bus gains and effect settings that differ when the game is paused, underwater or in a fight.

```
mood underwater over 1.5
mood underwater gain music -9
mood underwater effect world low_pass on frequency 500
```

| Line | Meaning |
| --- | --- |
| `mood <name> [over <seconds>]` | Names a mood and how long the mix takes to move into it or back out, 0.5 seconds by default and at most 60 |
| `mood <name> gain <bus> <dB>` | The bus's gain in that mood |
| `mood <name> effect <bus> <effect> [on] [off] [<setting> <value>]...` | Settings of an effect already on the bus, by the effect's name, and whether it runs |

`out.mood ( "underwater" )` moves there, gliding every value at once; `out.mood ( nullptr )` moves back. One mood is on at a time, and what it does not name stays as the file has it. Changed again halfway, the mix goes on from where it is.

### Changing it while the game plays

While the game plays, Lathe looks at the mixer file twice a second. When it changes, the new buses, gains, mutes, solos, sends and effect settings glide in over a few milliseconds and every playing sound carries on: a bus keeps its place by name, a new bus opens, and a removed bus closes and its sounds move to the master. An effect of the same kind and name keeps running with its new settings, wherever it moved on its bus, so a reverb's tail is not cut; a new one fades in. A broken file is not taken; the mixer keeps the last good one and says what is wrong. `voices` and `limiter` take effect the next time the game starts.

## Playing on a bus

A `sound_3d` names its bus in its `bus` field. Empty, or a name the mixer file does not have, is the master bus; changing it moves the playing sound to the new bus without starting it over.

## Music

`music` plays a WAV or Ogg Vorbis file over and over, by its path in the game's folder: `out.music ( "music/calm.ogg", 2.0f, "music" )`. Music is read from its file as it plays and never held whole in memory: a track keeps about a second and a half ready, filled by a thread of its own, so it plays on while a level loads. A WAV file with loop points repeats between them; any other repeats from its start, without a gap.

When other music is playing, the two crossfade over `seconds` at even power, so the loudness does not dip in the middle. Asking for the music that is already playing leaves it running and only sets its volume and bus. `music_end` fades out what is playing.

## Game code

The `sounds` parameter of a frame system plays sounds and sets buses:

```
void game::menu_music ( lathe::sounds out, lathe::query < const menu& > menus ) {

	for ( auto [ one ] : menus )
		out.bus_gain ( "music", one.open ? -18.0f : 0.0f, 0.5f );

}
```

| Call | Does |
| --- | --- |
| `play ( name, volume, pitch )` | Plays `sounds/<name>.wav`, or the file itself when the name has an extension, on the master bus |
| `play_on ( bus, name, volume, pitch )` | The same, on a bus |
| `music ( file, seconds, bus, volume )` | Plays a file as [music](#music), crossfading from the music that was playing |
| `mood ( name, seconds )` | Moves the mix into a [mood](#moods), or with no name back out of it, over `seconds`, or over the mood's own time when left out |
| `music_end ( seconds )` | Fades the music out |
| `bus_gain ( bus, decibels, seconds )` | Sets a bus's gain, gliding over `seconds` (0 is at once, at most 60) |
| `bus_mute ( bus, mute )` | Mutes a bus or lets it be heard |
| `effect ( bus, effect, setting, value, seconds )` | Sets one setting of an effect by its name on the bus, gliding there over `seconds`: `out.effect ( "world", "low_pass", "frequency", 400.0f, 0.3f )` muffles the world. A value past the setting's range is held to it |
| `effect_enable ( bus, effect, enabled, seconds )` | Fades an effect in or out over `seconds`, a few milliseconds at least. One that has faded out costs nothing and starts fresh when it comes back |

A gain, mute or effect setting set from game code holds until the mixer file or a mood changes that same value. Sound is output only: none of these feed back into tick state, so replays and rollback never depend on them.