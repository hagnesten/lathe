# The OS layer

`src/os` is the only place that talks to the operating system. Nothing outside it names a system type, constant or function, so supporting another system means writing another OS layer and nothing else. Today the OS layer is written for Windows.

System functions are declared by hand in `src/os/windows/kernel` and the `win32_*` folders beside it. No system header is included.

## Startup

The program's entry is `start` in `src/program/entry`. There is no runtime library underneath: `src/os/start/runtime` supplies the two symbols the compiler expects (the stack probe and the floating-point marker), and `src/stock/memory/bytes` supplies the memory functions.

## Pieces

| Piece | Header | Gives |
| --- | --- | --- |
| Pages | `os/memory/pages/pages.h` | Memory from the system: take and give back, or reserve a range and commit parts of it |
| Console | `os/process/console/console.h` | Write bytes to standard output and standard error, as UTF-8; read bytes from standard input |
| Clock | `os/time/clock/clock.h` | `clock_now` (nanoseconds that only move forward), `calendar_now` (nanoseconds since 1970), `clock_rest` |
| Process | `os/process/control/control.h` | Exit, processor count, process id, the program's own path and the current folder (forward slashes) |
| Arguments | `os/process/arguments/arguments.h` | The command line as a list of UTF-8 texts, split by the Windows rules for quotes and backslashes |
| Libraries | `os/process/library/library.h` | Open a system library by name at run time, find a symbol in it, close it. Used for parts of the system that may be missing, such as the Vulkan loader. |
| Machine lock | `os/process/machine_lock/machine_lock.h` | A named lock shared by every Lathe process on the machine, with a wait time. Self-tests that use the GPU take one so several runs use it one at a time. A lock left behind by a process that died is taken over. |
| Environment | `os/process/environment/environment.h` | Read, set and clear environment variables of this process |
| Spawn | `os/process/spawn/spawn.h` | Start a child process with an argument list, a working folder and an environment, with no window; capture its standard output and error, feed its standard input, wait with a time limit, read the exit code, kill it. See below. |
| Sound device | `os/devices/sound_device/sound_device.h` | List sound devices, open output and input streams that ask for or deliver float frames on their own thread, read the latency, and hear about device changes. See [sound.md](sound.md). |

## Child processes

```cpp
os::spawn_settings settings;

settings.program = "C:/tools/clang.exe";
settings.arguments.push ( "--version" );

os::process child;

if ( child.start ( settings ) && child.wait ( 10000000000ll ) )
	use ( child.exit_code ( ), child.output_text ( ), child.error_text ( ) );
```

| Setting | Meaning |
| --- | --- |
| `program` | Path of the program, forward or back slashes. It is not searched for on `PATH`. |
| `arguments` | The arguments after the program. Each one is quoted by the Windows rules (backslashes doubled only before a quote or the closing quote), so the child's own parser gets the exact text back, whatever it holds. |
| `folder` | The child's working folder; empty means this process's folder. |
| `environment_mode` | `INHERIT` (this process's variables), `ADD` (this process's variables with `environment` applied), `REPLACE` (only `environment`). Entries are `NAME=value`; under `ADD`, a bare `NAME` removes that variable. Names compare without case. |
| `input` | Bytes fed to the child's standard input, which is then closed. With no input the child sees the end of input at once. |

The child has no window. Standard output and error are read through overlapped pipes on a completion port, both at once, so a child writing a lot to both never stalls. `wait` takes a time limit in nanoseconds (`SPAWN_FOREVER` waits without one) and returns whether the child finished; a child is finished once it has exited and both streams are read to the end. `kill` ends it with exit code `SPAWN_KILLED_CODE` (255) and `killed` says so.

Several children can share one `os::spawn_hub`: `hub.pump ( nanoseconds )` moves every child on it along and returns whether any finished, and `hub.running ( )` counts the ones still going. Without a hub, a child gets its own. A hub owns a job object set to kill on close, and every child is placed in it before it runs, so closing the hub, or Lathe ending in any way, ends every child it started and their children too. A hub is used from one thread at a time and must outlive the children on it, or be closed first, which kills them.

`spawn_gone ( id, nanoseconds )` waits for a process id to end; tests use it to prove a grandchild did not outlive its parent.
