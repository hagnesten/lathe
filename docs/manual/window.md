# Window

The window side of the OS layer lives in `src/os/window`. Its headers name no Windows type; the Windows declarations it uses are in `src/os/windows/window/window.h`. Everything here runs on one thread, the one that opens the windows.

| Component | Holds |
| --- | --- |
| `os/window/window` | Opening, closing, showing, placing and sizing windows, full screen, the event pump, the native handle |
| `os/window/window_events` | The event queue and the event struct |
| `os/window/monitors` | Monitor list, work areas, scale and refresh rate, per-monitor DPI awareness |
| `os/window/keys` | The `os::key` enum: keys by physical position, scan codes both ways, names and layout labels |
| `os/window/window_input` | Keyboard, text, IME, mouse, raw mouse motion, capture, dropped files: what each window holds and the events it reports |
| `os/window/cursors` | System cursor shapes and cursors made from pixels |
| `os/window/window_feed` | Messages a test sends to its own window to drive the event translation |

## Windows

```cpp
os::window_options options;

options.title = "Lathe";
options.width = 1280;
options.height = 720;

os::window* shown = os::window_open ( options );

while ( running ) {

	os::window_pump ( );

	os::event got;

	while ( os::event_next ( got ) )
		if ( got.kind == os::event_kind::CLOSE_REQUESTED )
			running = false;

	draw_a_frame ( );

}

os::window_close ( shown );
```

| Option | Default | Meaning |
| --- | --- | --- |
| `title` | `"Lathe"` | UTF-8 title |
| `x`, `y` | `WINDOW_CENTERED` | Desktop position of the client area's top-left corner; centered on the primary monitor's work area when left alone |
| `width`, `height` | 1280, 720 | Client area size in pixels |
| `resizable` | true | A sizing border and a maximize button |
| `decorated` | true | Title bar and border; false makes a bare popup window |
| `visible` | true | Shown when opened; false opens it hidden |
| `activate` | true | Showing it makes it the active window; false shows it without taking focus |
| `focusable` | true | false means the window can never be activated, not even by a click |
| `behind` | false | Shown below the other windows |
| `own_frame` | false | With `decorated`, the program draws its own title bar: the whole window is client area, while Windows still gives it its shadow, snapping, minimize and maximize animations and rounded corners |

Sizes and positions are in physical pixels. The program is per-monitor DPI aware (version 2), set by itself the first time a window or monitor is touched, so every window has a `dpi` and a `scale` (`dpi / 96`) that follow the monitor it is on.

| Function | Does |
| --- | --- |
| `window_open ( options )` | Opens a window; null when the system refuses |
| `window_close ( window )` | Destroys it and drops its waiting events |
| `window_count ( )` | Open windows |
| `window_pump ( )` | Takes every waiting system message and turns it into events; call it once per frame |
| `window_show ( window, activate )`, `window_hide ( window )` | Show (with or without activation) and hide |
| `window_move ( window, x, y )`, `window_resize ( window, width, height )` | Client area position and size |
| `window_minimize`, `window_maximize`, `window_restore` | A window without focus is minimized and restored without activating anything; maximizing activates it |
| `window_set_title`, `window_title` | UTF-8 title |
| `window_fullscreen ( window, monitor_id )` | Borderless full screen on a monitor (0: the one it is on); the display mode is never changed |
| `window_leave_fullscreen ( window )` | Back to the old style, place and size |
| `window_monitor ( window )` | The monitor the window is on |
| `window_native_handle ( window )` | `module` and `handle`: on Windows the instance and the window handle, which is what a Vulkan or Direct3D surface needs |

The `window` struct keeps its current state as fields: `x`, `y`, `width`, `height`, `dpi`, `scale`, `monitor_id`, `visible`, `focused`, `minimized`, `maximized`, `fullscreen`.

### An own title bar

| Function | Does |
| --- | --- |
| `window_caption ( window, height, holes, count )` | The top `height` pixels of the client area act as the title bar (dragged to move, double-clicked to maximize, right-clicked for the system menu), except `count` holes given as x, y, width and height, which stay client area for the program's own menus and buttons. The program sends it every frame from its layout |
| `window_frame_look ( window, dark, border )` | Asks Windows for its dark or light window style, rounded corners and a border color |
| `window_set_icon ( window, big, big_size, small, small_size )` | The title and taskbar icon from two square RGBA pictures (straight alpha, 0xAARRGGBB) |
| `window_hit ( window, x, y )` | What a screen point is: an edge or corner that sizes the window (a frame's thickness wide, half that at the top, none when maximized), the caption, or the client area |
| `appearance_light ( )` | Whether Windows is set to light mode for apps (`os/window/appearance`); a change sends `APPEARANCE_CHANGED` |

When maximized, the client area is inset by the frame's thickness, so nothing is drawn off the screen.

## Events

Events are plain structs in one queue for all windows. `from` names the window. `event_next` takes them in order; the queue is emptied at the next `window_pump` once everything was read.

| Kind | Fields |
| --- | --- |
| `CLOSE_REQUESTED` | The close button, Alt+F4 or the system menu; the window stays open until `window_close` |
| `RESIZED` | `width`, `height`: the new client size |
| `MOVED` | `x`, `y`: the new client position |
| `FOCUS_GAINED`, `FOCUS_LOST` | |
| `MINIMIZED`, `MAXIMIZED`, `RESTORED` | `RESTORED` means it left the minimized or maximized state |
| `DPI_CHANGED` | `code`: dots per inch, `scale` |
| `MONITOR_CHANGED` | The window moved onto another monitor |
| `MONITORS_CHANGED` | A monitor was added, removed or changed mode |
| `KEY_DOWN`, `KEY_UP` | `pressed`: the key; `code`: the scan code with `KEYS_EXTENDED` for extended keys; `repeat`: a down while already held; `modifiers` |
| `TEXT` | `code`: one Unicode code point, surrogate pairs joined, and the same character as UTF-8 (`event_text`); control characters are never text |
| `COMPOSITION_STARTED`, `COMPOSITION_UPDATED`, `COMPOSITION_COMMITTED`, `COMPOSITION_ENDED` | An input method's text being composed: the text (`event_text`) and `caret` in code points. The committed text also arrives as `TEXT` events. |
| `MOUSE_MOVED` | `x`, `y`: window pixels, which may be outside the window while a button is held |
| `MOUSE_MOTION` | `delta_x`, `delta_y`: raw device motion while the mouse is captured, unaffected by pointer speed and screen edges |
| `MOUSE_DOWN`, `MOUSE_UP` | `button` (`LEFT`, `RIGHT`, `MIDDLE`, `BACK`, `FORWARD`), `x`, `y`, `modifiers` |
| `MOUSE_WHEEL` | `delta_x`, `delta_y` in wheel steps (fractions on smooth wheels), positive away from the user and to the right |
| `MOUSE_ENTERED`, `MOUSE_LEFT` | The pointer came over the window or left it |
| `FILES_DROPPED` | `x`, `y` and the UTF-8 paths (`event_texts`) |

Opening a window reports nothing; the first events are the ones that follow.

## Keyboard and mouse

Keys are named by where they are on the keyboard, not by what they type: `os::key::W` is the key right of `Q` on any layout, so movement keys work the same on AZERTY. `key_label ( key )` gives what the key types on the current layout, for showing in menus; text input always comes from `TEXT` events, never from keys.

| Function | Does |
| --- | --- |
| `key_down ( window, key )`, `mouse_down ( window, button )` | Held now |
| `key_modifiers ( window )` | `WINDOW_MODIFIER_SHIFT`, `CONTROL`, `ALT`, `META`, `CAPS_LOCK`, `NUM_LOCK` |
| `key_from_code`, `key_code`, `key_name`, `key_label` | Scan codes both ways, a fixed English name, the layout's label |
| `window_capture_mouse ( window, on )` | Keeps the pointer inside the window and turns on raw `MOUSE_MOTION`, for games that look around with the mouse. It holds only while the window has focus. |
| `window_text_input ( window, on )` | Turns the input method on or off for the window |
| `window_text_area ( window, x, y, width, height )` | Where the text being typed is, so the input method's candidate list opens beside it |

AltGr arrives as itself, never as a fake left Control. When a window loses focus every held key and button is released with its up event, so nothing stays stuck down. Pressing a button captures the mouse until all buttons are up, so a drag that leaves the window keeps reporting.

## Cursors

`window_set_cursor ( window, shape )` picks one of the system shapes (`ARROW`, `TEXT`, `HAND`, the resize arrows, `CROSSHAIR`, `WAIT`, `PROGRESS`, `NOT_ALLOWED`, `HIDDEN`). `cursor_make ( pixels, width, height, hot_x, hot_y )` makes a cursor from straight-alpha 32-bit pixels up to 256 by 256, and `window_set_custom_cursor` shows it. Each window keeps its own choice; freeing a cursor that a window shows puts the arrow back.

## Monitors

`monitors_list ( found )` lists every monitor with the primary one first. `monitor_primary ( )` and `monitor_find ( id, found )` read one. Each `monitor` has `id`, `x`, `y`, `width`, `height`, the work area (`work_x`, `work_y`, `work_width`, `work_height`: the area without the task bar), `scale`, `refresh` in hertz (exact, from the display configuration, such as 59.94) and `primary`.

## The drag loop

While the user drags or sizes a window, Windows runs its own message loop inside the window procedure and does not return to the program until the mouse button is let go. Lathe keeps the caller's frame running anyway: the message loop runs on a fiber of its own. `window_pump` switches to that fiber, which takes the waiting messages and switches back. When a drag or size loop starts, the window procedure starts a 1 ms timer, and on every timer tick, size change and move inside that loop it switches back to the caller, so `window_pump` returns and the frame is drawn at the new size before the loop goes on. The timer is limited by the system to about 64 ticks a second, so frames during a drag come at least that often and also with every size change.

There is no flicker: the window class has no background brush, erasing is refused, and painting shows the last presented frame (black before the first one).

## Tests

`window_opens_hidden_with_its_size_title_and_handle`, `window_moves_and_resizes_with_events`, `windows_get_their_own_events`, `window_shown_without_activation_never_takes_focus`, `window_translates_maximize_restore_and_dpi_changes`, `monitors_list_the_primary_first_with_work_areas`, `window_goes_fullscreen_on_a_monitor_and_back`, `window_closed_with_events_waiting_drops_them`, `keys_map_scan_codes_both_ways`, `key_messages_become_key_events_with_repeats`, `held_modifiers_ride_on_later_events`, `text_messages_join_surrogates_and_drop_controls`, `typed_characters_carry_their_letters`, `mouse_messages_become_mouse_events`, `losing_focus_releases_held_keys`, `cursors_are_made_from_pixels_and_chosen_per_window`.

Input method composition, dropped files and raw mouse motion are not yet covered by a test: each needs input from a real device or the shell.

The tests open their windows hidden, or shown without activation, unfocusable and below the other windows. They never send input to the desktop: they post messages to their own windows (`os/window/window_feed`) to drive the event translation, and they never change the display mode or move the cursor.