# Simulation

A game's systems run on a fixed tick: each tick advances the world by the same step, so the same inputs give the same world, bit for bit, on Windows and Linux, in Debug and Release. That is what makes snapshots, rewind, replays and networked play exact. How fast the ticks come is the project's choice.

## Tick rate

![The Project page of the Settings view: name, scene, code, controls, window size and compiler, then the tick rate, catch-up and speed](../media/settings-project.png)

The tick rate is how many ticks run each second, from 1 to 1000; 60 by default. A slow strategy game can tick 10 or 20 times a second and spend the saved time on more units; a competitive shooter ticks 64 or 128 times a second so movement and hits are finer.

| Setting | Default | Meaning |
| --- | --- | --- |
| `tick_rate` | 60 | Ticks a second. Each tick's step is 1 / rate seconds |
| `catch_up` | 5 | The most ticks one frame runs when frames come late, from 1 to 120. Past that the game slows down instead of freezing to catch up |
| `frames` | screen | Frames a second the shipped game draws at most: `screen` keeps to the rate of the screen the window is on, `unlimited` draws as fast as the graphics card can, or a whole number up to 1000. Ticks are not touched by it |
| `speed` | 1 | How fast play runs against the clock, from 0.01 to 100. 0.5 is half speed. The step stays the same, so slow motion plays the same game, tick for tick |
| `smooth` | on | Draw between the last two ticks ([below](#drawing-between-ticks)) |
| `sub_tick` | on | Keep the moment inside the tick at which input changed ([below](#sub-tick-input)) |
| `by_sound` | off | Take the time from the sound device, for games played to music ([sound.md](sound.md#ticks-from-the-sound)) |
| `changes` | 16 | The most input changes one tick keeps, from 1 to 32 |
| `seed` | 1 | What [random numbers](#random-numbers) follow from: a whole number from 1, or `new` for another one at every start |
| `posed_joints` | 0 | The most joints posed in a tick over all characters; far characters with a `pace_3d` wait longer to keep to it ([animation.md](animation.md#crowds-and-budgets)). 0 is no limit |
| `stencils` | 16 | The most [stencils](play.md#stencils) one 2D view draws, from 0 to 256; past them the rest cut nothing and the log names them |
| `picture_budget` | 0 | The most MB that pictures of materials take [on the graphics card](play.md#pictures-within-a-budget), from 0 to 65536. 0 is no limit |
| `model_budget` | 0 | The most MB that models take [on the graphics card](play.md#models-within-a-budget), from 0 to 65536. 0 is no limit |
| `picture_pages` | on | Keep small pictures on [shared pages](play.md#how-it-is-drawn), so sprites draw in fewer calls |
| `tight_sprites` | on | Leave the [clear parts around a sprite](play.md#how-it-is-drawn) undrawn |
| `card_culling` | on | Let the graphics card leave out what is out of view, too small or [behind something](play.md#detail-of-far-models) |
| `shadow_culling` | on | Leave out of shadow pictures [what throws no shadow into view](play.md#lamps-and-shadows-nobody-sees) |
| `lamp_culling` | on | Leave out lamps that [reach nothing in view](play.md#lamps-and-shadows-nobody-sees) |
| `lamp_fading` | on | Fade out lamps whose whole reach is [a few pixels wide](play.md#lamps-and-shadows-nobody-sees) |
| `depth_first` | on | Find what is seen [before lighting it](play.md#lighting-only-what-is-seen), where lamps make that pay |
| `triangle_ledger` | off | Note which triangle each pixel shows and [light it once](play.md#lighting-only-what-is-seen) |
| `shared_materials` | on | Draw things of many materials [with one command](play.md#materials-from-one-table) |
| `shadow_keeping` | on | Keep what stands still in shadow pictures and draw [only what moves](play.md#shadows-that-stand-still) |
| `flakes` | on | Draw models that were [split into flakes](play.md#very-dense-models) part by part |
| `own_rays` | on | Trace the rays of [bounced light](play.md#bounced-light) in plain shaders where a graphics card has nothing for it |
| `own_rays_all` | off | Do the same for mirrors, creases and traced shadows, which takes longer |
| `card_rays` | on | Trace with what the graphics card has for it; off traces as if it had nothing |
| `lamp_crowds` | on | Let every lamp with `traced` send rays, not only the three nearest: all others share three rays in each pixel |
| `far_pictures` | on | Draw far models that ask for it [as pictures of themselves](play.md#pictures-of-far-models) |
| `keep` | 10 | Seconds an asset stays loaded after the game drops it ([loading ahead](scripting.md#loading-files-ahead)), from 0 to 86400 |

Change them on the Project page of the Settings view (`settings_show page=project`), or with `project_set field=tick_rate value=128` from the console, `lathe do` or MCP. They are kept in the project file as one line, written only when something differs from the defaults:

```
simulation rate 128 catch_up 5 speed 1.0 smooth 1 sub_tick 1 changes 16 seed 1
```

In the file, `seed 0` stands for `new`.

The editor uses them from the next Play, and `lathe ship` copies them into the shipped game's `.game` file, so a shipped game runs at the rate it was made at.

## Reading the rate in game code

The `tick` resource holds the step in seconds, the tick number and the rate:

```cpp
[[lathe::system ( tick )]]
void fall ( lathe::query < lathe::position&, const falling& > things, const lathe::tick& now ) {

	for ( auto [ at, how ] : things )
		at.value.y -= how.speed * now.step;

}
```

Systems that multiply by `now.step` keep real time at any rate. The engine's own systems (physics, animation, navigation, particles) all do. Physics also has its own solver substeps inside each tick, set in the physics settings resource ([physics.md](physics.md)).

## Which entity a row belongs to

Name `lathe::entity` in a query to get the entity of each row beside its components, at any place in the list. It is what `commands`, `random` and most events take:

```cpp
[[lathe::system ( tick )]]
void burn_out ( lathe::query < lathe::entity, torch& > torches, const lathe::tick& now, lathe::commands make ) {

	for ( auto [ who, one ] : torches ) {

		one.left -= static_cast < float > ( now.step );

		if ( one.left <= 0.0f )
			make.destroy ( who );

	}

}
```

A query still names at least one component or tag, which says what entities it goes through.

## Seeing the order

![The System Order view: the systems of each phase under a bar, with a mark for whose they are, the step they run on and what they start after](../media/system-order.png)

Window > Debug > System Order (`view_show view=order`) lists every system under the phase it runs in, in the order they run. A code mark in the accent color is one of the game's own systems and a gear is one of Lathe's. The bar beside each shows which step of the phase it runs on: systems whose bars line up share nothing and can run at the same time on different cores. "Starts after" names only the systems it waits for directly. Click a system to see everything it waits for and why, such as "writes what this uses: position", and click a phase to fold it. A system that names no component or resource runs alone, so everything after it waits, and naming what it uses is the way to let others run beside it. A system named in `before` or `after` that shares nothing keeps its place in the order without anyone waiting. A system of [one scene](scripting.md#code-for-one-scene) shows that scene at the end of its row, and the row is gray while the scene is not open.

## When a component comes or goes

A system that names `lathe::gained < type >` or `lathe::lost < type >` is told which entities got a component or tag, or no longer have it:

```cpp
[[lathe::system ( tick )]]
void mourn ( lathe::lost < health > gone, lathe::sounds out, score& total ) {

	for ( const auto& one : gone ) {

		total.fallen += one.was.team == RED ? 1 : 0;
		out.play ( "sounds/fall.wav" );

	}

}
```

`one.who` is the entity. `lost` also has `one.was`, the component with the values it had last; texts and buffers in it are empty. It does not matter how the change came about: a command, a pattern placed, an entity made or destroyed with everything under it, or a server's snapshot arriving at a client.

- Each system has a list of its own, holding everything since the system last ran. So nothing is told twice or missed, not even in a system that [runs every few ticks](#systems-at-their-own-rate).
- What a tick system does with `commands` happens after its phase, so another system of the same phase is told in the next tick.
- An entity can be gone again by the time it is told of. Look it up in a query before changing it.
- What the scene holds when the game starts is not told, only what comes later. A `start` flag in a resource, or a tag you add once an entity is set up, covers both.
- The lists are part of the world, so rewinding, replays and saved games tell the same again. Only systems of the tick phases can ask, since a frame has no fixed place among the ticks. While a system is turned off its list stays empty.

## Doing something later

An event can be sent now and arrive after a time. A grenade that goes off three seconds after it was thrown needs no counter of its own:

```cpp
[[lathe::system ( tick )]]
void throw_grenades ( lathe::events < thrown > throws, lathe::emit < explosion > explode ) {

	for ( const thrown& one : throws )
		explode.after ( 3.0, { one.grenade }, one.grenade );

}

[[lathe::system ( tick )]]
void pick_up_grenades ( lathe::events < picked_up > picks, lathe::emit < explosion > explode ) {

	for ( const picked_up& one : picks )
		explode.forget ( one.grenade );

}
```

The last value of `after` is the entity the event is about. If that entity is gone when the time comes, the event is not sent. Leave it out for an event that is about nothing in particular. `forget` drops the waiting events of its type for one entity, or all of them when no entity is given.

- The time is game time: it stands still while the game is paused and runs slower in slow motion.
- The event arrives in a `tick` phase, on the first tick at or after the time asked for. Any time above 0 waits at least one tick, and 0 or less sends the event like a plain call.
- Waiting events are part of the world, so saved games, rewinding and replays keep them.

![A pier at night with a row of lamps, the nearer ones lit and the farther ones still dark](../media/later.png)

One press of a switch lights these lamps one after another. It sends an event for each lamp, half a second later than the one before.

## Pausing and slowing the game

A game changes its own speed through the `flow` resource. `speed` multiplies the project's: 0.25 is slow motion, 2 is twice as fast. A tick keeps its length, there are only fewer or more of them a second, so slow motion plays the same game and a replay of it gives the same world.

Setting `paused` to anything but 0 stops the game from the next tick on. Ticks go on, but only the systems marked `always` run in them; physics, animation and every other system stand still. `frame` and `draw` systems run as before, so the menu is drawn, and an `always` system hears the button that ends the pause:

```cpp
[[lathe::system ( before_tick, always )]]
void pause_game ( const lathe::input& given, lathe::flow& game ) {

	if ( ( given.pressed & PAUSE ) != 0 )
		game.paused = game.paused == 0;

}
```

- The tick that sets `paused` is finished first, so a pause never cuts a tick in half.
- Paused ticks are counted and kept with their input, so replays and rewinding hold the pause too.
- While paused, ticks come at the project's own speed, so a menu opened in slow motion answers at once.
- A `speed` of 0 or less counts as 1; to stop, pause. Together with the project's, the speed stays between 0.01 and 100.

In a networked game the server decides. Clients get `flow` with every snapshot, stand still in the same ticks and follow the server's clock, so a pause or slow motion looks the same for everybody and nothing is sent twice while it lasts. What a client's own code writes to `flow` is put back, so `pause_game` above has no effect there. Let the player ask with an event and let the server's code answer. In a header:

```cpp
struct [[lathe::event ( to_server )]] ask_pause { int32_t sender = -1; };
```

and in the code:

```cpp
[[lathe::system ( tick, always )]]
void want_pause ( const lathe::input& given, const lathe::network& net, lathe::emit < ask_pause > ask ) {

	if ( net.slot >= 0 && ( given.pressed & PAUSE ) != 0 )
		ask ( { } );

}

[[lathe::system ( tick, always )]]
void answer_pause ( lathe::events < ask_pause > asked, const lathe::network& net, lathe::flow& game ) {

	for ( const ask_pause& one : asked )
		if ( net.role == lathe::NETWORK_SERVER && one.sender == 0 )
			game.paused = game.paused == 0;

}
```

Here only the first player may pause.

The [Systems list](#systems-at-their-own-rate) says which systems run paused or not.

## Writing to the log

A system that takes a `lathe::report` can say what it does. It works in every phase and does not keep the system from running beside others:

```cpp
[[lathe::system ( tick )]]
void collect ( lathe::query < const lathe::position&, const coin& > coins, purse& held, lathe::report log );

void game::collect ( lathe::query < const lathe::position&, const coin& > coins, purse& held, lathe::report log ) {

	log.note ( "picked up {} of {}", held.count, held.all );

	if ( held.count > held.all )
		log.fault ( "more coins than the level has" );

}
```

There are four levels: `detail`, `note`, `warning` and `fault`. Each `{}` takes the next value: a number, a truth value, words, a text field, a vector, a color, a rotation or an entity, which is written by its name when it has one. A value with no `{}` follows the words, and `{{` and `}}` write a brace.

### Checks

`check` says whether something that must be true is, and writes an error when it is not. It returns the answer, so the system can carry on safely:

```cpp
if ( !log.check ( held.count <= held.all, "{} coins, but the level has {}", held.count, held.all ) )
	held.count = held.all;
```

The line names the file and the line of the check, and a double click on it in the Log opens the code there. The game goes on. A check that fails many times in a tick, for one entity after another, is one line with the values of the first and how often it failed. With Pause on errors on the Log's bar, or `play_log_pause on=on`, the game pauses after a tick with an error, with the world as that tick left it, and `play_step` stops there too.

![The water of a pier has reached its planks: the check failed 26 times in tick 169 and paused the game](../media/log.png)

Checks work the same in a shipped game, where the line names the file without the folders of the computer it was built on. The words and values are only put together when a check fails.

Every line keeps its tick and the system that wrote it. Lines of one tick stand in the order of the systems, so the log reads the same on one core as on sixteen. A tick is told the first time it runs: going back and forward again, a prediction the server corrects and a press answered before its tick do not repeat its lines. Playing on from an earlier tick lets go of the lines after it. The log holds the newest 20,000 lines.

The [Log view](editor.md#the-log) shows them. `lathe serve` prints notes, warnings and errors as they come, and with `--log file` a server and a shipped game write every line to a file, as one JSON record a line when the name ends in `.jsonl`:

```
{"tick":499,"level":"error","system":"game::doors","words":"no key for door 3"}
```

## Sketching in the world

A system that takes a `lathe::sketch` can draw lines, arrows, boxes, spheres, text and small graphs where things are in the world, to show what it is doing. It works in the `input`, `before_tick`, `tick`, `after_tick` and `frame` phases and does not keep the system from running beside others:

```cpp
[[lathe::system ( tick )]]
void aim ( lathe::query < lathe::entity, const lathe::position&, const guard& > guards, lathe::sketch draw );

void game::aim ( lathe::query < lathe::entity, const lathe::position&, const guard& > guards, lathe::sketch draw ) {

	for ( auto [ who, position, guard ] : guards ) {

		lathe::sketch pen = draw.of ( who );

		pen.named ( "sight" ).arrow ( position, guard.target );
		pen.named ( "hearing" ).sphere ( position, guard.hearing );
		pen.named ( "mood" ).text ( position, "{} for {} s", guard.mood, guard.waited );

	}

}
```

| Call | Draws |
| --- | --- |
| `line ( from, to )`, `arrow ( from, to )` | A line, or one with a head at its end |
| `box ( middle, size, turn )` | A box; with a `vector2` size a rectangle, turned by an angle in radians |
| `sphere ( middle, radius )` | A sphere, or a circle at a 2D place |
| `text ( where, words, values... )` | Words above a place, with `{}` filled as in the [log](#writing-to-the-log); up to 500 letters |
| `graph ( where, values, count, least, most )` | A curve through up to 1,024 numbers, between their own least and most when the last two are left out |

A place is a `position`, `vector3`, `vector3d`, `position_2d`, `vector2` or `vector2d`. In a game with both a 2D and a 3D camera, what is drawn at a 2D place shows in the 2D one and the rest in the 3D one.

These return a changed `lathe::sketch`, so they can be chained or kept:

| Call | Sets |
| --- | --- |
| `named ( name )` | The name it is switched on and off by; without one it is the system's name |
| `of ( entity )` | The entity it is about, to filter by |
| `lasting ( seconds )` | How long it shows. Without it, a tick's sketches show until the next tick, and a frame's until the next frame |
| `colored ( color )` | Its color; without one every name has a color of its own |
| `over ( )` | Shows it in full where something stands in front, which otherwise leaves it faint |

`on ( )` says whether the name is on, to skip work that only a sketch needs. A name that is off is neither drawn nor kept, and a call then costs next to nothing.

Time counts in seconds of the game, so a sketch lasts as long at 30 ticks a second as at 144. Sketches are kept outside the world: they are not in its hash, in scenes, in saved games or on the network, and a game runs the same with them on, off or left out.

The editor keeps what was sketched in every tick, with its name, system and entity. Going back on the [timeline](editor.md#rewind) shows what was there at that tick, and playing on from it lets go of what came after. A name that was off has nothing at the ticks it was off; once it is on, going back runs those ticks again and it is drawn. A frame's sketches are kept with the tick the frame showed. Up to 64 MB are kept, then the oldest quarter goes; one tick holds 100,000. A [recording](editor.md#play-tools) holds no sketches of the tick's systems, so only those of `frame` systems show while one is watched.

The [Sketches view](editor.md#sketches) lists them and has the switches. A shipped game [leaves them out](ship.md#sketches-in-a-shipped-game) unless its project says otherwise.

## Drawing between ticks

Frames rarely line up with ticks: at 20 ticks a second on a 144 Hz screen, seven frames show each tick. With `smooth` on, which is the default, the engine keeps where every entity with a `position` was at the start of the newest tick, and each frame draws it part of the way from there to where it is now, by how far the clock has got toward the next tick. Motion looks as smooth as the screen allows at any tick rate, at the cost of showing the world up to one tick late.

Only drawing is blended. Tick systems, physics, collisions and game code always see the world exactly as the last tick left it, so the simulation is the same whether smoothing is on or off. Position, turn and size are blended; a turn takes the shorter way round. An entity made since the tick before is drawn where it is. While the game is paused, stepped or rewound, or while a test feeds the window, every frame shows the newest tick exactly.

Game code that draws for itself reads how far between ticks the frame is from the `view` resource: `blend` goes from 0, the tick before, to 1, the newest tick. The engine's own drawing of shapes, sprites, tile maps, solids, models, particles, cameras and lights already uses it.

## Sub-tick input

Input keeps the moment it happened, not just the tick. Every key, mouse button and mouse movement is stamped with the time it happened, not the time the frame read it: on Windows a thread of its own listens to the keyboard and mouse and stamps each change as it comes in, and on Linux the stamp is the display server's, to the millisecond. So a press is as exact at 60 frames a second as at 500. Pads are read once a frame and stamped then. Each tick gets the changes inside its own stretch of time as events, each at its fraction of the tick. Ticks that run several to a frame still get the changes that belong to each. A change that arrives after its tick ran goes to the start of the next one.

A tick's `input` holds the state at the tick's start, every change in order, and the state at its end:

| Field | Meaning |
| --- | --- |
| `start_move`, `start_aim`, `start_buttons` | what was held, and where the player looked, when the tick began |
| `events`, `event_count` | the changes, in the order they happened |
| `move`, `aim`, `buttons` | the same at the tick's end |
| `pressed` | every button that went down during the tick |
| `lost` | how many changes did not fit |

| Field of an event | Meaning |
| --- | --- |
| `action` | the button's bit, or `LATHE_INPUT_NO_ACTION` when only the movement or the aim changed |
| `down` | 1 for a press, 0 for a release |
| `fraction` | how far through the tick it happened, from 0 up to 1 |
| `move`, `aim` | where the movement stick was, and the exact view angles, at that moment |

`aim` is kept by the engine: `x` turns right, from -pi to pi, and `y` tilts up, to 89 degrees either way, in radians. A mouse feeds it through a `motion` binding and a stick through a `stick` binding on the action marked look ([input.md](input.md)).

Code that does not care about the moment reads `move`, `aim`, `buttons` and `pressed` and works as it would without events. Code that does walks the tick in stretches, in each of which nothing is pressed or released and the movement stays the same:

```cpp
for ( lathe::stretch part : lathe::stretches ( given, now.step ) ) {

	at.value.x += static_cast < double > ( part.move.x * speed * part.seconds );

	if ( ( part.pressed & FIRE ) != 0 )
		fire ( at.value, part.aim, part.from );

}
```

`from` and `to` are the stretch's fractions of the tick and `seconds` its length. `move`, `aim` and `buttons` are what held when it began, `aim_to` is where the aim ends, and `pressed` and `released` are the buttons that changed at its start. While the player turns, a stretch is at most 4 ms long. A player who walks for 47.6 ms covers the same ground at 32, 64, 128 or 300 ticks a second. A walker is steered this way by one call ([physics.md](physics.md#walkers)), and a 	hrown entity leaves the hand at the moment it is given.

On a server, `rays.cast_3d_seen_by ( shooter, eye, aim, range, found, layers, ignore, part.from )` rewinds the other players to where the shooter saw them at that moment ([networking.md](networking.md#lag-compensation)).

A tick keeps up to `changes` changes. When more arrive, it drops the shortest-lived ones, a press with its release so no button sticks, and counts them in `lost`.

`sub_tick off` gives every change the whole tick it falls in. One action can opt out with `whole` in the action file.

Events are part of the input, so rewinding, replay files and the commands clients send all keep them.

### Answering before the tick

A press waits for its tick to end, 31 ms at 32 ticks a second. Marking a tick system `ahead` answers it on the next picture instead:

```cpp
[[lathe::system ( tick, ahead )]]
void run_players ( lathe::query < lathe::position&, const runner& > all, const lathe::input& given, const lathe::tick& now, lathe::sounds noise );
```

Before each picture the marked systems run once more, on the input since the last tick and with `now.step` cut to that much time. The picture is drawn from the result, then everything they wrote is put back, so the tick runs as if nothing had happened. A system that walks `lathe::stretches` needs no other change.

- What a marked system moves is drawn where it is at that moment, not blended between ticks, so mark every system that moves the player, and only those that answer input.
- What it only turns shows the new turn at once and still glides between ticks, with everything attached to it. A camera on a [`walker`](physics.md#walkers) can follow the mouse on every picture while the walk stays with the tick.
- A sound it plays is heard at once. The tick that asks for the same cue does not play it again.
- Events it sends and entities it makes or removes wait for the tick.
- It cannot write a component that holds a buffer; the game code build says which one.
- In a networked game it runs for the player's own prediction, before the server has heard of the press.
- The [Systems list](#systems-at-their-own-rate) says which ones run before each picture.

![The Systems list of a project, where duel_walk and duel_look run in the tick phase and before each picture](../media/settings-systems.png)

### What a higher tick rate still improves

Sub-tick input makes movement, aim and shots land at the moment of the press at any rate. A higher rate still shortens the wait until other players hear about it, and runs collisions, physics and everything the game does once a tick more often.

## One system on many cores

During a tick, systems that do not touch the same data run side by side on the cores that are free, and the result is the same as running them one after another in order. The engine's own systems run by themselves. A system that casts rays shares the cores with every system that does not write what a ray can meet: places, bodies, colliders, tiles and the poses of characters. A system with a lot of entities can also be split itself, with `parallel`:

```cpp
[[lathe::system ( tick, parallel )]]
void steer ( lathe::query < lathe::position&, const boat& > boats, const lathe::tick& now ) {

	for ( auto [ at, how ] : boats )
		at.value.x += how.speed * now.step;

}
```

Entities with the same components are stored in blocks of 16 KB. The engine calls the function once for each block of its first query, on whatever cores are free, and each call sees only the entities of its block. What the calls create, destroy, set and send is put together in the order of the blocks, so the world after the tick is the same on one core as on sixteen, and the same as without `parallel`.

It pays off when a system does real work on thousands of entities. With one block it runs as it would without the word.

The game code build refuses what would depend on which call came first:

- Writing a resource, or using sounds, seats, web requests, replay marks or the interface. Send an event and let a second system act on it.
- Writing through any query but the first.
- Reading from other entities, through another query, a component the first query writes. Rays read places, bodies, colliders and poses, so a split system that casts them writes none of those itself: send an event.
- A draw system, or one without a query.

Variables outside the function are shared by all the calls, so leave them alone.

## Random numbers

A system that takes `lathe::random` draws random numbers that a replay, a rewind and a client's prediction draw again:

```cpp
[[lathe::system ( tick )]]
void shoot ( lathe::query < const gun&, aim& > guns, lathe::random dice ) {

	for ( auto [ held, at ] : guns ) {

		lathe::random_stream roll = dice.start ( held.owner );
		lathe::vector2 off = roll.in_circle ( held.spread );

		at.turn += off.x;
		at.lift += off.y;

	}

}
```

`start ( )` gives the system's own stream for this tick, and `start ( entity )` one for that entity, so what one entity draws does not depend on how many others came before it or on which core runs them. A stream follows from the seed, the system's name, the tick and the entity. Nothing is kept between ticks, so there is nothing to save or send.

In a system split with `parallel`, `start ( )` gives each block of entities a stream of its own. A client may hold its entities in other blocks than the server does, so a system that a client predicts should use `start ( entity )`.

| Draw | Gives |
| --- | --- |
| `next ( )` | 32 random bits |
| `below ( bound )` | a whole number from 0 up to but not including `bound`, each as likely |
| `range ( least, most )` | a whole number from `least` to `most`, both included |
| `unit ( )` | from 0 up to but not including 1 |
| `between ( least, most )` | a number between the two |
| `chance ( odds )` | true that often, from 0 for never to 1 for always |
| `in_circle ( radius )` | a point anywhere in a circle around zero, each as likely |

Starting the same stream twice in one tick gives the same numbers twice, so keep the stream and go on drawing from it. Frame and draw systems see the number of the newest tick, so they draw the same numbers on every frame until the next one.

The seed is the project's `seed` setting ([above](#tick-rate)), 1 unless it is changed. With a number, every start of the game draws the same numbers, which is what a test or a daily challenge wants; with `new`, each start draws others. Play puts it in the `random_settings` resource, where a system can read it, to show or save it, or set another one. A world that already holds `random_settings` keeps its own, and a recording keeps the seed it was made with.

In a networked game the server's seed holds: a client that joins takes over the one the server's game started with, also when the project says `new`. A networked entity's stream follows from its network id, so the client predicts the server's numbers for it. A game that must keep them from players, such as a card game, has a system on the server set another seed once the game runs: that one is never sent.

## Systems at their own rate

Every system, the engine's and the game's, can run every tick, once every few ticks, or not at all. A strategy game might plan its units' routes every 10 ticks while physics runs every tick; a game that does its own movement can turn the engine's physics off and write its own.

The Project page of the Settings view lists every system the game will run, the engine's (`lathe_handover`, `lathe_physics`, `lathe_flatten`, `lathe_navigation`, `lathe_animate`, `lathe_draw_shapes`, `lathe_draw_meshes`, `lathe_hear`) and the game code's, each with the phase it runs in, whether it also runs [before each picture](#answering-before-the-tick) or [while the game is paused](#pausing-and-slowing-the-game), how many ticks apart it runs, and whether it is on. The same is one action:

| Do | Action |
| --- | --- |
| Run navigation once every 6 ticks | `system_set name=lathe_navigation every=6` |
| Spread two slow systems over different ticks | `system_set name=game::plan every=4 offset=2` |
| Turn the engine's physics off | `system_set name=lathe_physics on=off` |
| Back to every tick | `system_set name=lathe_navigation` |

A system set to run every n ticks runs on the ticks whose number, less its offset, divides by n: every 3 runs on ticks 3, 6 and 9, and with an offset of 1 on ticks 1, 4 and 7. Systems in the frame and draw phases run every frame whatever their rate, and only off stops them. A system that does not run on a tick keeps its place in the order, so the others still run before and after it as they declare.

The rules are kept in the project file, one line each, and copied into shipped games:

```
system "lathe_navigation" every 6
system "lathe_physics" off
```

They apply from the next Play, and at once to a game that is playing. A rule for a system the game does not have does nothing, so rules survive renaming code until the name comes back. Systems that run less often see the `tick` resource's `step` as usual, so a system that runs every 6 ticks and wants real time multiplies by `now.step * 6`.