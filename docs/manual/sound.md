# Sound

Sound has two layers. `src/os/devices/sound_device` talks to the sound hardware through the operating system and knows nothing about mixing. `src/sound` is the mixer and knows nothing about hardware: it turns voices into frames of 32-bit float samples, and can do that for a device or for a test.

## Sound device

`os/devices/sound_device/sound_device.h`. On Windows this is WASAPI in shared mode with event-driven buffering. The COM interfaces it uses are declared by hand in `os/windows/sound/sound.h`; the header above names no Windows type.

| Function | Does |
| --- | --- |
| `sound_devices ( flow, found )` | Lists the active output or input devices: id, name, channels, sample rate and whether it is the preferred (default) one. Returns false when the sound system is not available. |
| `sound_open_output ( device, period_frames, fill, given )` | Opens an output stream. `device` is an id from the list, or null for the preferred device. Returns null when the device cannot be opened. |
| `sound_open_input ( device, period_frames, take, given )` | Opens an input stream (a microphone) the same way. |
| `sound_start`, `sound_stop` | Start and stop the stream. Both return after the device thread has done it, so no frame is asked for after `sound_stop` returns. |
| `sound_close` | Stops the stream if it runs and frees it. |
| `sound_facts ( stream )` | Channels, sample rate, period, buffer and queue sizes in frames, latency, and how many frames and calls there have been. |
| `sound_latency ( stream )` | The measured latency in nanoseconds, or the reported one before anything was measured. |
| `sound_notices ( stream )` | Takes the notices that arrived since the last call: `SOUND_NOTICE_PREFERRED_CHANGED` and `SOUND_NOTICE_REMOVED`. |

A stream always uses the device's own channel count and sample rate, and frames are interleaved 32-bit floats. There is no conversion in the OS layer; the mixer renders at the device's rate.

### The device thread

Each stream has its own thread, raised to the system's audio priority. For an output it calls `fill ( given, frames, frame_count, channels )` whenever the device has room, and whatever `fill` leaves in the buffer is played. For an input it calls `take ( given, frames, frame_count, channels )` with each block the device captured. Both run on the device thread, so they must not block, allocate or wait for the game.

### Period and latency

`period_frames` is a wish for how few frames may wait in the device's buffer.

| Wish | What the stream does |
| --- | --- |
| 0 | Keeps the whole device buffer full. A late wake-up of one whole period still does not break the sound. |
| More than 0 | Asks the system for an engine period that short where the driver offers one, and keeps only that many frames waiting (never less than one period). The latency is lower and the thread must wake on time every period. |

`reported_latency` is what the system says: its own stream latency plus the frames kept waiting. `measured_latency` is the average, over every fill, of the frames written but not yet played right after the fill, read from the device's own position counter; `most_latency` is the largest one seen.

### Device changes

The stream watches the system's device list. When the preferred device changes to another one, `sound_notices` reports `SOUND_NOTICE_PREFERRED_CHANGED`; when the stream's device is unplugged, disabled or its format changes, it reports `SOUND_NOTICE_REMOVED`. The stream does not move by itself: its owner closes it and opens a new one.

### Tests

`sound_devices_list_with_names_and_formats`, `sound_output_asks_for_frames_while_running` and `sound_open_refuses_unknown_devices`. The output test opens the preferred output, feeds it silence for a fifth of a second and checks that frames were asked for, that stopping stops the requests and that starting again resumes them. It never makes a sound, and it reports itself skipped on a machine with no output device. No test opens a microphone.

## Mixer

`src/sound/mixing/mixer` (namespace `sound`). One call renders frames, and that call is the only place sound is computed, so it runs the same from the device thread or a test.

```cpp
sound::mixer mix;
sound::clip shot;
sound::voice_settings how;

mix.start ( sound::mixer_settings ( ) );
how.pan = -0.3f;
sound::voice_id id = mix.play ( shot, how );
mix.mix ( frames, count );
```

| Piece | Holds |
| --- | --- |
| `sources/clip` | Decoded samples as one plane per channel, the rate, optional loop points. A clip counts the voices using it and must outlive them. |
| `mixing/voice` | A playing clip: start time in output frames, position as 32.32 fixed point, gain, pan or a full channel matrix, pitch, looping, fades as linear ramps |
| `mixing/mixer` | The voice pool, real and virtual voices, buses, the master limiter, `mix` and `mix_planes` |
| `mixing/command_queue` | The ring every change travels through to the mixing thread |
| `mixing/resampler` | Windowed-sinc (32 taps, Kaiser window, 256 interpolated phases, a narrower kernel when pitched up) and cubic resampling |
| `mixing/levels` | Decibels and gain, the equal-power pan law, default channel matrices |
| `effects/limiter` | The master limiter: a lookahead peak window with a smoothed gain, so output never passes the ceiling |

| Call | Does |
| --- | --- |
| `start ( settings )`, `finish ( )` | Sets up channels (up to 8), rate, voice and bus counts, block size and the limiter; everything is allocated here |
| `play ( clip, how )`, `play_matrix ( clip, how, gains )` | Starts a voice and gives its id. `how` holds volume, pan, pitch, looping, priority, bus, `start_at` (an output frame, so starts are sample-accurate), offset and fade-in. |
| `stop`, `pause`, `resume` | Each takes a fade length in frames; a paused voice keeps its place |
| `seek`, `set_volume`, `set_pan`, `set_matrix`, `set_pitch`, `set_looping`, `set_priority` | Changes take effect at the start of the next block |
| `playing`, `is_real`, `position` | What a voice is doing, readable from any thread |
| `open_bus ( parent )`, `set_bus_gain`, `set_bus_mute`, `set_bus_solo`, `set_bus_send`, `set_bus_insert` | Buses form a tree under the master (bus 0). A send adds a share of one bus to another; a send that would make a loop is refused and counted. Inserts are effect functions run on a bus's planes. |
| `mix ( frames, count )`, `mix_planes ( planes, count )` | Renders interleaved or planar float frames |
| `counts ( )`, `now ( )`, `latency ( )` | Playing, real and virtual voices, refused commands, the limiter's gain, the output clock, the limiter's lookahead |

**Threads.** Every call except `mix` only checks its arguments and puts a command into a lock-free queue; `mix` takes the commands at the start of each block. `mix` never allocates, never waits on a lock and never touches files.

**Real and virtual voices.** Up to `real_voices` voices are mixed; the rest become virtual. A virtual voice keeps moving silently, so when there is room again it comes back at exactly the place it would have been. Voices are ranked by priority, then by loudness; a voice changing between real and virtual fades over 64 frames.

**Resampling.** A clip at another rate than the output, or a pitched voice, goes through the resampler. Measured round trip of a 50 Hz to 15 kHz sweep from 44.1 kHz to 48 kHz and back: 86.9 dB signal to noise. Cubic resampling is there for voices where cost matters more than quality.

**Cost.** 512 looping, pitched voices with cubic resampling, stereo at 48 kHz: 5.6% of one core in a Release build on the development machine (the budget is 20%). `mixer_cost_is_measured` prints the figure on every run.

### Mixer tests

`levels_match_known_values`, `pan_law_keeps_power_constant`, `mixer_one_sine_equals_two_at_half_gain`, `mixer_voice_is_silent_before_its_start_sample`, `mixer_pan_keeps_output_power`, `mixer_loops_without_a_seam`, `mixer_fades_move_in_bounded_steps`, `mixer_pause_holds_the_position_and_resume_continues`, `mixer_seek_moves_to_the_frame`, `mixer_virtual_voice_returns_at_the_right_position`, `mixer_limiter_holds_the_peak`, `mixer_buses_apply_gain_mute_solo_and_sends`, `mixer_refuses_send_cycles_and_bad_voices`, `mixer_pitch_moves_through_the_clip_faster`, `mixer_mix_never_allocates`, `mixer_queue_keeps_order_across_threads`, `resampler_round_trip_keeps_a_sweep_clean`, `mixer_cost_is_measured`. All render to memory; none makes a sound.

## WAV files

`sound/formats/wav` reads WAVE files from memory into a `clip` and writes a clip back out.

`wav_read ( bytes, size, clip, facts )` walks the RIFF chunks, skipping any it does not use (odd-sized chunks are padded as RIFF requires), and reads `fmt `, `data` and `smpl`. It takes whole-number PCM at 8 bits (unsigned around 128), 16, 24 and 32 bits, IEEE float at 32 and 64 bits, the extensible header for any of these, and up to 64 channels. Samples become floats with full scale at 1 (whole numbers divided by 2^(bits-1)); float samples are kept as they are, above 1 included. The first loop in a `smpl` chunk becomes the clip's loop. A `data` chunk that runs past the end of the file gives the whole frames there are and sets `facts.cut`.

| Status | When |
| --- | --- |
| `NOT_WAVE` | Not RIFF, or RIFF but not WAVE |
| `DAMAGED` | No `fmt ` or `data`, a second `fmt `, a format chunk too short, no channels or sample rate, a depth that is not whole bytes, a block size that does not match |
| `UNSUPPORTED` | A compressed format, a depth other than the ones above, more than 64 channels, more than 2^31 frames |

`wav_write ( clip, kind, out )` writes 16 or 24-bit PCM (rounded to nearest, clamped) or 32-bit float, using the extensible header for more than two channels and for 24 bits, and a `smpl` chunk when the clip has a loop.

Tests: `wav_round_trips_every_kind`, `wav_reads_other_depths_and_skips_chunks`, `wav_refuses_damaged_files`, `wav_survives_random_damage`.