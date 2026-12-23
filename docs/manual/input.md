# Input actions

`src/input` turns devices into what a game means: named actions read the same way whatever is held. Game code never sees keys or pads; it reads the world's `input` resource, which the actions fill once a tick, and which replays record.

## Devices

`input::devices_sample ( window, pads, now, frame )` (`src/input/devices`) copies every key, mouse button and connected pad into a `device_frame`, with the changes since the last frame and their times. The window stamps keys and the mouse. A thread of its own reads the pads a thousand times a second (`os::pad_reader`), so a button tapped between two frames counts and keeps its moment, however slowly the game draws; on Linux the time is the kernel's own. Actions read only from frames, so a test builds frames by hand and no input is ever sent to the system.

Pads come from XInput on Windows. On Linux every pad the kernel shows as an event device (`/dev/input/event*`) is read: Xbox, PlayStation, Switch and generic pads, wheels and flight sticks. A pad plugged in or pulled out while the game runs is seen at once, since Lathe watches `/dev/input`. Buttons are named by where they sit, so `south` is A on an Xbox pad and cross on a PlayStation pad, and `west` is X and square. Pads that offer force feedback rumble. The player needs read access to the pad's event device, which desktop Linux gives the signed-in user for game controllers; write access as well for rumble.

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

Options after a binding: `dead` (a dead zone; round for sticks), `curve` (a power applied past the dead zone), `scale`, `threshold` (where an axis holds a button), `flip_y` (pads count up as positive, screens count down), `pad_number` (one pad seat instead of any) and `chord key "Left Control"` (another key, pad or mouse button that must be held).

`input::actions_sample ( map, player, frame )` works out every action for the tick. A button is held while any binding is down, pressed on the tick it starts and released on the tick it ends. An axis adds its bindings and is clamped; a stick takes whichever binding is pushed furthest. Past its dead zone a stick is scaled back to full range, so a small push still reaches small speeds. A button with `hold 300` presses 300 ms after its key went down, if it is still down; one with `tap 200` presses when its key is let go, if that was within 200 ms. Both take 1 to 10000 ms and act at their own moment inside the tick, so they feel the same at every tick rate. An action marked `whole` happens at the start of its tick instead of at the moment of the press ([simulation.md](simulation.md#sub-tick-input)). `wait 100` leaves out a press less than 100 ms after the last one that counted. Of the actions marked `alone`, two pressed in the same instant, as one key bound to both does, are both left out. A press that is left out is not held either. In a networked game the server applies both rules again to what it is sent.

Each action belongs to a context, `game` unless named; `actions_context ( map, player, "menu", false )` turns a context off, and its actions read nothing until it is back on.

`input::actions_fill ( map, player, input )` writes the tick's `lathe::input`: a stick aimed at `move` or `look` fills that stick, and a button with a bit sets that bit in `buttons` while held and in `pressed` on the tick it is pressed. `input::moments_fill` then adds the tick's changes at their moments and turns the aim: a stick marked look turns it by its scaled reading, in radians a second, and `motion` by the mouse.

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

## Rebinding

`input::actions_capture ( before, now, binding )` catches the first key, mouse button or pad button that went down between two frames, or a pad axis pushed past half, with its direction. `input::actions_rebind ( map, action, index, binding )` puts it in place of a binding or after the last one, and the map saves with the new key. A ready-made rebinding screen comes with the interface.