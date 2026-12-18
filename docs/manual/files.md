# Files

The file pieces of `src/os`. Their headers name no operating-system type; the Windows calls behind them are declared in `os/windows/files/files.h`, which also holds the shared helpers that turn engine paths into Windows paths and Windows error codes into `file_error`.

## Paths

Every path given to or returned by these calls is UTF-8 `stock::text` with forward slashes: `C:/Users/me/game/data.bin`. Relative paths resolve against the current folder. Inside the OS layer a path is made absolute, `.` and `..` are resolved, slashes become backslashes, and the `\\?\` (or `\\?\UNC\`) prefix is added, so paths longer than 260 characters work everywhere. Paths that come back (listings, known places) use forward slashes and never end in a slash, except a drive root like `C:/`.

A path that is empty, holds a letter below 32, or is not valid UTF-8 is refused with `BAD_PATH` before the system sees it.

## Path helpers

`stock/strings/paths/paths.h`. Plain text work on the engine's path form; they touch no disk and name no system. Only `path_normalize` accepts backslashes; the others expect forward slashes.

A path may start with a root: a drive or mount name with a slash (`C:/`, `game:/`), a lone slash (`/`), or a network share (`//server/share`). Such a path is absolute. A name and colon with no slash (`C:a`) is drive-relative and not absolute.

| Call | Gives |
| --- | --- |
| `path_join ( folder, name )` | `folder/name` with exactly one slash between; `name` alone when it is absolute or `folder` is empty. |
| `path_parent ( path )` | Everything before the last part: `a/b/c.txt` gives `a/b`, `C:/a` gives `C:/`, a root gives itself, a bare name gives nothing. |
| `path_name ( path )` | The last part: `c.txt`. A trailing slash is ignored. |
| `path_stem ( path )`, `path_extension ( path )` | The name split at its last dot: `rock.tar` and `gz` for `rock.tar.gz`. A leading dot (`.hidden`) or a trailing dot is not an extension. The extension has no dot. |
| `path_normalize ( path )` | Backslashes become slashes, repeated slashes collapse, `.` parts go, `..` removes the part before it. Under a root, `..` above the root is dropped; in a relative path it is kept (`../../b`). A trailing slash goes. A path that reduces to nothing is `.`. |
| `path_is_absolute ( path )` | Whether it starts with a root as above. |
| `path_relative_to ( path, base, out )` | The path written relative to the base (`../../x`), after normalizing both. False when the roots differ (drive letters compare in any case), one is absolute and the other not, or the base climbs above where the path starts. |

## Errors

Every call returns an `os::file_error`. Nothing crashes on a missing, locked or wrong-kind path.

| Error | Means |
| --- | --- |
| `NONE` | It worked. |
| `NOT_FOUND` | The file, folder or a folder on the way is missing. |
| `DENIED` | The system refused access (permissions, read-only). |
| `EXISTS` | The target is already there and replacing was not asked for. |
| `BUSY` | Another handle holds the file without sharing, or it is mapped. |
| `FULL` | The disk or quota is full. |
| `NOT_FILE` | A folder was given where a file was expected. |
| `NOT_FOLDER` | A file was given where a folder was expected. |
| `NOT_EMPTY` | A folder to remove still has contents. |
| `BAD_PATH` | The path is malformed (wildcards, bad UTF-8, control letters, too long for the system). |
| `BAD_REQUEST` | A negative offset or size, or data missing for a write. |
| `TOO_LARGE` | A whole-file load larger than a byte list can hold (2 GB). |
| `CLOSED` | The file object holds no open file. |
| `CANCELED` | The operation was canceled. |
| `NO_MEMORY` | The system ran out of memory. |
| `FAILED` | Anything else. |

`file_error_name ( error )` gives a short lowercase name for messages.

## Open files

`os/files/files/files.h`.

```cpp
os::file save;

if ( save.open ( "C:/game/save.bin", os::file_mode::WRITE ) == os::file_error::NONE )
	save.write ( data, size );
```

| Mode | Opens |
| --- | --- |
| `READ` | An existing file for reading. |
| `WRITE` | For reading and writing; creates the file or empties an existing one. |
| `UPDATE` | For reading and writing; creates the file or keeps an existing one as it is. |
| `CREATE` | For reading and writing; only a new file, `EXISTS` otherwise. |

| Share | Lets other handles |
| --- | --- |
| `USUAL` | Read, write and delete when this handle reads; only read when it writes. |
| `ALL` | Read, write and delete. |
| `READERS` | Read. |
| `NONE` | Nothing; any other open fails with `BUSY`. |

| Call | Does |
| --- | --- |
| `open ( path, mode, share )` | Opens; closes whatever the object held first. |
| `close ( )`, `is_open ( )` | The destructor closes too. A `file` moves but does not copy. |
| `read ( into, size, got )`, `write ( from, size )` | At the file's own position, which then moves. Reading at the end gives `got == 0` and `NONE`. |
| `read_at ( offset, into, size, got )`, `write_at ( offset, from, size, put )` | At an offset, without moving the position. Writing past the end grows the file with zeros. |
| `seek ( to )`, `position ( )` | Sets and reads the position. Seeking past the end is allowed. |
| `size ( out )`, `truncate ( size )` | Reads the size; sets it, shorter or longer. |
| `flush ( )` | Pushes written data to the disk. |

Reads and writes of any size are split into pieces of at most 1 GB.

## Whole files and facts

| Call | Does |
| --- | --- |
| `file_load ( path, bytes )` | Reads a whole file into a `stock::list < uint8_t >`. The list is empty on failure. |
| `file_save ( path, data, size )`, `file_save ( path, bytes )` | Creates or overwrites a file. |
| `file_replace ( path, data, size )`, `file_replace ( path, bytes )` | Writes a temporary file beside the target, flushes it, and renames it over the target in one step, so a crash leaves either the old or the new file, never half of one. The temporary file is removed when anything fails. |
| `file_look ( path, facts )` | `file_facts`: size, modified time (nanoseconds since 1970 UTC, like `os::calendar_now`), whether it is a folder, whether it is a link. Works on files held open without sharing. |
| `file_exists`, `file_is_folder` | True or false. |
| `file_size`, `file_modified` | One fact; `file_size` of a folder is `NOT_FILE`. |
| `file_remove ( path )` | Removes a file. A folder gives `NOT_FILE`. |
| `file_rename ( from, to, replace )` | Renames or moves a file or folder, across drives too. Without `replace` an existing target gives `EXISTS`. |
| `file_copy ( from, to, replace )` | Copies a file. |
| `file_forget ( path )` | Asks the system to drop its cached copy of a file, for cold-read measurements. |
| `handles_open ( )` | How many system handles the process holds; tests use it to prove nothing leaks. |

## Folders

`os/files/folders/folders.h`.

| Call | Does |
| --- | --- |
| `folder_create ( path )` | Makes a folder and every missing parent. An existing folder is fine; an existing file gives `NOT_FOLDER`. |
| `folder_remove ( path )` | Removes an empty folder; `NOT_EMPTY` otherwise. |
| `folder_remove_tree ( path )` | Removes a folder and everything in it. Links inside are removed, not followed. A drive root is refused. It keeps going past failures and returns the first. |
| `folder_list ( path, entries )` | The entries of one folder, without `.` and `..`, sorted by the bytes of their UTF-8 names. |
| `folder_walk ( path, entries )` | Every entry below a folder, names relative to it (`c/e/f.txt`), each folder right before its contents, siblings sorted. Links to folders are listed but not entered. |

A `folder_entry` has `name`, `size` (0 for folders), `modified`, `folder` and `link`.

## Memory maps

`os/files/mapping/mapping.h`.

```cpp
os::file_map view;

if ( view.open ( "C:/game/level.bin", os::map_mode::READ ) == os::file_error::NONE )
	use ( view.data, view.size );
```

| Call | Does |
| --- | --- |
| `file_map::open ( path, READ )` | Maps a whole existing file read-only. Other readers and read-only maps may open it; writers get `BUSY`. |
| `file_map::open ( path, WRITE, least )` | Maps a whole file read-write. With `least` above 0 a missing file is made and a shorter file grows to `least` bytes (the new bytes are zeros); with 0 the file must exist. A read map refuses a `least`. |
| `flush ( )` | Writes changed pages to the file and the file to the disk. |
| `close ( )` | Unmaps and closes; the destructor does the same. A `file_map` moves but does not copy. |

`data` and `size` describe the mapped bytes. An empty file maps with `data` null and `size` 0. While a map is open the file cannot be removed, overwritten or truncated (`BUSY`).

## Watching

`os/files/watching/watching.h`. Watches a folder and everything below it without blocking; the caller polls.

```cpp
os::folder_watch watch;
stock::list < os::watch_event > changes;

watch.start ( "C:/game/content" );

for ( ;; ) {

	watch.poll ( changes );

	for ( const os::watch_event& change : changes )
		reload ( change.path );

	changes.clear ( );

}
```

| Call | Does |
| --- | --- |
| `start ( path )` | Starts watching a folder tree. `NOT_FOUND` for a missing folder, `NOT_FOLDER` for a file. Starting again stops the old watch first. |
| `poll ( out )` | Takes what the system has reported, merges it, and appends the events that have settled to `out`. Never waits. `CLOSED` when not started; a system failure (the watched folder itself removed) is returned once. |
| `stop ( )` | Cancels and closes. The destructor does the same. |
| `settle` | Nanoseconds a path must stay quiet before its event is given out; 100 ms by default. |

A `watch_event` has `change` (`CREATED`, `CHANGED`, `REMOVED`, `RENAMED`, `OVERFLOW`), `path` relative to the watched folder with forward slashes (`sub/deeper/c.txt`), and `old_path` for a rename.

Events are merged per path until it settles, so one save gives one event:

| First | Then | Gives |
| --- | --- | --- |
| created | changed | created |
| created | removed | nothing |
| changed | changed | changed |
| removed | created | changed |
| renamed | changed | renamed |
| renamed | removed | removed, at the old path |

A rename away from a file created in the same burst counts as creating the new name, so the temporary-file-and-rename of `file_replace` (or any editor's safe save) gives one `CHANGED` for the target and nothing for the temporary file. Folders being touched because something inside them changed are not reported; only their own creation, removal and renames are. `OVERFLOW` (with an empty path) means the system lost track of changes and the caller should rescan.

## Async reads

`os::file_reader` (`src/os/files/reading`) reads many pieces of many files at once without a thread per read, for streaming content. On Windows it is an I/O completion port; nothing above the OS layer sees that.

```cpp
os::file_reader reader;
int32_t file = -1;
uint64_t ticket = 0;
os::read_result got;

reader.start ( );
reader.open ( path, file );
reader.queue ( file, offset, buffer, size, priority, ticket );

if ( reader.poll ( ticket, got ) )
	use ( buffer, got.got );
```

| Call | Does |
| --- | --- |
| `start ( in_flight )` | Starts the reader with up to `in_flight` reads running at once (default 32, at most 256) |
| `open ( path, file, uncached )` | Opens a file for reading and gives its number. `uncached` bypasses the system cache: then offsets, sizes and the buffer address must be multiples of 4,096. |
| `queue ( file, offset, into, size, priority, ticket )` | Queues a read into the caller's buffer and gives a ticket. The buffer must stay alive until the result is taken. |
| `poll ( ticket, result )` | True when the read is finished; the result is then taken and the ticket is spent. |
| `wait ( ticket, result, limit )` | Waits up to `limit` nanoseconds (or forever) |
| `cancel ( ticket )` | A waiting read finishes at once as `CANCELED`; a running one is asked to stop and finishes as `CANCELED` unless it was already done |
| `pump ( limit )` | Takes finished reads and starts waiting ones; `poll` and `wait` call it |
| `close ( file )` | `BUSY` while reads of the file are waiting or running |
| `stop ( )` | Cancels everything, waits for running reads and closes the files; the destructor does the same |

Waiting reads start highest priority first, then in the order they were queued. `result.got` is the bytes read, which is less than asked only at the end of the file; `result.order` counts finished reads, so a caller can tell what finished first. Reads larger than 1 GB are split into pieces.

## Known places

| Call | Gives |
| --- | --- |
| `folder_temp ( out )` | The system temp folder. |
| `folder_temp_make ( label, out )` | Makes a new, uniquely named folder in the temp folder (`label-process-serial-time`). Tests use it for everything they write. |
| `folder_current ( out )` | The current folder. |
| `program_path ( out )`, `folder_program ( out )` | The running program's path and its folder. |
| `folder_settings ( program, out )` | The per-user settings folder for a program (`%APPDATA%/program`). Only the path; it is not created. |

## Tests

`src/tests/files_tests`. Each test makes its own folder with `folder_temp_make` and removes it again. They cover reading, writing, offsets, truncating, saves, safe replaces, facts, renames, copies, missing files, files held open without sharing, folders where files are expected, closed files and bad requests, names with spaces and non-ASCII letters (`été and spaces/日本.txt`), paths longer than 260 characters, an unchanged handle count after many opens and failures, folder creation and removal, sorted listings, tree walks and the known places.

`src/tests/reading_tests` covers async reads: `reads_land_whole_at_their_offsets`, `reads_past_the_end_stop_short`, `bad_reads_are_refused`, `waiting_reads_go_by_priority_then_order`, `reads_can_be_canceled_waiting_or_running`, `many_small_reads_all_arrive`, `uncached_reads_need_aligned_pieces`, `readers_stop_with_reads_in_flight`.