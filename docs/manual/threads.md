# Threads

The thread pieces of `src/os`. Their headers name no operating-system type, so the rest of the engine uses them as they are; the Windows calls behind them are declared in `os/windows/threads/threads.h`.

Every limit is in nanoseconds. A negative limit (`THREADS_FOREVER`, `LOCKS_FOREVER`, `EVENTS_FOREVER`, `ADDRESS_WAIT_FOREVER`) waits without end. Windows counts waits in milliseconds, so a limit is rounded up to the next millisecond.

## Threads

`os/threading/threads/threads.h`.

```cpp
os::thread worker;
os::thread_settings how;

how.name = "lathe loader";
how.stack_size = 1048576;
how.priority = os::thread_priority::LOW;
how.core = 3;
worker.start ( entry, &state, how );
worker.join ( );
```

| Call | Does |
| --- | --- |
| `thread::start ( entry, given, how )` | Starts a thread that calls `entry ( given )`. False when the thread object is already running or the system refuses. |
| `thread::join ( limit )` | Waits for the thread to end. False when the limit passes first; the thread is then still running and can be joined again. |
| `thread::forget ( )` | Lets go of a thread without waiting for it. |
| `thread::started ( )` | True from a successful `start` until `join` or `forget`. |
| `thread_id ( )` | The calling thread's id. Ids are unique among threads that are alive together. |
| `thread_yield ( )` | Gives the rest of the time slice to another ready thread. |
| `thread_priority_set ( priority )`, `thread_priority_now ( )` | `LOWEST`, `LOW`, `NORMAL`, `HIGH`, `HIGHEST` for the calling thread. |
| `thread_pin ( core )`, `thread_core ( )` | Keep the calling thread on one logical processor (0 to 63); read which one it is on. |
| `thread_name_set ( name )`, `thread_name ( )` | The name debuggers and profilers show. UTF-8, at most 63 bytes through `thread_settings`. |
| `thread_stack_size ( )`, `thread_stack_left ( )` | The size of the calling thread's stack and how much of it is still below the current frame. |

`thread_settings`: `name` (default `"lathe"`), `stack_size` in bytes (0 means the program's own, 8 MB), `priority`, and `core` (-1 means not pinned). The name, priority and pin are in place before `entry` runs.

A `thread` is a handle and an id. It does not join itself when it goes out of scope; call `join` or `forget`.

## Locks

`os/threading/locks/locks.h`. All three are one pointer wide, need no setup and no teardown, and start unlocked when zeroed, so they can sit in a constant-initialized global.

| Type | Calls | Use |
| --- | --- | --- |
| `lock` | `take`, `try_take`, `give` | One holder at a time. Not recursive: taking a lock twice on one thread hangs. |
| `shared_lock` | `take`, `try_take`, `give`, `take_shared`, `try_take_shared`, `give_shared` | Any number of readers or one writer. |
| `signal` | `wait ( lock, limit )`, `wake_one`, `wake_all` | Sleep until another thread says a condition changed. |

`lock_hold`, `write_hold` and `read_hold` take in their constructor and give in their destructor.

`signal::wait` gives the lock up while it sleeps and holds it again when it returns. It returns false when the limit passed. A wait can also return without a wake, so always wait in a loop on the condition itself:

```cpp
os::lock_hold hold ( guard );

while ( queue.empty ( ) )
	changed.wait ( guard );
```

For a lock held for a handful of instructions, `stock::spin` in `stock/threading/atomic/atomic.h` never enters the system.

## Address wait

`os/threading/address_wait/address_wait.h`. The building block under the events below and under the job system's idle workers.

| Call | Does |
| --- | --- |
| `address_wait ( word, expected, limit )` | Sleeps while `word` still holds `expected`. Returns at once when it already holds something else. False when the limit passed. |
| `address_wake_one ( word )` | Wakes one thread sleeping on `word`. |
| `address_wake_all ( word )` | Wakes every thread sleeping on `word`. |

`word` is a `stock::atomic < uint32_t >`. The check of the value and going to sleep are one step, so a wake sent after the value changed is never missed: change the value first, then wake. A wait can return without a wake; loop on the value.

## Semaphore and events

`os/threading/events/events.h`. Written on the address wait; each is two 32-bit words, needs no setup, and starts empty or unset when zeroed.

| Type | Calls | Behavior |
| --- | --- | --- |
| `semaphore` | `give ( amount )`, `take ( limit )`, `try_take ( )` | Counts permits. `take` sleeps until there is one. |
| `once_event` | `set`, `reset`, `is_set`, `wait ( limit )` | One `set` releases every waiter and the event stays set, so later waits pass at once. |
| `auto_event` | `set`, `wait ( limit )` | Each `set` lets exactly one waiter through, now or later. Sets with nobody waiting do not add up. |

`take` and `wait` return false when the limit passed. A limit of 0 never sleeps.

`set` and `give` touch the object after they change it, so the object must outlive the call: do not let a waiter that owns the event free it the moment it wakes.

`wait_deadline ( limit )` and `wait_left ( deadline, left )` turn a limit into a point in time and back, for loops that wait more than once.

## Per-thread storage

`os/threading/thread_storage/thread_storage.h`. Every thread has one `os::thread_block`:

| Field | Holds |
| --- | --- |
| `id` | The thread's id. |
| `index` | A small index the engine gives the thread (a job worker's number), -1 until set. |
| `scratch` | The thread's scratch arena. |
| `memory` | Kept for the allocator's per-thread cache. |
| `worker`, `fiber` | Kept for the job system. |
| `ending` | True once the thread has begun to end. |

`thread_block_now ( )` returns the calling thread's block. The fields are plain pointers so that `host` does not need to know the types above it; the system that owns a field casts it.

### The mechanism

The block is an ordinary `thread_local` variable, `os::thread_block_here`. There is no runtime library, so `thread_storage.cpp` supplies what the compiler and the Windows loader expect from one:

| Symbol | Role |
| --- | --- |
| `_tls_start`, `_tls_end` | Mark the ends of the `.tls` section. The compiler places the starting bytes of every `thread_local` variable between them. |
| `_tls_index` | The loader writes this program's slot number here; compiled code reads it on every access. |
| `_tls_used` | The directory the loader reads: where the starting bytes are, where to write the index, and which functions to call when threads start and end. The linker points the program's header at it. |
| `thread_storage_callbacks` | The call list in that directory: one function, `thread_storage_callback`. |

With these in place the loader gives every thread its own copy of the starting bytes before the thread runs any code, whoever created it. Reading a `thread_local` variable is three instructions.

Rules that follow from having no runtime library:

- A `thread_local` variable must be `constinit` and must not need a destructor. Nothing runs constructors or destructors per thread.
- Its alignment must be 16 or less.
- Prefer a field in `thread_block` to a new `thread_local` variable, so there is one place to look.
- Code that can be moved to another thread while it waits (a job on a fiber) must call `thread_block_now ( )` again after every wait and must not keep the reference across one. The function is never inlined for that reason.

### When a thread ends

`thread_end_hook_add ( hook )` registers a function that is called on every thread as it ends, with that thread's block; `thread_end_hook_remove` takes it out. At most 8 hooks. They run in the reverse of the order they were added, before `join` on that thread returns.

A hook runs for every thread in the process, also threads the system created, and does not run for threads that are still alive when the process exits.