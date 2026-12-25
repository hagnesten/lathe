# Building game code

Game code is C++ compiled by clang and linked by lld. Lathe does not ship either tool; it finds them on the machine and drives them. This page is for people writing game code: what Lathe needs, what `lathe doctor` checks and every message it can give, and how `lathe build` turns a module's files into a library.

## The tools

| Tool | File | Used for |
| --- | --- | --- |
| clang | `clang.exe` | Compiling each game `.cpp` file |
| lld | `lld-link.exe` | Linking a module into a DLL, or a shipped game into one executable |
| clang-cl | `clang-cl.exe` | Not needed; reported when present |

clang and lld must come from the same folder, so they are the same version.

Lathe's own compiler and linker, `lathe cc`, build every sample without either tool: pass `--compiler lathe` to `lathe build` or `lathe ship`, or put `compiler lathe` in the project ([compiler.md](compiler.md)). clang and lld stay the default while Lathe's compiler grows its optimizer and debug information.

## The SDK

The SDK, the headers your code includes and the editor's languages, is inside the program, so `lathe.exe` can be copied anywhere on its own. The first time it needs them, Lathe writes them to `sdk` in its settings folder, in a folder named after their contents, and checks them against that name. A `sdk` folder beside the program or in a folder above it is used instead if its version is the program's, which is how Lathe built from source uses the headers you are editing. A shipped game does not carry the SDK.

## Where Lathe looks

In this order; the first folder that holds both `clang.exe` and `lld-link.exe` is used.

| Order | Place |
| --- | --- |
| 1 | The folder given with `--llvm`, then its `bin` folder |
| 2 | The folder in the `LATHE_LLVM` environment variable, then its `bin` folder |
| 3 | Every Visual Studio install named by the installer's own records (`%ProgramData%/Microsoft/VisualStudio/Packages/_Instances/*/state.json`), in `VC/Tools/Llvm/x64/bin`, then `VC/Tools/Llvm/bin` |
| 4 | Visual Studio in its usual folders, `Program Files` and `Program Files (x86)`, `Microsoft Visual Studio/<year>/<edition>`, the same two folders inside |
| 5 | LLVM for Windows in `Program Files/LLVM/bin` and `Program Files (x86)/LLVM/bin` |
| 6 | Every folder on `PATH`, in order |

Lathe reads the installer's records itself; it does not run `vswhere`.

On Linux the tools are `clang` and `ld.lld`, looked for in the `--llvm` folder, then `LATHE_LLVM`, then every folder on `PATH` (separated by `:`). A module is built for `x86_64-unknown-linux-gnu` with `-fPIC` and linked by `ld.lld -shared -nostdlib` into `<module>.so`. Lathe maps the `.so` with its own loader, which applies the relocations such a module holds, opens the shared libraries it names from the module's own folder, and refuses a module that has `thread_local` variables.

## lathe doctor

```
lathe doctor [--llvm folder]
```

Finds the tools, runs each with `--version`, and prints what it found, every folder it looked in with what that folder held, and what to do. The exit code is 0 when the tools are found and answer, 1 otherwise.

| Message | Meaning and what to do |
| --- | --- |
| `Everything needed to build game code is here.` | Nothing to do. |
| `clang and lld were not found, so game code cannot be built.` | Install Visual Studio 2022 or later (any edition, Build Tools included) with the component "C++ Clang Compiler for Windows", or LLVM for Windows from llvm.org into its default folder, or set `LATHE_LLVM` to a folder that holds both tools. |
| `clang and lld were found but did not report their versions; they may be damaged.` | The files are there but did not run. Repair or reinstall the install they came from. |
| `clang but no lld` beside a folder | That folder has a compiler but no linker, so it is skipped. Usually a partial LLVM copy on `PATH`. |
| `lld but no clang` beside a folder | The reverse; also skipped. |

## Building a module

```
lathe build <module> <files...> [--out folder] [--release] [--verbose] [--llvm folder]
```

`code::build_module ( tools, request, result )` (`src/code/build/driver`) builds one module:

1. The module's files are read by the reflection generator. Problems there stop the build before clang runs.
2. The generated registration is written to `<folder>/<module>.generated.cpp`, only when its text changed, so an unchanged model never forces a compile.
3. Each `.cpp` file and the generated file is compiled to an object, up to eight at once.
4. The objects are linked into `<folder>/<module>.dll`, with `<module>.pdb` beside it when debug information is on.

The folder is `build/modules/debug` by default and `build/modules/release` with `--release`. Paths are made absolute first, so the generated file can include the module's headers from anywhere. A folder given in place of files brings every `.cpp` and header inside it, and becomes an include folder, so the module's files include each other as `parts/parts.h` from the module's own root (`code::build_gather_folder`).

A module is built freestanding: `-ffreestanding -nostdinc -fno-exceptions -fno-rtti -fno-threadsafe-statics -mno-stack-arg-probe`, no fused multiply-add contraction (`-ffp-contract=off`, so a module's math gives the same bits on every build), no `errno` from math (`-fno-math-errno`, so `sqrt` is the processor's instruction), C++20, warnings on, `-O0 -g -gcodeview` for development or `-O2 -flto` with `--release` and in a shipped game, and the SDK folder as the only include folder besides the module's own. The library is linked with `/dll /noentry /nodefaultlib`, so it imports nothing; the few functions the compiler may call by itself (`memset`, `memcpy`, `memmove`, `memcmp`, `_fltused`) are part of the generated file. Global variables must be set by constants: no code runs when a module loads except `lathe_module`, and game state belongs in the world.

With `-flto` the module is optimized as a whole when it is linked: a small function in one file is worked into the code that calls it from another, and code nothing uses is left out. A development build skips this, so a changed file is ready sooner. Lathe's own compiler does not optimize across files.

### Libraries from outside

A module can use a library that was not written for Lathe, such as a physics, speech or store library. Put a file named `outside.lines` in the module's folder and name the library's parts in it:

```
lathe libraries 1
include "../outside/speech/include"
link windows "../outside/speech/speech.lib"
ship windows "../outside/speech/speech.dll"
link linux "../outside/speech/libspeech.so"
ship linux "../outside/speech/libspeech.so"
```

| Line | Meaning |
| --- | --- |
| `include "folder"` | A folder with the library's headers |
| `link windows "file"`, `link linux "file"` | A file given to the linker on that system: a static library, or the import library of a shared one |
| `ship windows "file"`, `ship linux "file"` | A shared library the game needs while it runs. Each build puts it beside the module, and a shipped game carries it along |

Paths start at the module's folder. Lines for the other system are skipped, so one file serves both. A mistake or a missing file stops the build with a message that names the line. Both compilers read the file, and a changed library links the module again.

Include the library's header in a `.cpp` file of its own that does not include `lathe.h`, and give the rest of the game a few plain functions to call. Many libraries use the system's own headers, whose names can clash with Lathe's. A module whose file has `include` or `link` lines can include those headers; any other module cannot.

The module is still linked without a C runtime. A shared library brings its own, so prefer one when there is a choice. A static library that needs a runtime also needs that runtime's files named in `link` lines. On Linux a shared library is looked for beside the module first, then among the libraries the program has already loaded.

### Switches

`outside.lines` can also define names for the preprocessor, so one source holds a demo and the full game, or a cheat menu that never ships:

```
lathe libraries 1
define "MAX_PLAYERS=8"
define play "CHEATS"
define ship "STORE_BUILD"
define linux "SMALL_TEXTURES"
```

| Line | Where the name is defined |
| --- | --- |
| `define "NAME"` | Every build |
| `define play "NAME"` | While you play and in development builds |
| `define ship "NAME"` | In release builds and shipped games |
| `define windows "NAME"`, `define linux "NAME"` | Builds for that system |

A name is worth 1 unless a whole number follows it, as in `MAX_PLAYERS=8`. When a name is given twice, the last line that applies counts, so a general value can come first and an exception after it. Names that start with `LATHE` belong to the engine.

Use them in code as usual:

```cpp
#if defined ( CHEATS )

LATHE_SYSTEM ( )
void cheat_keys ( const lathe::input& input );

#endif
```

A component or system inside a branch that is not taken is left out of the module altogether. The code editor grays such branches out. Changing a switch builds the module again, also while the game is playing.

![The code editor with a system for testing in color and one for shipped games grayed out](../media/switches.png)

### Only what changed

Each object has two files beside it: clang's dependency list (`.o.d`) and a stamp holding a hash of the exact command (`.o.stamp`). An object is up to date when it exists, its stamp matches the command it would be built with now, and nothing it depends on, its source and every header it included, is newer. The library is linked again only when an object changed, it is missing, or its link command changed. Changing an option such as `--release` builds everything again. `--verbose` prints every command run.

### Your own editor and debugger

Every build also writes two files into the build folder, only when their text changes:

| File | For |
| --- | --- |
| `compile_commands.json` | Editors and tools that read the clang compilation database: each file with its folder, its object and the exact clang command |
| `<module>.vcxproj` | Visual Studio: a makefile project whose build runs `lathe build` with the same files and folder, lists the module's files, and gives the SDK and the module's include folders and `LATHE_MODULE=1` to the editor's code help. Its id comes from the module's name, so it stays the same from build to build. Its debugger settings start the windowed `lathe.exe` with `--editor` and the project, or the module and scene, the build was asked for, so F5 opens the editor on the game under the debugger |
| `<folder>.sln` | A solution named after the build folder, holding the project in Debug for x64, so the game opens in Visual Studio with a double click |
| `<folder>.code-workspace` | Visual Studio Code: a workspace on the folder that holds the module's sources. Its build task runs `lathe build` with the same files, F5 builds and then starts the editor under the debugger, and code help reads `compile_commands.json`. It needs Microsoft's C/C++ extension, or clangd for code help alone |

The library is linked with debug information next to it, so Visual Studio's debugger can step through a module that the game has loaded. The editor's Open in code editor opens the solution or the workspace ([workshop.md](editor.md#code-in-visual-studio)).

### Messages

clang's and lld's messages come back as problems with file, line, column, level (error, warning or note) and text, the same as the generator's, so the editor and `lathe build` show them the same way:

```
C:/game/game.cpp:5:12: error: use of undeclared identifier 'undefined_thing'
lld-link: error: undefined symbol: void __cdecl game::helper(void)
```