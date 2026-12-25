# Input actions

`src/input` turns devices into what a game means: named actions read the same way whatever is held. Game code never sees keys or pads; it reads the world's `input` resource, which the actions fill once a tick, and which replays record.

## Devices

`input::devices_sample ( window, pads, now, frame )` (`src/input/devices`) copies every key, mouse button and connected pad into a `device_frame`, with the changes since the last frame and their times. The window stamps keys and the mouse. A thread of its own reads the pads a thousand times a second (`os::pad_reader`), so a button tapped between two frames counts and keeps its moment, however slowly the game draws; on Linux the time is the kernel's own. Actions read only from frames, so a test builds frames by hand and no input is ever sent to the system.

On Windows, Xbox pads come from XInput and every other pad from its own HID reports: the DualShock 4 and the DualSense with rumble, on a cable or over Bluetooth, the Switch Pro Controller and Joy-Cons without it, and any pad, wheel or flight stick by the description it gives of its controls. A flight stick has its twist on `twist` and its lever on `throttle`, which is 1 pushed away from the player. A wheel has `steer`, and `throttle`, `brake` and `clutch` from 0 to 1 as the pedals go down; the pedals are named for Logitech's G25, G27, G29, G920 and G923 and for wheels that name their own. On Linux every pad the kernel shows as an event device (`/dev/input/event*`) is read: Xbox, PlayStation, Switch and generic pads, wheels and flight sticks. A pad plugged in or pulled out while the game runs is seen at once, since Lathe watches `/dev/input`. Buttons are named by where they sit, so `south` is A on an Xbox pad and cross on a PlayStation pad, and `west` is X and square. Pads that offer force feedback rumble. The player needs read access to the pad's event device, which desktop Linux gives the signed-in user for game controllers; write access as well for rumble.

The motion sensor of a DualShock 4, a DualSense or a Switch pad is read on Windows, and its turning is added up report by report, so a shot carries the aim of its own moment. Every such sensor reads a small turn when it is still. A pad that lies still for a second has that taken off its readings, and again whenever it drifts anew.

## Actions

An action map (`input::action_map`) holds named contexts and actions. Each action is a button, an axis or a stick, with any number of bindings:

| Binding | Gives |
| --- | --- |
| `key "Space"` | A key, named as the keyboard layer names it |
| `mouse left` | A mouse button: left, right, middle, back or forward |
| `pad south` | A pad button, by the pad layer's names |
| `axis right_trigger` | A pad axis |
| `pair "Left" "Right"` | Two keys as an axis from -1 to 1 |
| `keys "A" "D" "W" "S"` | Four keys (left, right, up, down) as a stick, kept to length one. Like every stick it counts down the screen as positive y, so up gives -1; a game whose world counts up, as Lathe's 2D scenes do, moves by minus the stick's y |
| `stick left_x left_y` | Two pad axes as a stick |
| `buttons dpad_left dpad_right dpad_up dpad_down` | Four pad buttons as a stick |
| `motion scale 0.002` | Mouse movement that turns the aim, on the stick marked look; `scale` is radians for each count, and `flip_y` looks up when the mouse is pulled back |
| `gyro scale 2` | Turning and tilting the pad itself turns the aim, on the stick marked look, `scale` times as far as the pad turns; `flip_y` looks up when the pad tilts down. With `chord pad left_trigger` it aims only while that trigger is down |
| `drag scale 0.01` | A finger that slides over the game turns the aim, on the stick marked look; `scale` is radians for each 1/96 inch |
| `gesture tap` | `tap`, `double_tap`, `long_press`, `swipe_left`, `swipe_right`, `swipe_up` or `swipe_down`, on a button |
| `fingers spread` | Two fingers, on an axis: `spread` is 1 when they are twice as far apart as they began and -1 at half, `twist` is 1 after a quarter turn clockwise |

Options after a binding: `dead` (a dead zone; round for sticks), `curve` (a power applied past the dead zone), `scale`, `threshold` (where an axis holds a button), `flip_y` (pads count up as positive, screens count down), `pad_number` (one pad seat instead of any) and `chord key "Left Control"` (another key, pad or mouse button that must be held).

`input::actions_sample ( map, player, frame )` works out every action for the tick. A button is held while any binding is down, pressed on the tick it starts and released on the tick it ends. An axis adds its bindings and is clamped; a stick takes whichever binding is pushed furthest. Past its dead zone a stick is scaled back to full range, so a small push still reaches small speeds. A button with `hold 300` presses 300 ms after its key went down, if it is still down; one with `tap 200` presses when its key is let go, if that was within 200 ms. Both take 1 to 10000 ms and act at their own moment inside the tick, so they feel the same at every tick rate. An action marked `whole` happens at the start of its tick instead of at the moment of the press ([simulation.md](simulation.md#sub-tick-input)). `wait 100` leaves out a press less than 100 ms after the last one that counted. Of the actions marked `alone`, two pressed in the same instant, as one key bound to both does, are both left out. A press that is left out is not held either. A button marked `way hold` or `way press` lets the player choose how it works, and starts as the one named: held down, or pressed once to turn it on and again to turn it off. It suits crouching, aiming and sprinting, and takes no `hold` or `tap`. One that is on goes off when its context does. In a networked game the server applies both rules again to what it is sent.

Each action belongs to a context, `game` unless named; `actions_context ( map, player, "menu", false )`, which is `controls.context_on` in a game, turns a context off, and its actions read nothing until it is back on. Contexts that are on share controls, unless one is marked `above`: `context car above` takes every control the car's actions use away from the contexts named before it, so while it is on the space bar brakes and does not jump as well. A key it uses only with a chord stays free, and a binding of several keys is taken as a whole when they share one.

`input::actions_fill ( map, player, input )` writes the tick's `lathe::input`: a stick aimed at `move` or `look` fills that stick, a button with a bit sets that bit in `buttons` while held and in `pressed` on the tick it is pressed, and an axis with a number from 0 to 3, as in `action gas axis 0`, is `axes [ 0 ]`, from -1 to 1. `input::moments_fill` then adds the tick's changes at their moments and turns the aim: a stick marked look turns it by its scaled reading, in radians a second, and `motion` by the mouse.

## The action file

`input::maps_read ( letters, size, map, why )` and `input::maps_write ( map, writer )` (`src/input/maps`) keep maps in Lathe's line format:

```
lathe actions 1
context menu
action move stick move
action dash button 0
action start button 1 context menu
action charge button 2 hold 300
bind move keys "A" "D" "W" "S"
bind move stick left_x left_y dead 0.22 flip_y
bind dash key "Space"
bind dash pad south
bind dash axis right_trigger threshold 0.4
bind save key "S" chord key "Left Control"
```

Reading refuses, with the line, an unknown key, pad button or axis, a bit outside 0 to 31, a dead zone outside 0 to 1, an action named twice, a binding before its action and a context not named yet. A map written and read again writes the same text.

## Controls in the game's code

What a tick needs, such as a car's gas, comes through `lathe::input`, which replays and online games carry. A frame system can also take a `lathe::controls` parameter, which works on the player at this computer:

```
[[lathe::system ( frame )]]
void game::hands ( lathe::controls held, const driving& now, lathe::events < crash > crashes ) {

	held.context_on ( "car", now.inside );

	for ( const crash& one : crashes )
		held.shake ( one.force, 0.3f, 0.4f );

}
```

`context_on` turns a context on or off by name; all are on when the game starts. `read` gives an action by its name as `x`, `y`, `held` and `pressed`, whether it has a button in `lathe::input` or not, for menus, cameras and other things only this player sees. `held` is how the last tick ended; `pressed` is true in one picture after each press, also when the button was up again before the picture.

`shake ( low, high, seconds, fade, pad )` runs a pad's slow heavy motor and its fast light one, each from 0 to 1. It fades to nothing over its time unless `fade` is false, and shakes every pad unless `pad` names one, counted from 0. Of shakes that overlap, the strongest is felt. The pads are still while the game is paused or another window is in front.

The devices themselves can be read as well:

```
if ( held.key ( "F3" ) || held.mouse ( "middle" ) )
	show_map ( );

lathe::pad_look pad = held.pad ( 0 );

if ( pad.make == lathe::PAD_DUALSENSE && pad.fingers [ 0 ].down )
	drag_map ( pad.fingers [ 0 ].at );
```

Keys and mouse buttons have the names of the action file. `pad` gives everything the pad in a seat from 0 to 7 reports: its `make`, for showing the right button pictures, `down ( lathe::PAD_SOUTH )`, `axes`, how it `turn`s in radians a second and is `push`ed in meters a second squared, up to two `fingers` on its touchpad from 0, 0 at the top left to 1, 1, and `battery` from 0 to 1, or -1 when it does not say. The first axis of `turn` and `push` points right, the second up and the third to the player. All of it reads nothing while the game is paused, another window is in front or the player is changing the controls. It is not part of `lathe::input`, so a replay or a server does not know of it: what changes the game belongs in an action.

`light ( color, pad )` colors a DualShock 4 or a DualSense. `trigger` gives a DualSense's trigger a feel until it is given another one:

```
held.trigger ( { .right = true, .feel = lathe::TRIGGER_SNAP, .from = 0.2f, .to = 0.5f, .strength = 0.8f } );
```

`TRIGGER_STIFF` resists between `from` and `to`, `TRIGGER_SNAP` resists there and then gives way like a gun's, `TRIGGER_BUZZ` shakes there `rate` times a second and `TRIGGER_LOOSE` lets go. Triggers are loose while the game is paused and after it ends. Both work on Windows.

`force` pulls a wheel or a flight stick that has the motors for it, until it is given another one:

```
held.force ( { .push = 0.4f, .center = 0.6f, .drag = 0.2f } );
```

`push` turns the wheel to the right, or to the left below 0, and goes from -1 to 1. `center` is a spring that pulls it back to the middle, stronger the further it is turned, and `drag` slows it down; both go from 0 to 1. A car usually takes `push` from its front tires each frame. The wheel is free while the game is paused or another window is in front, and half a second after the game stops answering. On Windows the game takes the wheel's motors for itself at the first force, and on Linux it needs write access to the device.

## Looking around

A game whose action file binds mouse motion looks around with the mouse and needs nothing else:

```
action look stick look
bind look motion scale 0.002
```

While such an action is on, the mouse is held: the pointer is hidden and stays where it is, and the game hears how far the mouse itself moves, however far that is and without the system's pointer speed. Turning its context off, or opening a screen of the interface that blocks it, gives the pointer back, so a menu can be clicked.

`lathe::cursor` changes that. Its `mode` is `CURSOR_AUTO` as above, `CURSOR_SHOWN` to show the pointer whatever is bound, or `CURSOR_HELD` to hold the mouse all the same. A system that runs with the picture sets it, from whatever the game knows:

```cpp
[[lathe::system ( frame )]]
void pointer ( const shop& open, lathe::cursor& told ) {

	told.mode = open.shown ? lathe::CURSOR_SHOWN : lathe::CURSOR_AUTO;

}
```

The cursor belongs to the player at this computer. It is not in the world's hash, never goes over the network, and saves and replays leave it out; going back to an earlier tick keeps it. Systems that run with the tick cannot see it, because every computer must come to the same world.

- A shipped game holds the mouse while its window has the keyboard. Switching to another window lets go, and a click in the game takes it again. That click also reaches the game.
- In the editor the mouse is held only while the Game view has the keys; see [Playing](editor.md#playing).
- While it is held, the game's own buttons are neither hovered nor clicked. The clicks go to the actions.
- With several players on one computer, the one with the keyboard decides.
- In a page the browser holds the mouse once Lock the mouse is pressed there.

On Windows the movement is raw input. On Linux it comes from XInput 2.1 under X11, and from `zwp_relative_pointer_manager_v1` and `zwp_pointer_constraints_v1` under Wayland. Where the display server has neither, the pointer stays free and one line in the output says so. A pen tablet or a virtual machine tells places instead of movement, which are turned into movement across the screen.

## Touch, pens and on-screen controls

A frame system draws sticks and buttons for thumbs with the rest of the interface and names the action each one works:

```
[[lathe::system ( frame )]]
void game::pads ( lathe::controls held, lathe::ui screen ) {

	if ( !held.screen ( ).touched )
		return;

	screen.thumb_stick ( "move" );
	screen.anchor_at ( 0.0f, 1.0f, 40.0f, -40.0f );
	screen.thumb_button ( "fire", "Fire" );
	screen.anchor_at ( 1.0f, 1.0f, -40.0f, -40.0f );

}
```

They need no line in the action file. A thumb may slide off its control and keeps it until it lifts, and every thumb works on its own. A press counts at its moment inside the tick, as a key's does. A finger that holds a `thumb_button` still turns the aim of an action bound to `drag`, so a player can fire and aim with one thumb. The mouse works them too, so without the check for `touched` they can be tried in the editor. Only the first 64 actions of the file can have one.

The first finger that lands beside them also works the buttons, sliders and lists of the interface. What it does there is no gesture and no drag for the game.

| Gesture | Is |
| --- | --- |
| `tap` | a finger lifted within 250 ms, no more than 12 units from where it landed |
| `double_tap` | a second tap within 300 ms and 40 units of the first; both also count as `tap` |
| `long_press` | a finger that stays for 500 ms, and is held until it lifts |
| swipes | a finger that goes 48 units within 300 ms |

A unit is 1/96 inch at the scale the system gives the screen. The second finger ends the first one's gesture.

`held.screen ( )` tells what touches the game: `touched` while a finger or pen was used last, up to ten `fingers` with their `number`, `pressure`, the place they are `at` and came `from`, and the `pen`, which is `present` while it is near, with `down`, `button`, `eraser`, `pressure`, how it leans and its `twist` in degrees. Places are pixels of the game's picture.

Touch screens and pens are read on Windows and on Wayland. On X11 they work as the mouse. In a [browser](networking.md#playing-in-a-web-browser) they are read as well.

## Where a phone is

A game [played from a phone's browser](networking.md#playing-in-a-web-browser) can ask where the phone is and which way it points:

```
lathe::phone_place here = held.place ( );

if ( here.answer == lathe::PHONE_KNOWN )
	map.center ( here.latitude, here.longitude );
else if ( here.answer == lathe::PHONE_REFUSED )
	map.pick_by_hand ( );
```

The first `place ( )` or `heading ( )` shows the player a line in the page with **Allow** and **Refuse**, and the browser may ask once more. `answer` is `PHONE_ASKING` until the phone says something and `PHONE_REFUSED` if the player or the browser said no. It is `PHONE_NONE` in a game that is not played from a page. The page stops reading once the game has not asked for ten seconds.

`place` has `latitude` and `longitude` in degrees, `within` how many meters it is right, `height` in meters above the sea, or 0 when the phone does not know, and its `age` in seconds. `heading` has `degrees` clockwise from magnetic north to where the top of a flat phone or the back of an upright one points.

Browsers give both to pages over HTTPS and from the same computer only; any other page answers `PHONE_REFUSED` without asking. Like the devices themselves they are not part of `lathe::input`.

## Players on one computer
`players 2` in the action file, up to 4, lets that many people play on one computer. The keyboard with the mouse is one device and each pad is another. A device that nobody plays with joins as the first free player when one of its buttons goes down, and that press counts as the player's first. From then on it moves that player only. A pad that is unplugged keeps its place, and a device that finds no place does nothing.

The game reads all of them from `lathe::local_inputs`, a resource with a `lathe::input` for each player and `joined ( player )`:

```
[[lathe::system ( tick )]]
void game::steer ( const lathe::local_inputs& all, lathe::query < lathe::position&, const racer& > racers ) {

	for ( auto [ at, one ] : racers )
		if ( all.joined ( one.player ) )
			at.value.x += all.players [ one.player ].move.x * 0.1f;

}
```

Players count from 0. `lathe::input` is the first player's. In a frame system `held.read ( "wave", 1 )` reads the second player's action by name, `held.pad_of ( 1 )` is the pad they play on, for `shake` and `pad`, or -1 for the keyboard, and `held.leave ( 1 )` frees their place; whoever presses a button next takes it. A context is turned on and off for all of them.

Recordings, `play_replay`, `play_rewind` and `play_fuzz` carry every player. `play_hold action=jump player=2` holds an action for the second player, who joins with it. In a game with more than one player `pad_number` in a binding is best left out, since each player has one device, and a system marked `ahead` ([simulation.md](simulation.md)) runs with its tick only. An online game takes one player from each computer, with all of its devices.

## Motions and early presses

A fighting game's moves are a motion of the stick and a button, and a press that comes a moment before it can act should still act. `lathe::input_past` is a component that remembers the last 24 presses and changes of direction with their time inside the tick. Note the input in it every tick, then ask:

```cpp
void fight ( lathe::query < fighter&, lathe::input_past&, const lathe::net_input& > players, const lathe::tick& tick ) {

	for ( auto [ one, past, given ] : players ) {

		past.note ( given, tick.step, one.faces_left );

		if ( !one.free )
			continue;

		if ( past.entered ( "236", PUNCH ) )
			one.move = FIREBALL;
		else if ( past.entered ( "[4]6", PUNCH ) )
			one.move = CHARGE;
		else if ( past.pressed ( PUNCH ) )
			one.move = JAB;
		else if ( past.entered ( "656", LATHE_INPUT_NO_ACTION ) )
			one.move = DASH;

	}

}
```

- A motion is written with the digits of a number pad: 5 is no direction, 6 forward, 2 down, 3 down and forward. The third argument of `note` turns it around for a player who faces left. A direction counts from half of the stick's way.
- A direction in brackets has to be held for `charge` seconds, 0.6 unless you give another number. `[4]` counts back, down and back, and up and back alike.
- `within`, 0.1 seconds, is how old the press may be. `pace`, 0.15 seconds, is the longest each direction after the first may be held and the longest gap between two of them. How long the first was held does not matter.
- A press is used up by the move that takes it, so ask for the longest motion first. With `LATHE_INPUT_NO_ACTION` instead of a button a motion counts by itself, once.
- The times are seconds, so a move is as hard at 60 ticks a second as at 128, and a motion that starts and ends inside one tick counts. `note` takes `lathe::input` as well as `lathe::net_input`.

## Playing from a file

A shipped game takes its input from a file with `--presses`, in its window, joined to a server or without a window under `--check`, so a test can play the build that players get:

```
lathe presses 1
at 0.5 press key "D"
at 1.25 press pad south
at 1.3 release pad south
at 1.4 move right_trigger 0.8 pad_number 1
at 1.5 turn 120 -20
at 4 quit
```

Times are in seconds from the start and go up. `press` and `release` take a key, a mouse button or a pad button by its name in the action file, `move` a pad axis from -1 to 1, and `turn` the counts a mouse moves right and down. The presses go through the game's action file and count at their moment inside the tick, as a player's do. `quit` closes the window; `--check` ends after its ticks. With `--check` the game's frame systems run once after each tick, so contexts they turn on and off count there too, and the same file ends in the same world hash every time:

```
Kite.exe --check 300 --presses run.presses
```

In the editor, `play_hold` holds an action by its name ([editor.md](editor.md)).

## The Input view

The Input view changes the open project's action file; `Create action file` makes one for a project without. The list on the left shows each context with its actions and what is bound to them, and the right side the picked one. A key field waits for a key when it is clicked and takes the next one, Escape included; a click somewhere else keeps the key it had. `Works by` offers players the choice between holding and pressing. While the game plays, the list shows which buttons are held and where each axis and stick stands, for the player being steered.

![The Input view of a first person game: its actions with their keys and pad buttons, and crouch picked, which players may hold or press](../media/input-view.png)

`Devices` at the top of the list shows what reaches the engine, in the editor and while the game plays: the keys and mouse buttons held, and for each connected pad its kind, battery, buttons, sticks and triggers, how it turns and where fingers rest on its touchpad, with the player it belongs to when several share the computer. Below are the latest changes with how long ago each came, a stick on its way as one.

Every change is a step that undoes, and an action by name for scripts and the MCP server: `input_players`, `input_context_add`, `input_context_set`, `input_context_remove`, `input_action_add`, `input_action_set`, `input_action_remove`, `input_bind` and `input_unbind`. A binding is given in the words of the file:

```
input_bind action=dash to="pad south"
```

The file is written anew on each change, so comments in it are not kept. It is read when the game starts, and a file that does not read stops Play and names the line. It is not changed while the game plays.

## Changing the controls

A player changes the controls in the game itself. `screen.controls ( )` ([interface.md](interface.md#widgets)) adds a list of every action with its key or mouse button and its pad button side by side, and `screen.control ( "dash" )` adds one of them to a screen of your own.

A click on a control makes it wait for a press, and the next key, button or stick that fits takes its place, even one that was down and up again between two frames. Until the press has been let go, the game and its menus get no input, so a new fire key does not fire. Escape stops the waiting, and so does a button of the other device: a pad button while a key is awaited, a key or mouse button while the pad is. A mouse click stops it too where only a key fits, as for a direction of a stick. What is pressed for the list does not reach the game.

A control that another action of the same context already uses is not taken away. The list names the action that has it and offers Swap, which trades the two, and Cancel. Keys and mouse buttons on one side and the pad on the other are changed apart from each other. A stick is changed as a whole and keeps its dead zone, curve and direction; mouse movement and the turning of a pad are not in the list.

Actions with a `way` get a button at the end of their row, Holding or Pressing, for players who cannot or do not want to keep a key down. The game reads the action the same either way, so its code needs nothing for it. `input::remapping_way` changes it from code of the engine's own.

A shipped game saves what the player changed as `controls.actions` in its settings folder and reads it when it starts. The file holds only the actions that differ, in the format above, so an update of the game can change everything the player left alone. In it `"None"` stands for no key and `none` for no pad button. A file that does not read is reported and the game's own controls stay. In the editor the changes last until the game is played again.

`input::remap_desk` (`src/input/remapping`) is what the widgets work on: `remapping_wait` picks the control, `remapping_listen` looks through a frame's changes for the press, `remapping_swap`, `remapping_cancel` and `remapping_reset` answer, and `remapping_changes` and `remapping_read` write and read the differences.