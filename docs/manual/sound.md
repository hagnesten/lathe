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
| `bus <name> [parent <bus>] [gain <dB>] [mute] [solo] [heard <count>]` | A bus. Its parent must be on a line above it; without one it goes to the master. `gain` is in decibels, from -96 (silent) to 24, 0 by default. `mute` silences it; `solo` silences every bus that is not soloed, not above a soloed bus and not below one. `heard` is how many voices the bus plays at once, counting those of the buses under it: past that, the highest priority is heard, then the loudest, then the newest, and the rest go on silently until there is room, so `bus steps heard 4` keeps a crowd from drowning everything in footsteps. `bus master gain -3` sets the master's own gain |
| `send <from> <to> [level <dB>]` | Sends a share of a bus, after its gain, to another bus as well as to its parent, at a level in decibels (0 by default). A bus has at most four sends. A send that would feed a bus back into itself, through parents or other sends, is refused |
| `voices <count> [mixed <count>]` | How many sounds may play at once (256) and how many of them are mixed (64); the rest are tracked silently and come back where they would be when they are among the loudest again |
| `limiter [ceiling <dB>] [release <seconds>]` | The master limiter: the level it never lets the output pass (0 dB) and how fast it lets go (0.08 s) |
| `output [speakers <layout>] [stays]` | The [speakers](#speakers-and-devices) the game is mixed for, and whether its sound stays on the device it started on |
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
| `chorus` | `rate` (0.05 to 10 Hz, 0.8), `depth` (0 to 20 ms, 3), `delay` (1 to 50 ms, 12), `feedback` (0 to 0.9, 0), `mix` (0 to 1, 0.5) | Adds a copy whose lateness swings by `depth` around `delay`, `rate` times a second, a quarter turn apart on neighboring channels. A `delay` of a few milliseconds with `feedback` gives a sweeping, hollow sound |
| `distortion` | `drive` (0 to 48 dB, 12), `tone` (200 to 20000 Hz, 8000), `level` (-24 to 24 dB, -6), `mix` (0 to 1, 1) | Turns the sound up by `drive` into a curve that never passes 1, then takes off what is above `tone` and sets the `level`. The curve is averaged between samples, which keeps most of the false low tones out |
| `pitch` | `semitones` (-24 to 24, 0) | Moves the pitch and leaves the speed. It works on blocks of 2048 samples at 48000 Hz, so what passes through is 43 ms late, and sharp attacks soften |
| `room` | `low`, `middle`, `high` (0.05 to 20 s, 1, 0.8 and 0.5), `span` (1 to 20 m, 8), `level` (-60 to 12 dB, -6) | An echo that rings for a time of its own at 250 Hz, 1500 Hz and 8 kHz. `span` is how far sound runs between walls: small for a closet, large for a hall. Only the echo comes out, `level` over what goes in, so put it on a bus of its own and send to it. [Rooms that echo](play.md#rooms-that-echo) sets one by the scene |
| `convolution` | `file` (a sound in quotes), `mix` (0 to 1, 1), `level` (-60 to 24 dB, 0), `predelay` (0 to 250 ms, 0) | Plays the bus through a recording of a real place, such as `file "sounds/hall.wav"`: a clap, a balloon or a deconvolved sweep recorded there. The echo is exact and not late, for recordings of up to 20 seconds at any rate; one channel serves every speaker, more channels are one per speaker. However loud the recording is, the echo at 0 dB has the energy of what goes in. Without a file the sound passes as it is |
| `block` | `code` (the block's name), then its own settings | Runs a [sound block](#sound-blocks) of the game's code: `effect low block code dim amount 0.25`. A setting left out has the value the code gives it, and one past its range is held to it. Without that block in the code the sound passes as it is |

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

### Drives

A drive makes a gain or an effect's setting follow something: a value the game sets, how loud a bus is, or time.

```
drive world low_pass frequency value depth at 0 18000 at 10 400 over 0.3
drive music gain level speech at -50 0 at -20 -9
drive wind gain every 6 at 0 -8 at 0.4 0 at 1 -8
```

| Part | Meaning |
| --- | --- |
| `drive <bus> gain`, `drive <bus> <effect> <setting>` | What is driven. Each can have one drive, and a mixer at most 64 |
| `value <name>` | Follows the value game code gives `out.value ( "depth", 4.0f )`, which is 0 until it is set |
| `level <bus>` | Follows how loud a bus is, in decibels |
| `every <seconds>` | Follows time, going from 0 to 1 and starting again every so many seconds, from 0.05 to 3600 |
| `at <place> <setting>` | The setting at a place of what it follows, 2 to 16 of them in order. Between two points the setting goes in a straight line, frequencies by octaves; outside them it stays at the end |
| `over <seconds>` | How long the setting glides to where the drive puts it, 0.05 by default and at most 60 |

A drive sets its gain or setting when what it follows moves, and wins over a mood or game code that sets the same one. Drives are worked out once a frame.

### Speakers and devices

A game is mixed for the speakers of the device it starts on. `output speakers "7.1.4"` mixes it for a layout of its own instead:

| Layout | Channels, in order |
| --- | --- |
| `"mono"` | One |
| `"stereo"` | Left, right |
| `"headphones"` | Left, right, [as two ears hear them](#headphones) |
| `"quad"` | Front left and right, back left and right |
| `"5.1"` | Front left and right, center, low, back left and right |
| `"7.1"` | Those of 5.1, side left and right |
| `"7.1.4"` | Those of 7.1, top front left and right, top back left and right |

The scene stays the same for all of them. A `sound_3d`, a sound played with `play_at` and the chance sounds of an ambience come from their direction: between the two nearest speakers around the listener, and with 7.1.4 more and more from the top ones as they rise, until straight up is all four. The power is the same from every direction. A sound where the listener stands is in all speakers alike. Sounds without a place, and music, play from the front left and right; a file with 5.1 or 7.1 channels plays from the speakers they are for, which is the only thing Lathe puts on the low channel.

When the device has other speakers than the mix, the mix is folded onto them: a speaker the device does not have is shared by its neighbors, back, side and top channels are 3 dB down in stereo, and a limiter keeps the sum under the mixer's ceiling. When its sample rate differs from the mix, the mix is resampled.

When another device becomes the system's output, because a headset was plugged in or the player picked one, the sound moves there within a frame and every sound goes on where it was. With `stays` it keeps to the device it started on. Either way it leaves a device that is unplugged, and with no device left the game goes on silently and looks for one every second.

### Headphones

On headphones left and right alone put a sound inside the head. `output speakers "headphones"`, or `out.headphones ( true )` from a game's options, plays every sound with a place the way it would reach two ears instead: later and duller in the ear turned away, by up to 0.65 ms and 11 dB at the top, brighter in the ear turned to it, and with the short echoes of the outer ear that tell ahead from behind and above. The model is a round head 17.5 cm across, computed from the direction, so there are no measured recordings to ship. Low tones keep their level, so the mix stays as loud, and sounds without a place and music are left as they are. It works on a mix with two channels.

### Changing it while the game plays

While the game plays, Lathe looks at the mixer file twice a second. When it changes, the new buses, gains, mutes, solos, sends and effect settings glide in over a few milliseconds and every playing sound carries on: a bus keeps its place by name, a new bus opens, and a removed bus closes and its sounds move to the master. An effect of the same kind and name keeps running with its new settings, wherever it moved on its bus, so a reverb's tail is not cut; a new one fades in. A broken file is not taken; the mixer keeps the last good one and says what is wrong. `voices`, `limiter` and `speakers` take effect the next time the game starts.

## The Mixer view

![The Mixer view of a paused game: a strip for each bus with its effects, sends, fader and level meter, and on the right the limits of the whole mixer, its loudness and the sounds that play](../media/mixer.png)

Window, Mixer (`view_show view=mixer`) edits the mixer file, with the game playing or not. A project without a mixer gets a Create mixer button. Each bus is a strip, the master first:

| Part of a strip | Does |
| --- | --- |
| Name, and the bus it plays into | Type a new name, which is changed wherever the file uses it, or pick another parent. The bin removes the bus; the buses that played into it play into its parent |
| Effects | The box turns an effect on or off, a click on its name shows its settings on the right, and Add effect puts one at the end |
| Sends | Each with its level in decibels. Add send lists only the buses it can go to without feeding back |
| Fader and meter | Drag the fader; a double click puts it at 0 dB. The meter shows the loudest sample since the last frame, falling at 24 dB a second while the game runs and holding while it is paused, and is red above 0 dB |
| At once | How many voices the bus plays at once; 0 or All is no limit |
| Level, M and S | The fader's level as a number, typed or dragged; mute; solo |

The strips stay side by side and narrow a little to fit. When there are more than fit, the wheel moves them sideways; in a view too short for a whole strip the wheel goes up and down instead, and Shift with the wheel goes sideways.

The pane on the right holds the picked effect's settings, or the voices, limiter and output of the whole mixer when no effect is picked. A fader or a number is heard while it is dragged, and letting go writes the file as one undo step. Undo and redo of mixer steps work while the game plays.

Mood picks one of the file's [moods](#moods). While one is picked, its name and time are in the pane, levels, effect settings and effect switches are set in that mood alone, the arrow beside a level takes that level out of the mood again, and a playing game glides into it. While the game plays, the bar counts the voices heard and silent and says how far the limiter turns the sound down, and the pane lists the loudness of the whole mix and every playing sound with its level, dimmed when it plays on unheard. The [profiler](profiler.md#the-profiler-view) keeps the voices and levels of every frame.

With no effect or mood picked, the pane also lists the mixer's [drives](#drives). Add drive picks a gain or a setting that nothing drives yet and gives it two points that leave it where it is; a click on a drive shows what it follows, how long it glides and its points.

Flow and Log, beside Strips in the bar, look at the same mixer in two other ways. Flow draws every bus as a box on the way to the master, with a thick line into the bus it plays into and a thin one for each send. A box shows the bus's level, effects, how many voices play on it and its meter, and a click picks the bus. Log lists what the sound did since play started, the newest on top: each sound that started or ended and how long it lasted, those that went unheard because louder ones took the room and when they were heard again, what the game's code asked for, and what went wrong. Something asked for on every frame is one line with its count. Search keeps the lines with the words in them, and the last 1024 stay after the game stops.

![The Flow page: steps plays into world, and music, world, voice and room into the master, with thin lines from steps and voice to room](../media/flow.png)

The view writes the file whole, so it does not keep `#` comments.

| Action | Does |
| --- | --- |
| `mixer_create [path=main.mixer]` | Makes a mixer file with only the master bus and names it in the project |
| `mixer_bus_add name=... [parent=...]`, `mixer_bus_remove bus=...` | Adds or removes a bus |
| `mixer_bus_set bus=... [name=...] [parent=...] [gain=...] [mute=...] [solo=...] [heard=...] [mood=...]` | Changes what it is given; with `mood`, the gain is set in that mood |
| `mixer_send_set bus=... to=... [level=0]`, `mixer_send_remove bus=... to=...` | Adds a send, sets its level, or removes it |
| `mixer_effect_add bus=... kind=... [name=...]`, `mixer_effect_remove bus=... effect=...`, `mixer_effect_move bus=... effect=... place=0` | Adds, removes or reorders effects |
| `mixer_effect_set bus=... effect=... [setting=... value=...] [on=...] [name=...] [key=...] [mood=...]` | Changes one setting of an effect, or turns it on or off, in the mixer or in a mood |
| `mixer_mood_add name=... [seconds=0.5]`, `mixer_mood_set name=... [seconds=...] [rename=...]`, `mixer_mood_remove name=...` | Adds, changes or removes a mood |
| `mixer_mood_clear name=... bus=... [effect=...]` | Takes a bus's gain, or one of its effects, out of a mood |
| `mixer_mood_play [name=...] [seconds=...]` | Glides the playing game into a mood, or back out with no name |
| `mixer_page page=...` | Shows the `strips`, the `flow` or the `log` |
| `sound_log [find=...] [most=50]` | Lists the newest lines of the playing game's sound log |
| `mixer_drive_add bus=... [effect=... setting=...] [follows=value] [source=...]`, `mixer_drive_remove bus=... [effect=... setting=...]` | Adds or removes a drive; without an effect it drives the bus's gain |
| `mixer_drive_set bus=... [effect=... setting=...] [follows=...] [source=...] [every=...] [over=...]` | Changes what a drive follows, `value`, `level` or `time`, and how fast |
| `mixer_drive_point bus=... [effect=... setting=...] at=... to=... [from=...]`, `mixer_drive_point_remove bus=... [effect=... setting=...] at=...` | Adds, changes, moves or removes a point |
| `mixer_limits [voices=...] [mixed=...] [ceiling=...] [release=...] [speakers=...] [follow=...]` | Changes the voice counts, the limiter, the [speakers](#speakers-and-devices) the game is mixed for (`device` for those of the device) and whether it follows the system's output |

## Playing on a bus

A `sound_3d` names its bus in its `bus` field. Empty, or a name the mixer file does not have, is the master bus; changing it moves the playing sound to the new bus without starting it over.

## Sound sets

A footstep that is the same file every time sounds like a machine. A sound set is a small text file of several sounds with a rule for which one plays, and it can be named wherever a sound file can: in a `sound_3d`, in the chance sounds of an [ambience](play.md#ambience), in `play` and in another set.

```
lathe sounds 1
order random
avoid 2
gain -3 to 0
pitch 0.94 to 1.06
sound "sounds/step_1.wav"
sound "sounds/step_2.wav" weight 2
sound "sounds/step_3.wav"
sound "sounds/step_snow.wav" gain -4 when ground snow
```

| Line | Says |
| --- | --- |
| `order` | How it picks. `random` (when left out) goes by weight; `shuffle` plays every sound once before any comes again; `sequence` goes through them in the order they are written; `together` plays all of them at once, as layers |
| `avoid` | How many of the last sounds `random` does not pick again, 1 when left out |
| `gain`, `pitch` | Drawn anew each time between two numbers, in decibels and as a factor. One number is the same every time |
| `wait` | Seconds between one pick and the next when an emitter loops, drawn between two numbers |
| `sound` | A file in the game's folder, or another set, with its own `weight`, `gain` and `pitch` if it needs them |

An emitter with `loop` on picks again each time a sound ends, after the wait. A set played `together` without a wait loops all its layers as they are.

`when` and two names keep a sound for one choice. Game code makes the choice with `out.choose ( "ground", "snow" )`, and from then on every set picks among the sounds for snow, or, if it has none, among those without a `when`. Played `together`, the chosen layers join the ones without a `when`.

The action `sound_set_make path=steps sounds=sounds/step_*,sounds/scuff.wav order=shuffle` writes a set. A set is a text file, read again while the game plays when it changes; a mistake in it is reported in the Console with its line, and the last good one stays. Shipping a scene that names a set takes the set's sounds along.

## Captions

A captions file beside a sound, with the same name, shows its words on the screen whenever the sound starts: `sounds/halt.captions` belongs to `sounds/halt.wav`. It works for sounds played from code, for emitters and for each sound a set picks.

```
lathe captions 1
speech "guard.halt" by "names.guard"
speech "guard.hands" at 1.4 for 2 by "names.guard"
sound "rifle.raised" at 2.1
```

| Part | Says |
| --- | --- |
| `speech`, `sound` | Whether it is spoken or another sound, then the name of its text in the [string tables](interface.md#languages). A sound is shown in brackets |
| `at` | Seconds into the sound, 0 when left out. A sound played faster or higher brings its captions sooner |
| `for` | How long it stays, 0.1 to 60 seconds. Left out, it stays as long as it takes to read, between 1.5 and 7 seconds |
| `by` | Who speaks, also a text of the string tables, shown before the words |

The words follow the player's language, and captions already on the screen change with it. A dubbed line can have its own captions file beside it, with its own times; without one it uses the game's.

`screen.captions ( lathe::ui_captions::ALL )` sets what the player wants to see: `OFF`, `SPEECH`, which a game starts with, or `ALL`. `out.caption ( "guard.halt", "names.guard" )` shows one without a file, for a voice that is made as the game runs. A caption belongs to the player's own screen: one shown on a server is not sent to its clients, but a sound sent to them brings its captions there.

Captions stand at the bottom of the screen inside the safe area, the four newest at most, over everything else. They grow with the [player's text size](interface.md#the-players-text-size), and look like the game's labels unless the style has a class named `caption` with a font, size, colors or padding of its own.

![A game with a menu, a spoken caption with its speaker and a sound caption below it](../media/captions.png)

In the editor, `game_captions shown=all text=guard.halt speaker=names.guard` picks what is shown and puts one text on the screen to see how it looks. A captions file is read again when it changes, a mistake in it is reported in the Console with its line, and shipping a game takes its captions along.

## Spoken text

`say` reads English text aloud with a voice the engine makes itself, for menus and chat. It needs no recordings, no files and no speech installed on the player's computer:

```
out.say ( "Settings. Volume, 60 percent." );
out.say ( "You have 3 new messages.", 1.5f, 0.9f, 0.8f, "voice" );
out.say ( "" );
```

After the words come the speed, from 0.4 to 4, the pitch, from 0.35 to 4, the volume and the bus. A new line stops the one before, so a player who moves quickly through a menu hears only where they are; empty words stop it. Speed does not change the pitch.

Numbers, decimals and percent signs are read as words, commas and full stops make pauses, and a question rises at its end. A line can be 2,000 letters and two minutes long. The voice is clear but plainly a machine's: use recorded lines for characters. Letters other than A to Z are skipped, so text in other languages is not read. The same words sound the same on every computer.

## Music

`music` plays a sound file of any [kind](play.md#sound-files) over and over, by its path in the game's folder: `out.music ( "music/calm.ogg", 2.0f, "music" )`. A WAV, Ogg Vorbis or Opus file is read as it plays, out of the game's pack in a shipped game, and never held whole in memory. A FLAC or MP3 file is held as it is on disk and unpacked as it plays; AIFF, AAC and FLAC in Ogg pages are unpacked whole. A track keeps about a second and a half ready, filled by a thread of its own, so it plays on while a level loads. A WAV, Ogg Vorbis or Opus file with loop points repeats between them; any other repeats from its start, without a gap.

When other music is playing, the two crossfade over `seconds` at even power, so the loudness does not dip in the middle. Asking for the music that is already playing leaves it running and only sets its volume and bus. `music_end` fades out what is playing.

### Songs in MIDI files

A `.mid` or `.midi` file holds notes, not sound, so a song of minutes is a few kilobytes. It plays wherever a sound file can be named: as `music`, in `play`, in a `sound_3d`, in a set or as a part of a score. The notes are played by the instruments of a sound bank (`.sf2`): `calm.sf2` beside `calm.mid`, or else `instruments.sf2` in the same folder, which every song there shares. Without either the song does not play and the Console says which files it looked for. Shipping takes the banks along.

Songs are read with one track or many, with tempo changes, and timed in beats or in film frames. Of the instruments, the samples and their loops, key and force ranges, level and filter envelopes, both slow waves, the low pass, tuning, pan and choke groups are played, up to 128 notes at once; past that, a note that is fading out makes way, or else the oldest. Of the controls, instrument and bank changes, volume, expression, pan, the pedal, the wheel, channel pressure, pitch bend and its range, tuning and the resets are followed. Channel 10 plays drums. The rules a bank has for remapping controls are not read, nor its chorus and reverb levels; a bus [effect](#effects) adds those.

A looping song goes round between the markers `loopStart` and `loopEnd`, or from control 111 to the end, or as a whole. Going round, notes still held at the start of the loop sound again, and those that ring out keep ringing. A song that does not loop ends when its last note has died away, at most 10 seconds after its last event.

### Songs from trackers

A `.mod`, `.s3m`, `.xm` or `.it` file holds its notes and its own samples, so it needs no sound bank. It plays wherever a MIDI file can, and is made in any program that saves one of the four kinds.

Every module goes round the way it was written: from its last row back to the row it names, with the notes that ring at the end carried into the next round. The point is found by reading the whole song when it opens, so `music` knows its length and its loop. A module that does not loop ends where it would first play a row again.

Read are up to 64 channels, 16 bit and packed samples, loops there and back, volume, pan and pitch envelopes, notes that sound on behind the next one, the filter of `.it` files, and the commands of each kind's columns. What each row does follows the kind of file it is in. Pan keeps the loudness even across the two sides. Samples in stereo, plugins and MIDI commands inside a module are not read, nor are `.xm` files from before version 1.04 and the instruments of `.it` files from before 2.00; the Console says so.

## Scores

`music` plays one file and crossfades to another whenever it is told. A score knows the beat: it holds several parts, repeats each over its own number of bars, and changes from one to another on the beat, the bar or the end of the part, to the exact sample.

```
lathe score 1
bus music
tempo 96
beats 4
part intro "music/intro.ogg" bars 2 then calm
part calm "music/calm.ogg" bars 8
part fight "music/fight.ogg" bars 8 tempo 140
layer fight choir "music/choir.ogg" gain -96
go calm fight at beat
go any calm at bar fade 1.5
hit gong "music/gong.wav" at beat gain -3
```

| Line | Says |
| --- | --- |
| `bus` | The bus all of it plays on, the master when left out |
| `tempo`, `beats` | Beats a minute and beats in a bar, for the parts below that do not say otherwise |
| `part` | A name, a file and how many bars it holds. It repeats after those bars, even in the middle of its file, so a file may ring out past them. `then` plays it once and goes on to another part; `once` plays it once and stops; both let what is left of the file ring out. `tempo`, `beats` and `gain` are its own |
| `layer` | Another file that plays along with a part, sample for sample, with a name and a level |
| `change` | A new tempo from one bar of a part on: `change fight bar 5 tempo 150` |
| `go` | How the music goes from one part to another: `at` `now`, `beat`, `bar` or `end`, and over how long the two `fade`. Either may be `any`. Without a line for it, a change waits for the bar and cuts |
| `hit` | A sound played over the music on its next beat, or where `at` says |

Game code starts a score with `score`, moves it with `part`, and turns layers up and down with `layer`. A layer's level is kept by its name, so the choir turned up in one part is up in the next that has one. Asking for another part before the first change has come takes the first one back.

A file that ends before its bars do is refused, with the reason in the Console.

## Exact timing

The mixer counts every frame it has mixed since the game started: that count is the sound clock, and `look` reads it. A sound, or any other request, can be given a frame of that clock and then happens on it, to the sample, however late or early the game's own frame is:

```
void game::warn ( lathe::sounds out, lathe::query < const bomb > bombs ) {

	lathe::sound_facts now = out.look ( );

	for ( auto [ one ] : bombs )
		for ( int32_t i = 1; i <= 3 && one.just_armed; i++ )
			out.play_when ( now.after ( 0.125 * i ), "tick" );

}
```

A frame that has passed is played at once. `when` in a `sound_request` does the same for a gain, an effect, a mute, a layer or the end of the music. A game that keeps time with its music draws from `beat` and `bar`, or from `frame`, rather than from its own clock.

### What the player hears now

The mixer works ahead: a frame is mixed, waits in the system's queue, and is heard some milliseconds later, a quarter of a second later on some wireless headphones. `look` says what is being heard at this moment:

| Field of `sound_facts` | What it is |
| --- | --- |
| `heard` | The frame of the sound clock that is heard now, moving evenly between the device's buffers |
| `beat_heard` | The beat of the score that is heard now. Draw notes and lights from this one |
| `latency.system` | How late the system says its sound is, in seconds, measured while it plays |
| `latency.sound`, `latency.input` | What the player's own setup adds, as the game set them with `latency_set ( sound, input )`. Both start at 0 |

A press is judged against `beat_pressed ( seconds_ago )`, the beat that was heard when the key went down. `seconds_ago` is the part of the tick since then ([sub-tick input](simulation.md#sub-tick-input)).

What a headset or a screen adds, the system does not know, but the player's hands do. `latency_test ( )` clicks 90 times a minute (or at the pace given, from 20 to 240) and the game calls `latency_tap ( seconds_ago )` at every press. `look ( ).latency` then has:

| Field | What it is |
| --- | --- |
| `testing`, `click`, `since` | Whether a test runs, the number of the click just heard, and the seconds since it |
| `taps` | How many taps count, up to the last 64 |
| `offset` | How late they are, the middle one, so a few bad taps change nothing |
| `spread` | How far they usually stray from it. Above about 0.03, ask the player to go on |

Run it twice. With `latency_test ( true )` it makes no sound; flash something on the screen while `since` is small, and the offset is the delay of the screen and the controller. With sound, the offset is that of the headphones and the controller:

```
void game::finish_test ( lathe::sounds out, calibration& kept ) {

	lathe::latency_facts found = out.look ( ).latency;

	if ( found.taps < 16 || found.spread > 0.03f )
		return;

	if ( kept.seen ) {

		out.latency_set ( found.offset - kept.input, kept.input );
		out.latency_end ( );

	} else {

		kept.input = found.offset;
		kept.seen = true;
		out.latency_test ( );

	}

}
```

The two numbers belong to the player's devices, so keep them with the game's options and set them when it starts.

### Ticks from the sound

A computer has two clocks, its own and the sound device's, and they drift apart by some milliseconds a minute. A game played to music can take its time from the sound: Tick by the sound on the Project page of the Settings view, or `project_set field=by_sound value=on`. Ticks keep their step and their number; only when they run follows the device. Without a sound device they follow the computer's clock as before.

## Listening to a bus

Game code can hear what a bus plays, to draw bars that move with the music or to flash on a drum hit. `sounds.listen ( "music" )` gives the bus as it is now, after its effects and level; without a name it gives the whole mix after the limiter.

| Field of `bus_facts` | What it is |
| --- | --- |
| `heard` | False when the mixer has no such bus |
| `level`, `peak` | The level over the last 50 ms, and the highest since the last call, as gains |
| `loudness`, `loudness_short`, `loudness_whole` | Loudness in LUFS over 0.4 seconds, over 3 seconds, and since listening began, measured as ITU-R BS.1770 describes; -100 is silence |
| `bands` | The level in 24 bands from 40 Hz to 16 kHz, evenly spaced in pitch |
| `rise`, `strikes`, `struck` | How sharply the bands rise now, how many sudden starts were heard so far, and the frame of the last one on the [sound clock](#exact-timing) |

```
void game::bars ( lathe::sounds out, lathe::draw onto ) {

	const float color [ 4 ] = { 0.2f, 0.5f, 1.0f, 1.0f };
	lathe::bus_facts music = out.listen ( "music" );

	for ( int32_t i = 0; i < 24; i++ )
		onto.rectangle ( 20.0f + 14.0f * i, 20.0f, 10.0f, 400.0f * music.bands [ i ], color );

}
```

A bus is measured from the first time it is asked about, so ask once early if the first moments matter. What a player hears depends on their device and settings: use it for looks, and keep it out of anything that must match between players or replays.

## Sound blocks

A sound block is a struct in a header of the game's code that makes or changes sound, sample by sample:

```
struct [[lathe::sound_block]] siren {

	[[lathe::setting ( 20, 2000 )]] float pitch = 440.0f;

	float phase = 0.0f;

	void run ( lathe::sound_span& span ) {

		for ( int32_t i = 0; i < span.frames; i++ ) {

			span.samples [ 0 ] [ i ] = 0.3f * lathe::sin ( phase * 6.2831853f );
			phase += pitch / span.rate;
			phase = phase >= 1.0f ? phase - 1.0f : phase;

		}

	}

};
```

It works in two places:

- As a sound: `out.play ( "siren.block" )`, or `siren.block` as the sound of a `sound_3d`, in a [sound set](#sound-sets), on any bus, at any pitch and place. Every sound that plays has a block of its own, which starts as the code writes it. `span.samples` comes in silent, and the sound goes on until the block sets `span.ended` or it is stopped. A looping one starts over when it ends.
- As an effect: `effect music block code siren` in the mixer file, or **Block** in the Mixer view, where **Runs** picks it. `span.samples` then holds what the bus plays, one row for each of `span.channels`.

| Member of `span` | Holds |
| --- | --- |
| `samples`, `channels`, `frames` | The samples to fill or change, as `samples [ channel ] [ frame ]`. How many frames come at once varies |
| `rate` | Frames in a second |
| `frame` | How many frames the block has done before these |
| `ended` | Set it when a sound is over |

A sound block has one channel as a sound, or two with `[[lathe::sound_block ( stereo )]]`. Up to eight of its floats may be settings, each with its least and most. `out.tune ( "siren", "pitch", 880.0f, 0.2f )` turns a setting of every such sound that plays and of those that start later, gliding there over 0.2 seconds; `out.effect ( "music", "block", "pitch", 880.0f, 0.2f )` turns that of a block on a bus.

A block runs on the sound thread, which has a few milliseconds for everything, so it must not wait, allocate or touch the world. A sample that is no number is heard as silence. When the code is rebuilt while the game plays, a block whose data is laid out as before plays on with the new code; one whose data has changed starts over on a bus, and as a sound it ends.

## Tones

A tone is a sound made while it plays, from nodes that feed each other, in a `.tone` file:

```
lathe tone 1
length 0.6
knob weight 0.5 from 0 to 1
wave hollow 1 0 0.5 0 0.25
node strike envelope attack 0.002 decay 0.5
node fall line from 180 to 60 seconds 0.15
node body wave hollow pitch fall level strike
node hiss noise level strike times 0.3
node dull lowpass in hiss cut weight times 4000 plus 500
node all mix a body b dull level 0.6
out all
```

It plays wherever a sound file does: `out.play ( "sounds/thud.tone" )`, on a `sound_3d`, or in a [sound set](#sound-sets). Every play is made anew, so two hisses are never the same. A looping one starts over at its end. Saving the file while the game runs changes it there.

An input is a number, or the name of a knob or of a node on a line above, with `times` and `plus` to fit it: `pitch sway times 30 plus 440`. An input left out has its usual number, and one is always held to its range. `out` names one node, or two for left and right. Without a `length` the tone goes on until it is stopped; with one, its last 2 ms fade.

| Node | Inputs | |
| --- | --- | --- |
| `sine` | `pitch`, `turn`, `level` | One pure tone. `turn` shifts it by whole rounds, so another sine there is frequency modulation |
| `triangle` | `pitch`, `turn`, `level` | A soft tone |
| `saw` | `pitch`, `level` | A bright tone |
| `square` | `pitch`, `width`, `level` | A hollow tone, high for `width` of each round |
| `wave` | `pitch`, `turn`, `level` | A tone with the overtones of a `wave` line, whose numbers are the level of each, up to 64. Those too high for the sound rate are left out, so it stays clean at any pitch |
| `noise` | `level` | Hiss |
| `grains` | `place`, `spread`, `size`, `rate`, `pitch`, `level` | Short pieces of a sound file, as in `node rain grains "sounds/rain.wav" place 0.3`. `place` is where in the file, from 0 to 1; `spread` strays from it by up to so many seconds; `size` is the seconds of each and `rate` how many start a second, up to 32 at once. Moving `place` slowly stretches a sound without changing its pitch, and `pitch` changes it alone |
| `steps` | `rate`, `least`, `most` | A new random number so many times a second |
| `line` | `from`, `to`, `seconds` | A straight way from one number to another |
| `envelope` | `attack`, `hold`, `decay`, `sustain`, `release` | Rises to 1, holds, falls to `sustain` and is gone at the end of the tone's length, all in seconds |
| `lowpass`, `highpass`, `bandpass` | `in`, `cut`, `sharp` | Filters by 12 dB an octave, ringing at `cut` when `sharp` is high |
| `mix` | `a`, `b`, `c`, `d`, `level` | Adds up to four inputs |
| `bend` | `in`, `drive` | Presses loud parts flat, which adds overtones |

A tone has up to 64 nodes and 8 waves. Its knobs, up to 8, are what the game turns: `out.tune ( "sounds/thud.tone", "weight", 0.9f, 0.2f )` glides one over 0.2 seconds, in every thud that plays and those that start later.

### The Tone view

![The Tone view with a thud: an envelope and a falling line feed a wave and a hiss, a low pass dulls the hiss and a mix adds both, with the picked node's settings on the right and the sound's picture below](../media/tone.png)

A double click on a `.tone` in Content, or `tone_show`, opens it in the Tone view (Window, Tone). Each node is a box with its inputs on the left and what it makes on the right. Drag from a node's right side onto an input to connect them, and pull a wire off an input to disconnect it. Drag a node to move it and the background to look around. The pane on the right has the picked node's settings, where an input is a number or takes a knob or a node, then the tone's length, what is heard, its knobs and its waves. The picture below is the tone as it sounds, or its first 2 seconds, and the play button plays it, without playing the game. Every edit writes the file as one undo step.

| Action | What it does |
| --- | --- |
| `tone_make path=...`, `tone_show path=... [node=...]` | Makes a tone with a sine and an envelope, or shows one |
| `tone_set path=... [length=...] [left=...] [right=...]` | Sets how long it is and which nodes are heard; `right=none` for the same on both sides |
| `tone_node_add path=... kind=... [name=...] [x=... y=...]`, `tone_node_set path=... node=... [name=...] [x=... y=...] [file=...] [wave=...]` | Adds a node, or renames, moves or changes one |
| `tone_input_set path=... node=... input=... [value=...] [source=...] [times=...] [plus=...]` | Sets an input to a number, or connects it |
| `tone_knob_set path=... knob=... [name=...] [usual=...] [least=...] [most=...]`, `tone_wave_set path=... wave=... [name=...] [parts="1 0.5"]` | Adds or changes a knob or a wave |
| `tone_remove path=... name=...` | Removes a node, knob or wave |
| `sound_say words="..." [speed=] [pitch=] [out=]` | Reads [text aloud](#spoken-text) in the editor, or writes it to a new WAV file with `out` |
| `sound_try path=... [loop=true]`, `sound_try_stop` | Plays any sound file, set, tone or song in the editor. A double click on a set or song in Content does too |

## The Wave view

![The Wave view with a recorded strike: the parts cut away dimmed at both ends, the fades drawn over the wave, the loop below it and the numbers on the right](../media/wave.png)

A double click on a sound file in Content, or `sound_show`, opens it in the Wave view (Window, Wave), where it is cut, faded, turned up or down and given a loop. The file itself never changes: the cut is kept in the `.asset` file beside it, with its [import settings](importing.md), and the game, the editor and a shipped pack all play the sound as cut.

Drag the line at either end of the wave to move where the sound starts or ends, the corner grips to set the fades, and the ends of the strip above to set the loop. The wheel zooms around the pointer, and dragging the wave itself moves along it. With Snap on, a start, an end or a loop end goes to the nearest place within 10 ms where the wave crosses silence, so it does not click. The pane on the right has the same numbers to type, and the length, channels and sample rate of the file. Play plays the sound as cut, over and over with Loop on, with a line where it is.

Fades are straight lines. A loop set here wins over the one the file names. Every edit is one undo step.

| Action | What it does |
| --- | --- |
| `sound_show path=...` | Shows a sound in the Wave view |
| `sound_cut path=... [start=...] [end=...] [fade_in=...] [fade_out=...] [gain=...] [loop_start=...] [loop_end=...] [quiet=true]` | Changes the cut. Times are in seconds from the start of the file, `gain` is in decibels, and `quiet` moves the times to where the wave crosses silence |
| `sound_cut_clear path=...` | Plays the whole file as it is again |

## Microphone

A game hears a microphone only after it asks for one, and lets go of it when it closes it or play stops. The calls belong to the `sounds` parameter:

```
void game::hush_while_talking ( lathe::sounds out ) {

	lathe::microphone_facts facts = out.microphone_look ( );

	if ( !facts.open )
		out.microphone_open ( );

	out.bus_gain ( "music", facts.level > 0.05f ? -12.0f : 0.0f, 0.3f );

}
```

| Call | Does |
| --- | --- |
| `microphone_open ( device, seconds )` | Opens a microphone by its name, or the system's own with no name, and keeps the last `seconds` of what it hears (10 when left out, at most 600) |
| `microphone_close ( )` | Lets go of it. What it recorded can still be read, played and saved |
| `microphone_look ( )` | Whether it is open, its channels and sample rate, how many frames it has heard, its `level` over the last twentieth of a second (0 to 1, the root of the mean square) and the `peak` since the last look |
| `microphone_read ( samples, room )` | Copies what was heard since the last read, at the microphone's own sample rate and mixed to one channel, and returns how many samples that was |
| `microphone_hear ( bus, volume )`, `microphone_quiet ( )` | Plays the microphone on a bus as it is heard, with the bus's effects, or stops |
| `microphone_play ( bus, volume )` | Plays back what was recorded, once |
| `microphone_save ( file )` | Writes what was recorded as a 24-bit WAV file, by its path in the game's folder |
| `microphone_name ( index, text, room )` | Copies the name of one of the system's microphones into `text` and returns how many there are |

A microphone and a loudspeaker run on clocks of their own that are never quite alike. While the microphone is heard live, the mixer stays about 30 milliseconds behind it and holds that distance by playing up to half a percent faster or slower, so it neither runs dry nor falls further behind in an hour. If the game stalls and sound piles up, the pile is skipped.

A run without sound (`--frames`, tests) never opens a microphone. Like all sound, the microphone is not part of tick state: a replay does not hear it again, so let it drive what is seen, or turn it into an input action.

## Control messages

Faders, light desks, music programs and phones speak Open Sound Control, short messages over the network with an address such as `/mixer/3/fader` and a few values. A game listens on a port, reads what came in and sends its own:

```
void game::follow_the_desk ( lathe::sounds out ) {

	lathe::osc_message got;

	while ( out.osc_read ( got ) )
		if ( got.is ( "/music/level" ) )
			out.bus_gain ( "music", got.number ( 0 ) * 60.0f - 60.0f, 0.05f );

	out.osc_send ( "127.0.0.1:9000", lathe::osc_message ( "/stage/beat" ).add ( static_cast < float > ( out.look ( ).beat ) ) );

}
```

| Call | Does |
| --- | --- |
| `osc_listen ( port, network )` | Starts listening. With `network` left out or false, only programs on this computer are heard; with true, any on the network, for which the system may ask permission. A run without sound never listens to the network |
| `osc_read ( into )` | Takes the oldest message that has come in, and returns false when there is none. Up to 1024 are kept |
| `osc_send ( to, message )` | Sends a message to an address and port, numbers only: `192.168.1.20:8000` or `[::1]:8000` |
| `osc_close ( )` | Stops listening and sending |

A message has up to 16 values. `number ( i )` is a value as a number, whatever kind it came as, `text ( i )` its words, and `values [ i ]` has its kind. `add` and `add_whole` add values to one to send. Messages in a bundle are read in their order as soon as they arrive; the time a bundle names is not waited for. A packet that is damaged is dropped whole. What comes in this way is not part of a recorded run.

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
| `play ( name, volume, pitch )` | Plays `sounds/<name>.wav`, or the file itself when the name has an extension or is an `asset`, on the master bus |
| `play_on ( bus, name, volume, pitch, speed )` | The same, on a bus. `speed`, from 0.25 to 4, plays it faster or slower at the same pitch |
| `play_at ( place, name, volume, pitch, bus, near, far, walls )` | Plays a sound once at a place in the world, by the same rules as a `sound_3d`: in full within `near`, silent past `far`. With `walls` above 0 walls muffle it, and it is heard round corners too |
| `play_when ( frame, name, volume, pitch, bus )` | Plays a sound on a frame of the [sound clock](#exact-timing) |
| `look ( )` | The sound clock: its `frame` and `sample_rate`, and the [score](#scores) that plays: its `part`, `bar`, `beat`, `tempo`, and the frames of the `next_beat` and `next_bar` |
| `score ( file, part )`, `score_end ( seconds )` | Starts a [score](#scores) at a part, or at its first, or fades it out |
| `part ( name, start )` | Goes on to another part as the score says, or at `start`: `now`, `beat`, `bar` or `end` |
| `layer ( name, decibels, seconds, start )` | Sets the level of a layer, gliding there over `seconds`, at once or at `start` |
| `hit ( name )` | Plays one of the score's hits over it |
| `tune ( block, setting, value, seconds )` | Turns a setting of a [sound block](#sound-blocks) that plays as a sound, or a knob of a [tone](#tones) by its file |
| `headphones ( on )` | Plays sounds with a place as two ears hear them, for [headphones](#headphones) |
| `value ( name, value )` | Sets a value that the mixer's [drives](#drives) follow |
| `choose ( name, value )` | Makes a choice for [sound sets](#sound-sets), such as the ground under the player |
| `music ( file, seconds, bus, volume )` | Plays a file as [music](#music), crossfading from the music that was playing |
| `mood ( name, seconds )` | Moves the mix into a [mood](#moods), or with no name back out of it, over `seconds`, or over the mood's own time when left out |
| `music_end ( seconds )` | Fades the music out |
| `bus_gain ( bus, decibels, seconds )` | Sets a bus's gain, gliding over `seconds` (0 is at once, at most 60) |
| `bus_mute ( bus, mute )` | Mutes a bus or lets it be heard |
| `effect ( bus, effect, setting, value, seconds )` | Sets one setting of an effect by its name on the bus, gliding there over `seconds`: `out.effect ( "world", "low_pass", "frequency", 400.0f, 0.3f )` muffles the world. A value past the setting's range is held to it |
| `effect_enable ( bus, effect, enabled, seconds )` | Fades an effect in or out over `seconds`, a few milliseconds at least. One that has faded out costs nothing and starts fresh when it comes back |

A gain, mute or effect setting set from game code holds until the mixer file or a mood changes that same value. Sound is output only: none of these feed back into tick state, so replays and rollback never depend on them.