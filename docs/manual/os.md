# The OS layer

`src/os` is the only place that talks to the operating system. Nothing outside it names a system type, constant or function, so supporting another system means writing another OS layer and nothing else. Today the OS layer is written for Windows.

System functions are declared by hand in `src/os/windows/kernel` and the `win32_*` folders beside it. No system header is included.

## Startup

The program's entry is `start` in `src/program/entry`. There is no runtime library underneath: `src/os/start/runtime` supplies the two symbols the compiler expects (the stack probe and the floating-point marker), and `src/stock/memory/bytes` supplies the memory functions.

## Pieces

| Piece | Header | Gives |
| --- | --- | --- |
| Pages | `os/memory/pages/pages.h` | Memory from the system: take and give back, or reserve a range and commit parts of it |
| Console | `os/process/console/console.h` | Write bytes to standard output and standard error, as UTF-8 |
| Clock | `os/time/clock/clock.h` | `clock_now` (nanoseconds that only move forward), `calendar_now` (nanoseconds since 1970), `clock_rest` |
| Process | `os/process/control/control.h` | Exit, processor count, process id |
| Arguments | `os/process/arguments/arguments.h` | The command line as a list of UTF-8 texts, split by the Windows rules for quotes and backslashes |
| Libraries | `os/process/library/library.h` | Open a system library by name at run time, find a symbol in it, close it. Used for parts of the system that may be missing, such as the Vulkan loader. |
| Machine lock | `os/process/machine_lock/machine_lock.h` | A named lock shared by every Lathe process on the machine, with a wait time. Self-tests that use the GPU take one so several runs use it one at a time. A lock left behind by a process that died is taken over. |
| Environment | `os/process/environment/environment.h` | Read, set and clear environment variables of this process |
| Sound device | `os/devices/sound_device/sound_device.h` | List sound devices, open output and input streams that ask for or deliver float frames on their own thread, read the latency, and hear about device changes. See [sound.md](sound.md). |
