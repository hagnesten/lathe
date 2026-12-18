# Live code

`src/code/live` changes a game's code while it runs. The world's data never leaves the engine, so a swap keeps every entity, resource and stored text; only the functions change. The design is in [design/code.md](../design/code.md#live-code).

## A session

```
code::live_session live;

code::live_start ( live, game, plan );
int32_t module = code::live_add ( live, tools, request, made );
```

`live_add` builds a module ([build.md](build.md#building-a-module)), loads it ([sdk.md](sdk.md#loading-a-module)) and registers its types and systems in the world and the schedule. A session can hold several modules; they register in the order they were added. Systems the engine added to the schedule itself are kept through every swap.

## Swapping

`live_update ( live, tools, module, made, swapped )` builds the module again. When the build fails, the running code keeps running and `made.report` holds clang's messages. When nothing changed, nothing happens. When the library changed, `live_swap` runs at the tick boundary:

1. The new library is loaded under a fresh name beside the old one.
2. The world is written to its binary form ([world.md](world.md)), which is also the snapshot to roll back to.
3. The schedule and the world are started again, the engine's systems are added back, and every module registers again, the changed one from its new library.
4. The world is read back. Types are matched by name; a type whose layout changed is converted field by field: a new field takes its default, a removed field is dropped, a field marked `[[lathe::was ( old_name )]]` takes the old field's value, and numbers convert between kinds. Types the new code no longer declares are dropped with their data.
5. The schedule is built. Systems ordered in a circle, or anything else that stops registration, refuse the swap: the old code is registered again over the same snapshot and keeps running, and `live.problem` says why.

Entity ids, the tick number, resources and the store come through unchanged.

## Settling

After a swap the session is settling: the old library stays loaded until the first tick with the new code has run. Then `live_settle ( live, keep )` either lets the old library go, or, when the tick failed a check, rolls back: the world returns to the snapshot from before the swap and the old code is registered again. One tick is lost; nothing else is.

`live_finite ( world, where )` (`src/code/live/checks`) is the check the engine runs: every `float` and `double` in every component and resource, records included, must be finite. A division by zero in new code is caught on its first tick, and `where` names the type.

Module state that must survive a swap belongs in resources; a module's own globals start over with each library.

## Watching

`code::watch_start ( watch, tools, request, folder )` (`src/code/live/watch`) starts a thread that looks at the module's folder five times a second: the names, sizes and change times of its files. When they change it builds the module on that thread, so the game never waits for clang. The game asks with `watch_take` at a tick boundary; a finished build hands back whether it built, the library and its messages. The game swaps, then calls `watch_done`, and only then may the next build start, so a library is never rewritten while it is being loaded.

## Drawing to a window

`code::screen_output ( screen, output )` (`src/code/live/screen`) points a host's output at a canvas: SDK shapes become canvas shapes, lines and transforms pass through, and text is laid out in the given face and placed by its alignment.

## Tests

`live_swaps_code_and_keeps_state`, `live_converts_changed_components`, `live_rolls_back_a_bad_first_tick`, `live_keeps_running_code_when_a_build_fails`, `live_refuses_a_swap_that_cannot_schedule`, `live_watch_builds_changes_in_the_background`, and the whole loop on a real game: `ember_modules_change_while_running` ([samples.md](samples.md#ember-as-modules)).