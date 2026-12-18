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

A stream always uses the device's own channel count and sample rate, and frames are interleaved 32-bit floats. There is no conversion in the host layer; the mixer renders at the device's rate.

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