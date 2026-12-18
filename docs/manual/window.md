# Window

The window side of the OS layer lives in `src/os/window`. Its headers name no Windows type; the Windows declarations it uses are in `src/os/windows/window/window.h`. Everything here runs on one thread, the one that opens the windows.

| Component | Holds |
| --- | --- |
| `os/window/window` | Opening, closing, showing, placing and sizing windows, full screen, the event pump, the native handle |
| `os/window/window_events` | The event queue and the event struct |
| `os/window/monitors` | Monitor list, work areas, scale and refresh rate, per-monitor DPI awareness |
| `os/window/keys` | The `os::key` enum: keys by physical position |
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

Opening a window reports nothing; the first events are the ones that follow.

## Monitors

`monitors_list ( found )` lists every monitor with the primary one first. `monitor_primary ( )` and `monitor_find ( id, found )` read one. Each `monitor` has `id`, `x`, `y`, `width`, `height`, the work area (`work_x`, `work_y`, `work_width`, `work_height`: the area without the task bar), `scale`, `refresh` in hertz (exact, from the display configuration, such as 59.94) and `primary`.

## The drag loop

While the user drags or sizes a window, Windows runs its own message loop inside the window procedure and does not return to the program until the mouse button is let go. Lathe keeps the caller's frame running anyway: the message loop runs on a fiber of its own. `window_pump` switches to that fiber, which takes the waiting messages and switches back. When a drag or size loop starts, the window procedure starts a 1 ms timer, and on every timer tick, size change and move inside that loop it switches back to the caller, so `window_pump` returns and the frame is drawn at the new size before the loop goes on. The timer is limited by the system to about 64 ticks a second, so frames during a drag come at least that often and also with every size change.

There is no flicker: the window class has no background brush, erasing is refused, and painting shows the last presented frame (black before the first one).

## Tests

`window_opens_hidden_with_its_size_title_and_handle`, `window_moves_and_resizes_with_events`, `windows_get_their_own_events`, `window_shown_without_activation_never_takes_focus`, `window_translates_maximize_restore_and_dpi_changes`, `monitors_list_the_primary_first_with_work_areas`, `window_goes_fullscreen_on_a_monitor_and_back`, `window_closed_with_events_waiting_drops_them`.

The tests open their windows hidden, or shown without activation, unfocusable and below the other windows. They never send input to the desktop: they post messages to their own windows (`os/window/window_feed`) to drive the event translation, and they never change the display mode or move the cursor.