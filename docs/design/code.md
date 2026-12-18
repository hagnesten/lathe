# Game code

Game code is the developer's C++. It is compiled to native code by clang, loaded as modules, and reloaded while the game runs. `src/code` holds the tools that make that work; `sdk/lathe.h` is what game code sees.

## What a developer writes

```cpp
#include "lathe.h"

struct [[lathe::component]] mover {
	float speed = 4;
};

[[lathe::system ( tick )]]
void move_things ( lathe::query < lathe::position&, const mover& > things, const lathe::input& input, const lathe::tick& now ) {
	for ( auto [ at, how ] : things )
		at.value += input.move * how.speed * now.step;
}
```

| Attribute | On | Meaning |
| --- | --- | --- |
| `[[lathe::component]]` | struct | Tick state stored per entity. `( frame )` makes it presentation state; `( interpolated )` keeps last tick's value for blending. |
| `[[lathe::tag]]` | empty struct | A marker with no data |
| `[[lathe::resource]]` | struct | One per world |
| `[[lathe::event]]` | struct | A message type |
| `[[lathe::system ( phase )]]` | function | Runs every phase step. Options: `before ( name )`, `after ( name )`, `parallel`. |
| `[[lathe::behavior]]` | struct with `start`, `tick`, `stop` | Per-entity code in the style of other engines; turned into a system |
| `[[lathe::startup]]` | function | Runs once when a world is made |
| `[[lathe::enum]]` | enum | Members get names for the inspector and for files |
| Field attributes | members | `range ( 0, 1 )`, `unit ( "m" )`, `tip ( "..." )`, `hidden`, `replicated`, `saved ( false )`, `was ( "old_name" )` |

System parameters say what the system touches. `query < a&, const b& >` reads `b` and writes `a`; `const resource&` reads and `resource&` writes; `events < e >` reads, `emit < e >` writes; `commands` records structural changes. Filters go in the query: `with < t >`, `without < t >`, `changed < t >`. Nothing else in the world is reachable from a system, which is what lets the scheduler run systems on every core without the developer writing thread code.

Component rules, checked by the generator with a message that says what to change: trivially copyable; fields are scalars, the SDK's math types, enums, fixed arrays, other reflected structs, `lathe::entity` links, `lathe::text` and `lathe::buffer < type >` handles, and `lathe::asset < kind >` handles. No pointers, no references, no virtual functions.

## The SDK

`sdk/lathe.h` includes nothing from the system or the standard library. It holds the attribute-facing types (`query`, `commands`, `events`, `entity`, handles), the math types, small containers and text helpers, and one table of function pointers, `lathe::engine`, through which a module calls the engine. Loops over component arrays are inline code in the header and never go through the table; only structural operations do.

A module can turn the standard library on for itself (`std = on` in its settings). It then loses the fast build and the same-bits promise for its own code.

## Modules

A game is a list of modules in its project file. A module is a folder of `.cpp` and `.h` files.

| Build | Form |
| --- | --- |
| Development | Each module is a DLL exporting one function, `lathe_module`, which registers its types and systems. The editor loads modules and can reload them. |
| Shipped | Every module and the engine are linked into one executable with whole-program optimization. The same registration functions are called directly. |

## The reflection generator

`src/code/reflect` reads a module's sources with Lathe's own reader for the declaration subset of C++: preprocessor lines for includes, namespaces, attributes, struct and enum definitions, member declarations with default values, and function signatures including template arguments. It does not need to understand function bodies; it skips balanced braces.

It writes `<module>.generated.cpp` with: type records (names, sizes, field tables, layout hashes, data ranges), enum tables, system records (phase, access sets, order), glue that builds each system's queries and calls the function, behavior wrappers, and the `lathe_module` function. It also writes `<module>.types.lines`, the same facts as data, for the editor and for tools.

Checks it makes: the component rules; the two-clocks table from [world.md](world.md); unknown attribute names (with a suggestion); two types or systems with one name; an order constraint that names nothing.

## The build driver

`src/code/build`, run as `lathe build` or from the editor.

| Step | Detail |
| --- | --- |
| Find tools | clang and lld from Visual Studio's LLVM component or the path. `lathe doctor` reports what is missing and where it looked. |
| Plan | Which files changed, by content hash and by the hashes of what they include; which modules depend on which |
| Generate | Run the reflection generator on changed modules |
| Compile | One clang process per changed file, as many at once as there are cores, against a precompiled `lathe.h`. Flags: freestanding, no exceptions, no RTTI, no contraction, no fast-math; debug information in development. |
| Link | One DLL per changed module with lld. Shipped: everything into one executable, no debug information. |
| Report | Errors and warnings as records (file, line, column, text) for the editor, the console and MCP |

It also writes `compile_commands.json` and a Visual Studio project for the game, so developers use their own editor and debugger.

Budget, held as a test on a generated 50,000-line project: a one-file change is built, loaded and running in under one second.

## Live code

`src/code/live`. On a source change: build; if it fails, keep running the old code and show the errors. If it succeeds, at the next tick boundary: load the new DLL under a fresh name; register its types; for every type whose layout hash changed, convert the stored data field by field by name (new fields take their default, removed fields are dropped, `was` names are honored); rebuild the schedule with the new system functions; unload the old DLL. The world's data never leaves the engine, so nothing is lost. Module state that must survive belongs in resources.

A snapshot is taken before the swap. If the first tick with the new code fails a check, the world rolls back to it and the old module is restored.

## Folders

| Folder | Holds |
| --- | --- |
| `sdk` | `lathe.h` and the headers it is built from |
| `src/code/reflect` | The C++ declaration reader and the generator |
| `src/code/build` | Tool finding, planning, compiling, linking, reports, project files |
| `src/code/loader` | Loading and unloading modules, the engine function table |
| `src/code/live` | Watching, swapping, data conversion, rollback on failure |
