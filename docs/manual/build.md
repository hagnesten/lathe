# Building game code

Game code is C++ compiled by clang and linked by lld. Lathe does not ship either tool; it finds them on the machine and drives them. This page is for people writing game code: what Lathe needs, what `lathe doctor` checks, and every message it can give.

## The tools

| Tool | File | Used for |
| --- | --- | --- |
| clang | `clang.exe` | Compiling each game `.cpp` file |
| lld | `lld-link.exe` | Linking a module into a DLL, or a shipped game into one executable |
| clang-cl | `clang-cl.exe` | Not needed; reported when present |

clang and lld must come from the same folder, so they are the same version.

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