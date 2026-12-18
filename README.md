# Lathe

A game engine and editor written from scratch in C++. 2D and 3D share one scene, game code is native C++ that reloads while the game runs, and every editor action is also an MCP tool.

No runtime library, no standard headers and no third-party code: memory, containers, text, math, the renderer, physics, sound, networking and the tools are all written here.

## State

Early. The build is Windows only for now; other systems come after the engine works on Windows. What exists today is listed in [docs/coverage.md](docs/coverage.md), and the order of work is in [docs/roadmap.md](docs/roadmap.md).

| Part | State |
| --- | --- |
| Stock, Lathe's own standard library (memory, lists, text, UTF-8, writer, checksums, hashes, scalar math) | Working, tested |
| OS layer for Windows (console, clock, pages, process, threads, sound device) | Working, tested |
| Jobs (work-stealing pool, parallel loops, task graph) | Working, tested |
| Self-test runner | Working |
| Everything else | Not started |

## Build

Visual Studio 2022 with the ClangCL toolset.

```
msbuild lathe.vcxproj /p:Configuration=Debug /p:Platform=x64
msbuild lathe.vcxproj /p:Configuration=Release /p:Platform=x64
```

The result is `build\debug\windows\lathe.exe` or `build\release\windows\lathe.exe`. Release builds have no debug information.

## Run

```
lathe --self-test
lathe --self-test --only list
lathe --measure jobs
lathe --version
```

`--self-test` runs every test and prints one line per test, then a count. `--only` runs the tests whose name contains the given text. Each test is also checked for memory it left behind. `--measure jobs` times the job system with 1 to 16 workers.

## Docs

- [docs/roadmap.md](docs/roadmap.md): the stages and where the work is.
- [docs/coverage.md](docs/coverage.md): every planned feature, its state and the test that proves it.
- [docs/parity.md](docs/parity.md): every feature area of Unity 6 and Unreal Engine 5 with Lathe's answer and state.
- [docs/manual/stock.md](docs/manual/stock.md): stock, the standard library.
- [docs/manual/os.md](docs/manual/os.md): the OS layer.
- [docs/manual/math.md](docs/manual/math.md): the math library and the engine's axis, matrix and unit conventions.
- [docs/manual/tests.md](docs/manual/tests.md): how tests are written and run.
- [docs/manual/codecs.md](docs/manual/codecs.md): checksums, hashes, base64, hex and compression.
- [docs/manual/threads.md](docs/manual/threads.md): threads, locks, events and per-thread storage.
- [docs/manual/jobs.md](docs/manual/jobs.md): the job pool, parallel loops and the task graph.
