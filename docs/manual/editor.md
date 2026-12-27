# The editor

Lathe's editor (`src/workshop`): its window and views, the actions behind every button, the journal behind undo, and the MCP server ([mcp.md](mcp.md)). Several editors on one scene are in [sharing.md](sharing.md).

## The editor window

![The editor playing a new project made from the platformer starter: the player on the ground between its platforms and a crate](../media/editor.png)

```
lathe --editor [--light | --dark]
lathe --editor --scene level.scene [--light | --dark] [--module folder] [--actions file]
lathe --editor --shot editor.png --size 1920x1080 [--reference] [--light] [--zoom percent] [--start] [--workspace 2D|Code|Profile] [--view hierarchy|scene|game|code|console|inspector|ship|content|shortcuts|profiler|layers] [--menu name] [--ship] [--content folder] [--find words] [--audit] [--module folder --play-ticks N] [--profile N]
```

`lathe --editor` with no project, scene or module opens on the start page ([below](#the-start-page)); File > Open project and the recent projects switch projects later in the same window.

`--play-ticks N` plays the scene for N ticks before the shot and pauses (a camera with `temporal` smoothing is drawn until its picture has settled), and `--profile N` records N frames in the Profiler before it ([profiler.md](profiler.md)). Module builds for `--editor`, `do` and `--mcp` go to `build/modules/<project name>` with a project, or `build/modules/<folder name>` without one.

The window is drawn by Lathe's own interface system, in the dark or light theme (`src/workshop/shell`, `src/workshop/views`). By default the theme follows Windows' setting for apps, read when the editor starts and again whenever Windows changes it; Window and Theme, or `theme_use theme=system|dark|light`, picks one, kept in `appearance.lines` in Lathe's settings folder for the next start (only by the editor's window, never by shots or tests). `--light` and `--dark` choose for one run, and shots are dark unless `--light` is given.

The editor draws its own title bar: the menu row is the window's caption, so dragging its empty space moves the window, a double click maximizes it, a right click opens the window's system menu, and dragging an edge or corner sizes it, with Windows' snapping. At its right are Minimize, Maximize (Restore when maximized) and Close, running `window_minimize`, `window_maximize` and `window_close`; Close turns red under the pointer. The window's border follows the theme, its corners are rounded on Windows 11, and its taskbar and title icon is Lathe's mark, drawn by Lathe at 16 and 32 pixels (`src/workshop/emblem`). Its text is Segoe UI and its icons Segoe Fluent Icons, the fonts Windows ships, read from the system's font folder by Lathe's own TrueType reader and drawn by its own rasterizer (`src/fonts/system`); without them the built-in pixel font is used and the icons are drawn as shapes. The game view keeps the pixel font, so games look the same in the editor as shipped.

On Windows copy and paste go through the system clipboard (`src/os/window/clipboard`). A copy is `CF_UNICODETEXT`, UTF-16 with CR LF line ends, which Windows also hands to older programs as `CF_TEXT` in their code page. A paste takes `CF_UNICODETEXT` and falls back to `CF_TEXT`, read in the code page of the copy's `CF_LOCALE` (so Shift-JIS from a Japanese program reads right on an English system), and reaches the editor as UTF-8 with plain line ends. A copy of 64 KB or more is offered by delayed rendering: the window keeps the UTF-8 and makes the UTF-16 only when a program pastes it, and makes it before the window closes, so the text stays on the clipboard after Lathe is gone. A window that turns on `clipboard_watch` hears every change to the clipboard as a clipboard changed event: through `AddClipboardFormatListener` on Windows, XFixes selection events on X11 and the data device's selection on Wayland. Files dropped on the window from Explorer or any other program come through `WM_DROPFILES` as one files dropped event at the point where they were let go, each path as UTF-8, whether the program sent a wide list or an older ANSI one. An input method (IME) builds text in the window's input context: the editor reads it with `ImmGetCompositionStringW` and shows it as a composition with its caret, counted in characters so an emoji is one, types the chosen text once when it is committed, and through `window_text_area` puts the composition at the caret and the candidate list below the line; with text input off the window has no input context, so nothing composes. Each monitor reports its HDR (`src/os/window/monitor_hdr`): whether it can show HDR and whether HDR is on for it in Windows' display settings, its bits per color and SDR white level from the display configuration, and its peak, least and whole-frame luminance and primaries from DXGI (`IDXGIOutput6::GetDesc1`). The Settings view's HDR setting, or `display_hdr`, makes the editor's swap chain HDR10 (10-bit RGB in the ST 2084 color space, BT.2020) or scRGB (16-bit floating point in extended linear sRGB) through `VK_EXT_swapchain_colorspace`, falling back to the other HDR format and then to plain 8-bit sRGB when the graphics card offers none, and gives the swap chain the monitor's primaries and luminance as HDR metadata through `VK_EXT_hdr_metadata`. The editor then draws as before into an 8-bit picture, which one more pass (`src/graphics/encoding`) turns into linear light at the monitor's SDR white level, so the interface is as bright as Windows shows other SDR programs, and from there into PQ in BT.2020 or into scRGB. Lathe has no Direct3D 12 backend, so HDR goes through Vulkan only, and on Linux, where frames reach X11 and Wayland windows as 8-bit copies, the setting keeps plain output.

On Linux the editor opens a Wayland window when `WAYLAND_DISPLAY` names a compositor, and an X11 window otherwise (`LATHE_NO_WAYLAND=1` picks X11 on a Wayland desktop, through XWayland). Either way it is drawn on the GPU with Vulkan and copied into the window through shared memory: `wl_shm` buffers on Wayland, MIT-SHM on X11, with plain PutImage when the X server cannot share (`LATHE_X11_NO_SHM=1` turns sharing off). On Wayland the drawn title bar moves the window and its edges size it, and the cursor follows the compositor's cursor shapes when it offers them. The window draws at the compositor's scale, so text stays sharp at 125, 150 or 200 percent: with `wp_fractional_scale_v1` and `wp_viewporter` it draws at the exact preferred scale into a buffer with that many pixels and shows it at its size on the desktop through the viewport, and otherwise at the whole scale of the outputs it is on (`wl_surface.preferred_buffer_scale`, or the `wl_output` scale) with `wl_surface.set_buffer_scale`. A new scale reaches the editor as a DPI change with the window's new size in pixels, as on Windows, and the monitor reports the same scale. Every monitor is listed as on Windows, the primary first. On Wayland each `wl_output` is one, named by the compositor (`DP-1`), placed and sized through `zxdg_output_manager_v1` with its own scale from its logical size (so 150 percent reads 1.5, not the 2 of `wl_output.scale`), and the window's monitor is the output its surface entered. On X11 they come from RandR (`RRGetMonitors`, or the active CRTCs before RandR 1.5), each by its RandR name with the refresh rate of its mode, its work area `_NET_WORKAREA` clipped to it, and the scale of `Xft.dpi`, or its own from `QT_SCREEN_SCALE_FACTORS` (`DP-1=2;HDMI-1=1`) as KDE sets it; the window's monitor is the one it covers most, and moving onto a monitor of another scale changes the window's scale. Plugging in, unplugging or rearranging monitors, or a panel changing the work area, reaches each window as a monitors change, and a window going onto another monitor as a monitor change. The window's icon, Lathe's mark at 32 and 16 pixels, goes to the compositor through `xdg_toplevel_icon_v1` when it offers it (premultiplied `wl_shm` pictures, given again whenever the window is shown) and to the window manager as `_NET_WM_ICON` on X11; a compositor without the protocol picks the icon itself from the app id `lathe`. Keys type by the keyboard map of the compositor (its XKB keymap) or of the X server: Shift, Caps Lock, Num Lock and AltGr work, and Wayland repeats held keys at the compositor's rate. Dead keys and the Compose key work on both, composed by Lathe itself (`src/os/window/compose`): a dead grave, acute, circumflex, tilde, macron, breve, dot, diaeresis, ring, double acute, caron, cedilla or ogonek puts its accent on the next Latin letter that takes it, Space or a second press types the accent alone, and a letter it does not fit types both; Compose sequences such as Compose ' e (é), Compose o e (œ), Compose s s (ß), Compose e = (€) and Compose - - - (—) work too. On top of that table Lathe reads the Compose files X reads (`src/os/window/compose_file`): `XCOMPOSEFILE`, else `~/.XCompose`, else `$XDG_CONFIG_HOME/XCompose`, else the locale's own file, found through `locale.alias` and `compose.dir` in `XLOCALEDIR` or `/usr/share/X11/locale` (the C locale reads as `en_US.UTF-8`), following `include` lines with `%H`, `%L` and `%S` up to five deep. So the system's thousands of sequences and the user's own work, whole strings included; a later line takes over the same sequence, a line that would cut a longer sequence short is refused, and whatever the files lack falls back to the built-in table. On Wayland an input method reaches the editor through `zwp_text_input_v3`: text it is still building arrives as a composition and the chosen text is typed, as with an IME on Windows, and `window_text_area` tells it where the caret is. On X11 an input method server such as IBus or Fcitx comes in through XIM, spoken by Lathe itself (`src/os/linux/x11_xim`): the server `XMODIFIERS` names (`@im=ibus`) is found by its `@server=` selection and reached over `_XIM_XCONNECT`, messages go both ways in client messages or through a property, and each window gets an on-the-spot input context with its focus and, through `window_text_area`, the caret's place for the candidate list. Key presses go to the server, which builds text the editor sees as a composition and commits the chosen text, typed as on Windows; keys it gives back type as they would without it. Committed and preedit text comes as UTF-8 when the server agrees to it, and otherwise as compound text, which Lathe reads itself with JIS X 0208, KS C 5601, GB 2312, JIS X 0201, the ISO 8859 halves, KOI8-R and UTF-8 segments (`src/os/linux/x11_text`). `LATHE_NO_XIM=1` leaves XIM off. Copy and paste go through the system clipboard, so text moves between the editor and other programs. On Wayland that is the compositor's data device (`wl_data_device_manager`): a copy is offered as `text/plain;charset=utf-8`, `UTF8_STRING`, `text/plain`, `TEXT` and `STRING`, and a paste takes the first of those the other program offers (Latin-1 for `STRING`). On X11 it is the `CLIPBOARD` selection: a copy answers `TARGETS`, `UTF8_STRING`, `text/plain;charset=utf-8`, `text/plain`, `TEXT` and `STRING`, a paste asks for `UTF8_STRING` and falls back to `STRING`, and text larger than one X request goes over in pieces (`INCR`) both ways. The primary selection works as in other Linux programs, apart from the clipboard: text selected in a field or the code editor becomes the selection (`PRIMARY` on X11, `zwp_primary_selection_device_manager_v1` on Wayland, offered under the same names as a copy), and a middle click pastes the selection, at the caret of a field, which it focuses, or where it is clicked in the code editor. Windows has no primary selection, so there a middle click does not paste. Files dragged from a file manager drop onto the window as they do from Explorer: on Wayland through the data device's drag offers, on X11 through XDND 5 (the window is `XdndAware`, reads `XdndTypeList` when a program offers more than three kinds, and answers each position with `XdndStatus`). Either way the window takes only a `text/uri-list`, asks to copy, never to move, reads the list once on the drop and finishes it, and the editor gets the local paths, decoded from `file://` addresses on this machine (`localhost` or its own name), at the point where the pointer let go.

On Linux the editor's text and code fonts come from the system's fonts, chosen by the family and style names inside the font files: Lathe reads the folders fontconfig's configuration lists (`/etc/fonts/fonts.conf`, or `FONTCONFIG_FILE`, and the files it includes) and also looks in `/usr/share/fonts`, `/usr/local/share/fonts`, `~/.local/share/fonts` and `~/.fonts`. The text font is the regular face of the first family found among Segoe UI, Inter, Noto Sans, Ubuntu Sans, Open Sans, Cantarell, Ubuntu, Roboto, Source Sans, Fira Sans, IBM Plex Sans, Lato, Liberation Sans, Arimo, DejaVu Sans, Droid Sans and FreeSans, or else any sans face; the code font is the first of Consolas, JetBrains Mono, Source Code Pro, Fira Mono, Fira Code, IBM Plex Mono, Noto Sans Mono, Ubuntu Sans Mono, DejaVu Sans Mono, Hack, Liberation Mono, Cousine, Ubuntu Mono, Inconsolata, Droid Sans Mono, Nimbus Mono PS and FreeMono, or else any monospace face. The icons come from Lathe's own icon font, drawn on a 16-pixel grid (`src/fonts/builtin/icons`).

| Part | Shows and does |
| --- | --- |
| Menu row | The window's caption: Lathe's mark, the menus ([below](#menus)), the game's name with a project and the scene's file name, which gives up room before anything else, and the window's Minimize, Maximize and Close |
| Tool row | On the left Create, Undo and Redo, each running its action; Create makes a child of the selected entity, or a top entity when nothing is selected, and selects it. In the middle Play, Pause and Step, the ones that cannot run now dim; while playing, Stop takes Play's place, Pause becomes Resume when paused, and the timeline replaces the tools on the left. On the right Ship with a project, and the workspace in use, a choice that lists 2D, Code, Profile and the saved workspaces and runs `workspace_use` for the one picked |
| Views | Hierarchy, Scene, Game, Code, Console, Inspector, Ship ([ship.md](ship.md#the-ship-view)), Content ([below](#the-content-view)), Shortcuts ([below](#shortcuts)), Error List, Output, References and Git Changes ([below](#the-error-list-and-output)), Tests ([below](#the-tests-view)), History ([below](#the-history-view)), Settings ([below](#settings)), Animation, State Machine, Rig and Rove ([animation.md](animation.md)), Table ([below](#the-table-view)), the Profiler ([profiler.md](profiler.md#the-profiler-view)), Layers ([below](#layers)), States ([below](#saved-states)), Presets ([below](#presets)), Mixer ([sound.md](sound.md#the-mixer-view)), Tone ([sound.md](sound.md#the-tone-view)), Wave ([sound.md](sound.md#the-wave-view)), Material ([materials.md](materials.md#the-material-view)), Tutorial ([below](#tutorials)) Network ([networking.md](networking.md#reading-a-shot)), Physics ([physics.md](physics.md#the-physics-view)) and Soft Steps ([physics.md](physics.md#parts-of-cloth-and-soft-bodies)), each a tab in a docked group ([below](#views-and-workspaces)). In the 2D workspace the hierarchy is on the left, the inspector on the right, Scene, Game, Code and Ship are tabs in the middle, and Content and Console share the group below them. Play shows Game and Stop shows Scene again; the Ship button shows Ship |
| Hierarchy | Every entity of the scene as a tree in the order you put them in, new ones last, children indented under their parents, each by its `name` or as "Entity" and the end of its id with an icon for what it is (a camera, a box or circle shape, or a cube for anything else), scrolling when there are more than fit. A parent has an arrow before it: a click on the arrow folds its children away or opens them again. A click elsewhere on the row selects. The Search field above keeps, as a flat list, the entities whose names hold what is typed, whatever its case, as it is typed. The button beside it picks up to four columns to show next to the names: how many components or children an entity has, or any field of the selected entity such as `position.value`. `hierarchy_columns columns="children position.value"` does the same, the choice is kept for every project, and a narrow panel shows only the columns that fit. A double click renames in place: Enter runs `entity_rename`, Escape or a click elsewhere leaves the name. Dragging a row onto another runs `entity_move` to put it under that one, the target marked as the row moves; dropping it below the rows takes it back to the top. Dropped on the top or bottom quarter of a row, where a line marks the place, it runs `entity_reorder id=@... beside=@... [after=true]` to stand right before or after that one, under the same parent or at the top, all of them numbered again in one step. The scene file keeps a top entity's place as a number after `entity` on its first line; a scene without them lists its top entities in the order of their ids. While the game plays, the scene's own entities keep their places and what the game makes comes after them. A right click opens a menu to create a child, rename, move to the top and destroy |
| Code | The code editor ([below](#the-code-editor)) with a tab for each open file, and the problems of the last build of the game code, each with its file, line, column and level, the tab counting the errors. A click on a problem opens its file in the editor at its line. With a module, the `{ }` button at the top opens the game's solution in Visual Studio ([below](#code-in-visual-studio)). A build that works clears the errors |
| Console | Every action run in the window, written as the command that ran it (so it can be run again with `lathe do`) with its answer, and the code swaps, build problems and failed saves, and once each the pictures, materials, models, skies and light shades a scene names that could not be shown, with the reason; the newest last and brightest, scrolled into view. It keeps the newest 500 lines. Below it, a command line runs any action written as a command, such as `field_set id=@5 field=position.value values="1 2 0"`; while typing, the matching actions are listed with their arguments (optional ones in brackets), and Tab completes the first. Enter runs the command; a click elsewhere leaves it in the line. Up and Down go through earlier lines. While the game plays, the line also takes the [game's own commands and settings](scripting.md#commands-and-settings-to-type), which are listed first with their values |
| Scene view | The scene in 2D on a grid, every entity where it stands ([below](#the-scene-view)) |
| Game view | Kept to the game's window shape (the project's `window`, or 16 by 9) and centered, with black around it: the engine's shapes ([play.md](play.md#shapes-and-cameras)), then the shown world's frame and draw systems, run into the view's box each frame with the `view` resource set to its size: the authored scene as the game would draw it, or the play world while playing. A module's drawing is clipped to the view. The bar above it holds Aspect, Stats and Frame rate ([below](#the-game-view)) |
| Status bar | The last action's answer, a warning mark when it was refused; while playing the tick, otherwise the scene's steps and whether it is saved; a build of the game's code running in the background, and git work such as Pushing or Fetching; and the zoom when it is not 100 percent |
| Inspector | The selected entity's icon, name and id with a button that destroys it, and below them, scrolling when they do not fit, each of its components as a section: a header with its name in title case (`shape_2d` shows as Shape 2D, and `game::player` from the game's code as Player, with the full name as its tip) that folds the section away or opens it when clicked, and a button that removes the component; then every field, leaving out those that do nothing for the kind chosen (a sun has no `cone`), its name on the left, its value on the right by its type: a box to check for true and false; a number for each part of a number or a vector of numbers (x, y, z and w), with a swatch before the four parts of a color ([color picking](#picking-colors)): every built-in color field (shapes, sprites, tile maps, lights, camera backgrounds, meshes, the sky's three colors and the start and end of particles) and a game's `vector4` field named `color` or ending in `_color`; a gradient as a bar of keys ([editing gradients](#editing-gradients)); a curve as a graph ([editing curves](#editing-curves)); a list of links, texts, files or vectors as one numbered row each, links and files with a pick button; other values in a field, written as in scene files. A list's parts can also be set alone, counted from nought: `field_set id=@5 field=follow.targets.1 values=@8`. A number can be typed after a click, and is set exactly as typed, or worked out from what is typed (`src/stock/numbers/reckoning`): sums with `+ - * / % ^` and brackets, `pi`, `tau` and `e`, the functions `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `sqrt`, `abs`, `floor`, `ceil`, `round`, `exp`, `ln`, `log`, `log2`, `deg`, `rad`, `min`, `max`, `pow`, `mod`, `clamp` and `lerp`, and `+=`, `-=`, `*=` and `/=` to change the number already there; a mistake leaves the number as it was. It can also be dragged left and right, a hundredth a pixel (one for whole numbers) and kept to thousandths, the pointer showing a resize arrow over it; the whole drag is one step, its value showing in the scene as it moves, and the console logs it once. Where the engine only uses a field within limits, such as a sound's pitch from 0.05 to 8, a number typed or dragged past a limit stops at it. Resting the pointer on a built-in field's name says what the field does. Editing a value and pressing Enter runs `field_set`, one undoable step; a value the field cannot take is refused and the reason shows in the status bar. The remove button on a component's header runs `component_remove`; a click on Add component lists every component the entity does not have yet, with its icon and whether it is for 2D, 3D or the game's own; typing narrows the list, the arrow keys move in it, and Enter or a click runs `component_add`; the destroy button runs `entity_destroy` and drops the selection. Each is one undoable step, so a scene can be built entirely in the window |
| Status bar | The last action's message, after a check mark, or after a warning sign when the action was refused; then, each after a thin rule with its icon, the number of steps and whether the scene is saved (the tick while playing), and the interface's zoom when it is not 100% |
| Tips | Resting the pointer on a tool or a menu entry for 0.6 seconds shows its action's description, with its shortcut |

Lists that can outgrow their room scroll: the hierarchy, the inspector, the console, the content view's folders and files, the Shortcuts view, and the menus and the finder, which stop at the bottom of the window. Nothing moves on its own; buttons, rows, tabs, fields and menu entries ease into their hover color over 0.12 seconds and into their pressed color over 0.06, and back the same way when the pointer leaves.

A text field that holds a value keeps what was typed on Enter and on a click elsewhere. One that runs or makes something, such as the command line, Add component and the names of new states and presets, does it only on Enter. Escape puts either back.

### Zoom

Ctrl and the wheel, or Ctrl+= and Ctrl+-, make the whole interface larger or smaller in steps of 50, 67, 75, 80, 90, 100, 110, 125, 150, 175 and 200 percent, and Ctrl+0 puts it back at 100. Everything scales together and text is drawn afresh at the new size, so it stays sharp. The number pad's plus, minus and 0, and Shift with =, do the same.

| Action | Does |
| --- | --- |
| `zoom_in` | One step larger, up to 200%. Shortcut Ctrl+= |
| `zoom_out` | One step smaller, down to 50%. Shortcut Ctrl+- |
| `zoom_reset` | Back to 100%. Shortcut Ctrl+0 |

They need the editor's window and are not undo steps. `--zoom 150` takes a shot at that zoom.

### Picking colors

![The color picker open under a circle's color in the inspector: the shade square, the hue and alpha strips, the hex and the intensity](../media/picker.png)

A click on a color's swatch in the inspector opens a picker under the field (`src/workshop/views/picker`), and a second click closes it. It holds:

| Part | Does |
| --- | --- |
| Square | Across is how strong the color is, from gray to full; down is how dark, from full to black. A ring marks the color |
| Hue strip | Top to bottom goes round the hues, red, yellow, green, cyan, blue, magenta and back to red |
| Alpha strip | Top to bottom goes from fully seen to fully see-through, over a checkerboard |
| Hex | The color as `#rrggbbaa`; typing `#RRGGBB` or `#RRGGBBAA`, in either case and with or without the `#`, sets it when Enter is pressed or the field is left. Anything else is refused and the status bar says how a color is written |
| Intensity | How many stops, from 0 to 10, the color is brighter than white, for lights and glowing colors: red, green and blue are the color above times two to that power, so one stop doubles them. It is a number field, typed or dragged like the inspector's. A color whose brightest part is above one opens with that part's stops, and the square, strips and hex show the color under it |

A drag in the square or either strip changes the color as the pointer moves, showing it in the scene, and the whole drag is one "Set field" step that undo takes back, as with a dragged number. The hue is kept while the color is gray or black, so dragging back out of the gray does not jump to red. For shots, `--picker shape_2d.color` opens the picker under that field of the selected entity.

A swatch whose color is partly see-through shows the color whole, with a bar along its bottom, white for how much shows and black for how much is clear.

### Editing gradients

![A fire gradient on particles: yellow to red to clear smoke, the middle key picked with its row and its color picker open](../media/gradient.png)

A gradient field (`src/workshop/views/gradient`), such as a particle's `color_over_life`, is a bar showing the gradient over a checkerboard, with a pin under it for each key, the picked one outlined in the color of marks:

| Do | Does |
| --- | --- |
| Click an empty gradient | Starts it with two white keys, at the left and right ends |
| Click between keys | Adds a key there, in the color the gradient already has there, and picks it. A gradient holds eight keys at most |
| Click a key's pin | Picks it |
| Drag a key's pin | Moves it along the bar |

Under the bar, the picked key's row shows which key it is, its swatch, which opens the [color picker](#picking-colors) for that key, its location as a percent of the way along, typed or dragged like any number, and Remove key. Each change is one undoable "Set field" step that sets the whole gradient with `field_set`, and a drag is one step however long. For shots, `--gradient field:key` picks a key, counted from one, and `--picker field#key` opens the picker for a key, counted from zero.

### Editing curves

![A sound's levels drawn as a curve in the Inspector, with the picked key's row under it](../media/curve.png)

A curve field (`src/workshop/views/curve`), such as a sound's `levels`, is a graph of the curve through its keys, the picked key filled in the color of marks. It runs from 0 to 1 across, and from 0, or its lowest key when that is below, up to 1 or its highest key; a line marks zero when keys go below it. The heights stay as they are while a key is dragged. The curve passes each key and never swings past two neighbors, so keys that fall make a curve that falls.

| Do this | To |
| --- | --- |
| Click an empty graph | Start it as a line from 1 down to 0 |
| Click away from the keys | Add a key there and pick it. A curve holds eight keys at most |
| Drag a key | Move it across and up or down |

Under the graph, the picked key's row has its place and its level, typed or dragged like any number, and Remove key. Each change is one undoable "Set field" step, a drag too. `--curve field:key` picks a key, counted from one, for shots.

![The Console under a playing game: every action as the command that ran it, and two of the game's settings offered for the letters typed](../media/console.png)

When no field is being edited, a key, alone or with Ctrl, Shift and Alt, runs the action whose shortcut it is: Ctrl+Z and Ctrl+Y undo and redo, Delete destroys the selected entity, Ctrl+Shift+N creates one, Ctrl+P plays. An action that takes an entity gets the selected one. Every shortcut can be changed ([below](#shortcuts)).

## The content view

![The Content view below the scene: the game's folders as a tree on the left; on the right trees, a material, models, a picture and a recording, each drawn in its tile](../media/content.png)

The Content view (`src/workshop/views/content`) shows the open project's game folder, the one that holds its `project` folder. Above, the path of the folder shown and a Search field; on the left the game's folders as a tree, the shown one marked, each folder with subfolders behind an arrow that folds them away; on the right the folder's entries; below, a line about the picked entry. Each entry is a tile with an icon for its kind, or a small drawing of what is in it: a picture itself, the first frame of a film, a model with its colors and pictures, a material on a ball, painted by its graph or code and its layers, a font as its letters A and g, a recording as its waveform, stretched to its loudest moment, a pattern as it stands, and a scene as its camera sees it (without a camera, from the front right above), with its sky, sun and tile maps but no shadows. A drawing is made anew when its file changes, a model's also when a file beside it does, and a material's when the material it is made from, its graph or code, or a picture it names does; a pattern's or scene's does not follow the models and pictures in it. These are made in the background, pictures first, all but pictures and films by `src/graphics/glimpses` without the graphics card. A material whose graph or code has a mistake in it is drawn without it, a very slow one coarser, and a `shading` file is left out. A file that cannot be read keeps its icon. A file over 48 MB keeps its icon, and so does a compressed sound over 4 MB. The choice at the end of the line below sets how large the drawings are: small (44 pixels), medium (72, the usual) or large (112). Each is made at the size it is shown, so it is sharp on any screen; icons stay 44 pixels. The size is kept with the editor's settings, where Tile size sets it too. Below the drawing is the name, a long one shortened before its ending and whole in the tip; folders come first, each group by name, and names starting with a dot are left out. The kinds come from the ending (`src/workshop/listing`): folder, project, scene, code (`.cpp`, `.h`, `.shade`), picture, sound, actions, replay, workspace, game and pattern files, and plain files.

| Do | Does |
| --- | --- |
| Click a tile | Picks it; the line at the bottom shows its name, kind, size and path |
| Double click a folder | Opens it, through `content_show`, so the console shows it |
| Double click a scene | Opens it in the editor in place of the open scene, through `scene_open`: the open scene is saved first, the new one comes with an empty undo history, the selection is dropped and the scene view frames it |
| Double click code | Opens a `.cpp` or `.h` file in the code editor through `code_edit` ([below](#the-code-editor)); a `.cpp` shows the C++ logo, a `.h` a purple page |
| Double click a model | Makes an entity showing a `.gltf`, `.glb`, `.fbx`, `.obj`, `.dae`, `.3ds`, `.dxf`, `.step`, `.ifc`, `.iges`, `.stl`, `.ply`, `.abc`, `.vdb`, `.blend`, `.kiln` or USD (`.usd`, `.usda`, `.usdc`, `.usdz`) file through `entity_create_model` ([play.md](play.md#models-from-files)). A scan (`.spz`, `.sog`, `.las`, `.xyz`, `.pts` or a `.ply` of splats or points) becomes an entity with a `splats_3d` ([play.md](play.md#splats-and-point-clouds)) |
| Double click an Aseprite or GIF file, or a moving WebP or KTX2 file | Makes an animated sprite from it through `entity_create_sheet` ([importing.md](importing.md#aseprite)) |
| Double click a tree | Shows a `.tree` file in the Tree view through `tree_open`; dropped on the scene, it makes an entity showing the tree ([trees.md](trees.md)) |
| Double click a film | Shows it in the File Viewer through `content_look`; dropped on the scene, it makes a screen that plays it ([film.md](film.md)) |
| Double click a Photoshop file | Makes a character with a sprite for each visible layer through `entity_create_layers` ([importing.md](importing.md#characters-from-layered-art)) |
| Double click a height file | Makes ground that is shown and solid from a `.r16`, `.raw`, `.r8`, `.r32`, `.hgt` or `.asc` file through `heights_add` ([importing.md](importing.md#ground-from-heights)) |
| Double click a Tiled map or an LDtk project | Lays its layers, objects and levels out as entities through `entity_create_map` ([importing.md](importing.md#tile-maps-from-tiled-and-ldtk)) |
| Double click another picture, a film or a font | Shows it in the File Viewer, through `content_look` ([below](#the-file-viewer)) |
| Double click a state machine, a rig, a rove file or a turned sheet | Opens it in its own view |
| Double click a text file | Opens `.txt`, `.md`, `.mtl`, `.cube`, `.strings`, `.style`, `.actions` and the other files kept as text in the code editor |
| Double click a project | Opens that project, as File > Open Project does |
| Right click a file, a folder or empty space | Opens a menu to open, make a file or folder, rename, duplicate, delete and restore; the tree has it too |
| Press F2, Ctrl+D or Delete with the pointer over the view | Renames, duplicates or deletes the picked file |
| Click a folder in the path above | Goes back up to it; the last part of the path is the folder shown |
| Click a folder in the tree | Shows it; a click on its arrow folds its subfolders away or opens them |
| Type in Search | Searches every folder of the game ([below](#searching-labels-and-saved-searches)) |

The view reads its folder and the tree again every 60 frames, so files made outside the editor appear; the tree goes 12 folders deep and lists up to 512 (`browsing_tree`). It never leaves the game's folder. The actions:

| Action | Does |
| --- | --- |
| `content_list [folder=path]` | Lists a folder inside the game's folder, the game's folder when left out: one line for each entry with its kind, its size in bytes and its name, separated by tabs. Needs an open project |
| `content_show folder=path` | Shows a folder inside the game's folder in the Content view. Needs the editor's window |
| `content_tiles size=large` | Sets how large the Content view draws the pictures in its tiles: small, medium or large. Needs the editor's window |
| `content_new path=module/rules/rules.h` | Makes a new file and the folders it needs. A scene and a header start with what they need, any other file starts empty |
| `code_new kind=behavior name=guard [folder=foes]` | Makes a component, behavior, system, resource, event, module or the rules of a match that build as they are, in a folder of its own ([kinds](scripting.md#new-code)) |
| `content_folder path=sounds` | Makes a new folder |
| `content_rename path=art/hero.png name=knight.png` | Renames a file or folder. Files that name it, the open scene included, use the new name |
| `content_duplicate path=art/hero.png` | Copies a file beside itself under a free name |
| `content_delete path=art/hero.png` | Takes a file or folder out of the game and keeps it in `.lathe/deleted`. The open scene and the project file cannot be deleted |
| `content_restore` | Brings back what was deleted last |
| `content_look path=art/hero.png` | Shows a picture, a film or a font of the game in the File Viewer |
| `content_compare [path=art/hero_sketch.png] [by=slider] [stop=true]` | Shows a second picture or film in the File Viewer, beside the first or behind a slider |
| `content_watch [playing=true] [time=2.5] [loop=true]` | Plays or pauses the film the File Viewer shows, or moves to a time in it |
| `scene_open path=file.scene` | Saves the open scene and opens another in its place. It works in the editor and over `lathe --mcp`, refuses the scene already open, a file it cannot read and anything not ending in `.scene`, and leaves the open scene as it was when the new one does not load. Shipping ships whichever scene is open |

A folder is named from the game's folder (`folder=module/rules`) or in full. Either way it must stay inside the game's folder: `..` may step back up within it but not out of it.

### The File Viewer

![The File Viewer on a picture of a tree, with a checkerboard where the picture is clear](../media/file-viewer.png)

The File Viewer (`src/workshop/views/viewer`) shows one picture, film or font. A picture lies on a checkerboard where it is clear. The wheel zooms about the pointer and dragging moves the picture; **Fit** shows all of it and **1:1** puts one of its pixels on one of the screen. **R**, **G** and **B** show one channel alone. A film shows its first picture until **Play** is pressed, and has a bar of time to drag, **Loop** and its sound; it pauses while another view is in front of it or the game plays. A font is shown as a line of text in eight sizes from 12 to 112 pixels, with a field for other words. The line at the top has the size in pixels, a film's length, or the font's name and glyphs, then the size of the file and its place. A file that changes is read again by itself.

![A film in the File Viewer, with its bar of time and Play](../media/file-viewer-film.png)

To compare two, open one, pick the other in the Content view and press the button with the layers, or drag it onto the first. **Beside** shows them next to each other, **Slider** in one place with a line between them to drag. Both move and zoom together, at the same width whatever their sizes, so a small version of a picture can be held against the large one, or a screenshot against the drawing it was made from. Two films run at the same time, with the sound of the first. The second stays while you open other files in place of the first. Drawings and photos to work from can live in the game's folder: a picture nothing uses is not shipped.

![Two pictures side by side in the File Viewer, a tree and a bush, with their sizes and names below](../media/file-viewer-compare.png)

### Searching, labels and saved searches

![The Content view searching for label:metal: a saved search named Metal above the folders, and the two materials with that label](../media/searching.png)

What is typed in Search looks through every folder of the game, not only the one shown (`src/workshop/querying`), and each tile found carries its place in the game's folder as its tip. Each word typed must be in a file's place, in any case; these narrow it further:

| Typed | Keeps |
| --- | --- |
| `kind:picture`, or `t:picture` | Files of that kind: folder, project, scene, code, picture, sound, actions, replay, workspace, game, pattern, file, model, map, font, film or take, one or many (`pictures` works too). Given twice, either kind |
| `label:fruit`, or `l:fruit` | Files that have that label, in any case. Given twice, files with both |
| `note:author`, `note:author=kim`, or `n:` for short | Files with a note of that name, or whose note has that in it, in any case ([below](#notes)) |
| `is:unused` | Pictures, models, sounds, fonts, maps, state machines, ragdolls, rigs, rove files and stances nothing leads to ([below](#what-uses-what)) |
| `in:here` | Only the folder shown, as before searching |

Something else with a colon, such as a kind that does not exist, is said to be wrong rather than finding nothing. A file is labeled in the line below the tiles: pick it, type its labels in Labels, split by spaces or commas, and press Enter; clearing the field takes them away. Labels are kept in `labels.lines` beside the project file, by each file's place in the game's folder and its id, so they go with a picture, model, sound, font or map that moves. The pin beside Search saves what is typed as a saved search, listed above the folders with the query as its tip; a click on one searches for it again. Saved searches are kept in `searches.lines` beside the project file.

| Action | Does |
| --- | --- |
| `content_label path=... [labels="a b"]` | Sets a file's labels; none takes them away. The file must be in the game's folder |
| `content_labels [path=...]` | Lists every label with how many files have it, a tab between, or one file's labels |
| `content_search_save name=... query=... [replace=false]` | Saves a search; a name already kept is written over only with `replace=true` |
| `content_search_forget name=...` | Takes a saved search off the list |
| `content_searches` | Lists the saved searches, name and query split by a tab |
| `content_search [query=...] [name=...]` | Searches the Content view for a query, or a saved search by name; an empty query shows the folder again. Needs the editor's window |

#### Notes

A picture, model, sound, font or map also keeps notes: a name, such as author, source or license, and a line of text. The inspector lists them under Notes for the file picked in the Content view; type `author = Kim Lee` in the last field to add one, change what it says in its field, or take it away with its cross. They are kept in the file's `.asset` file as `note` lines, so they move and are shared with it, up to 32 notes of 512 bytes, and every change is undone like any other.

| Action | Does |
| --- | --- |
| `content_note files="a.png\|b.wav" name=author [value="Kim Lee"]` | Keeps a note with every file named; an empty value takes it away |
| `content_notes files="a.png\|b.wav"` | Lists the files' notes: file, name and value split by tabs |

### Placing files in the scene

![Dragging a picture from the Content view onto the scene view, the carried file's name and where it will land beside the pointer](../media/placing.png)

A picture, model, sound, film, [pattern](#patterns) or [scene](#a-scene-inside-a-scene) can be dragged from the Content view's tiles onto the scene view or the hierarchy. While it is carried, its name follows the pointer with where it will go: over the scene view it lands at the point under the pointer, in 2D on the scene's plane; in 3D on the surface under the pointer, a table, a wall or another crate, else on the ground, or ten units out when the pointer is over neither. In 3D a model or pattern stands on that surface with its lowest part, the parts under it included; over the hierarchy it lands at the middle of the scene. Letting go anywhere else, or pressing Escape, places nothing. The drop runs `entity_place`, one step, and selects what it made:

| File | Becomes |
| --- | --- |
| A picture, in 2D | A `sprite_2d` showing it, flat in the scene |
| A picture, in 3D | An upright `sprite_3d` card one meter high, as Entity > Create sprite from picture makes it |
| A model | A `model_3d` drawing it, as `entity_create_model` makes it |
| A sound | A `sound_3d` playing it from that place |
| A pattern | A copy of it, with everything under it |
| A scene | A copy of all of it, under one entity that places it |
| A film | A `film` playing it, with a `sprite_2d` in 2D or a `sprite_3d` card in 3D that shows it |

Each is named after the file, and a pattern's copy after the pattern's entity. `entity_place path=... [x= y= z=] [space=2d|3d] [parent=@...] [rest="0 1 0"]` does the same from the console or an MCP client, `rest` being the way the surface at that place faces; the path is the file's place in the game's folder, or its whole path inside it. Anything else, or a file outside the game's folder, is refused. For shots, `--carry art/apple.png` shows a file carried over the middle of the scene view.

### Importing files

Files come into the game in three ways, all through the `content_import` action:

- Drag files or folders from Explorer, or on Linux from a file manager, onto the editor window, anywhere on it. They are copied into the folder the Content view shows, and the view comes to the front with the first one picked.
- Click Import in the Content view's bar, or Game > Import. The system's file dialog picks the files, and they go the same way. Linux has no file dialog yet: drag the files in, or use the action.
- Run `content_import files="C:/Downloads/rock.png|C:/Downloads/trees" folder=art` from the console, `lathe do` or MCP. The paths are split by `|`.

A folder comes in whole with its subfolders, leaving out names that start with a dot. A name already taken gets a number (`hero 2.png`); to update a file you imported before, use [Import again](importing.md#importing-changed-files-again) instead. A file already in the folder is not copied again. A model picked by itself brings the files it names that lie in its folder or below, such as its `.bin`, its `.mtl` and its pictures; when a different file has one of those names in the game already, the list says so and the model uses the one that is there. A folder is never imported into itself. Files Lathe has no reader for, like `notes.txt`, are copied as they are.

Every picture (PNG, JPEG, WebP, GIF, TGA, BMP, HDR, EXR, DDS, KTX2, TIFF, IFF, PCX, PICT, and Aseprite and Photoshop as [importing.md](importing.md) tells), model (glTF, GLB, FBX, OBJ, COLLADA's DAE, 3DS, DXF, STEP, IFC, IGES, STL, PLY, USD), sound (WAV, AIFF, FLAC, MP3, Ogg Vorbis, Opus, and MOD, S3M, XM and IT songs), font (TTF, OTF, TTC, OTC) and map (Tiled's TMX, TMJ, TSX, TSJ, TX and TJ, LDtk's LDTK and LDTKL) gets an asset file beside it, with `.asset` added to its name:

```
lathe asset 1
id "da338c6702f824be7394661de440497e"
kind picture
```

The id is 128 random bits from the system, written as 32 hex digits. It never changes, so check the asset files in with the files they sit beside. Import settings ([importing.md](importing.md#import-settings)) go below it as `setting name "value"` lines. The Content view does not show asset files. A file imported together with its asset file, from another Lathe game, keeps its id and its settings.

Dropped and picked files are copied on all cores while the editor stays usable, with the count in the status bar; 1,000 pictures and 100 models come in within a second on the reference PC. A project that closes, or an editor that quits, first lets a running import finish. `content_import` from the console, `lathe do` or MCP returns when its files are in.

The editor scans the game's folder (`content_scan`) when a project opens, after every import and when files come, go or are renamed, also in the background. An asset file is opened again only when its size or date changed. Hidden folders and the `build` folder are left out.

### Files changed outside the editor

![Five pots in the Game view while the game plays, all just turned teal by a new color saved in the material file they share](../media/files-reloaded.png)

While the editor runs, it watches the game's folder. A picture, model or sound changed by another program, saved again from a paint program or exported again from a modeler, is read again in place. The scene view, the Game view, the Content view's tiles and a game playing in the editor show the new one on the next frame, and the status bar names what was reloaded. A change to a file a model reads beside it, such as an `.mtl`, a `.bin` or a picture, reads the model again too. A file caught half written keeps the picture it had until it is whole. New, moved and removed files start a scan. A shipped game can [follow its project](ship.md#changing-files-while-a-shipped-game-runs) the same way.

A scene changed by another program, by `git pull` or by a second copy of the editor is taken in while it is open, within a quarter of a second. Only what changed is taken in, value by value, so an edit you made to another value of the same entity stays. It is one step in the history: undo puts the scene back as it was. An entity that was removed outside stays if you had put something under it, one you destroyed does not come back, and the status bar says how many changes came in and how many of yours were kept. Saving looks at the file first, so the editor never writes over a change it has not taken in. A file that does not read, such as one with merge marks in it, is named in the status bar with its line, and nothing is saved over it until it reads again or is deleted. A scene that is playing goes on as it was started.

| The scan finds | It does |
| --- | --- |
| A picture, model, sound, font, map or animation file with no asset file | Writes one with a new id |
| A file moved or renamed outside the editor, with its old asset file left behind | Moves that asset file beside it when the file's name is the same, so it keeps its id |
| Two files with the same id, after a copy made with its asset file | The file the last scan saw at that path keeps the id; the other gets a new one |
| An asset file it cannot read | Says so in the console and writes a new one |
| An asset file whose file is gone | Removes it |

A scene file starts with a line for each file it uses, holding the id beside the path: `asset "art/hero.png" "da338c6702f824be7394661de440497e"`. When a picture, model or sound has moved with its asset file, or was given the one it left behind, the scene's fields change to its new path as soon as the scan ends, and the console says how many. Without that line, or in a scene written by hand, the path alone is used. Fields of type `lathe::asset` ([scripting.md](scripting.md)) hold the id itself and are written as the path.

Importing and scanning have these actions:

| Action | Does |
| --- | --- |
| `content_import files=paths [folder=path] [clash=stop] [code=false]` | Copies files and folders into a folder of the game, the one the Content view shows when left out, else the game's folder, and writes their asset files. The value has a line for each file brought in: its new path, its kind and its id, separated by tabs. A file that is missing or cannot be copied is named in the message. For `clash` and `code` see [below](#moving-files-to-another-project). Needs an open project |
| `content_again [files=paths] [clash=stop]` | Takes the files the game's files were imported from once more, in place, with their ids and settings kept; every one whose source changed when `files` is left out ([importing.md](importing.md#importing-changed-files-again)) |
| `content_scan` | Scans the game's folder as above. The message counts the assets and what it changed; the value has a line for each asset with its id, kind and path from the game's folder. Needs an open project |
| `content_import_pick` | Opens the system's file dialog to pick files to import. Needs the editor's window |

When the editor is started with `--content`, the view opens at that folder of the game, or picks that file.

### Lists

A `lathe::buffer` field of a component is a list, and the Inspector shows its items. Its row says how many there are; a click on the name opens it. Each item has the control its kind has anywhere else: a number to type or drag, a box to check, a vector, an entity or a file to pick.

- The plus on the list's row puts a copy of the last item at the end, or a fresh one in an empty list.
- The cross beside an item removes it, and those below move up.
- Items are numbered from 0, as in code. An item is moved by dragging its number. A line shows where it will land, and Escape lets go of it.
- More than a hundred items come in pages of a hundred.
- With several entities selected, the items all of them have are shown, and adding, removing and moving happens on every one.

Every change is one undoable step, and all of it works on the running game too. A list of `uint8_t` or `uint16_t` is taken for packed data, such as the cells of a tile map: it shows its size and is written in hex.

A list of structs with several fields shows them by name below each item. The path of one goes on after the item's number, `game::route.stops.2.wait`.

A `lathe::map` field looks the same, with each entry's key in place of the number and its value beside it. The entries stay in the order of their keys, so typing another key moves the entry, and there is nothing to drag. A key that another entry has is refused. The plus brings the first key that is free; an entry keyed by an entity starts without one. An entry's two sides are `game::stall.prices.0.key` and `game::stall.prices.0.value`.

| Action | Does |
| --- | --- |
| `list_add field=type.field [place=n] [values=...] [id=@id]` | Puts an item in, at the end without `place` |
| `list_remove field=type.field from=n [id=@id]` | Takes one out |
| `list_move field=type.field from=n place=n [id=@id]` | Moves one to another place |
| `field_set id=@id field=type.field.n values=...` | Sets one item, counted from 0 |

In a scene file a list is one line with the values of its items in a row, `@4 game::route.steps 3 -1 70000`. Deleting an entity empties the items that named it, and a placed pattern's items name the entities of its own copy.

### Values without code

![The Inspector on a cart whose Delivery component is no longer in the code, with its address and parcels under Values without code](../media/values-without-code.png)

A scene can hold values that the game's code has no place for: a component was removed or renamed, a field is gone, or the code has not been built yet. The scene opens all the same. Those values are kept, saved with the scene as they were, and go back in place as soon as the code has their component and field again. The console says how many there are when a scene opens and after a build.

The Inspector shows an entity's under Values without code, below its components, grouped by component. The button on the header drops them. A mistake in an engine component's name or field is still an error with its line, since the engine does not lose components.

| Action | Does |
| --- | --- |
| `leftovers_list` | Lists them, one a line as in the scene file |
| `leftovers_drop [id=@id] [type=name]` | Drops those of one entity, or of all without `id`; `type` keeps it to one component. One undoable step |

### Moving files to another project

A `.parcel` is one file that holds files of a game with every file those need: a model with its buffers, its pictures and its body, a map with its tilesets, a scene with everything in it. Pick a file or a folder in the Content view and click Export in the row below the files, then pick where to save it. In the other project, import the parcel like any file: drop it on the window, click Import, or run `content_import`.

Every file goes to the place it had, counted from the game's folder, so names inside scenes, models and code still fit. Ids, notes and import settings come along, with the settings a file took from its folder written into its own asset file.

- A file that is already there with the same bytes is left alone, so importing a parcel again after a change brings only what changed.
- When a file there differs, nothing is written until you choose. Keep Mine brings the others. Take Theirs replaces the game's own and puts the old ones in `.lathe/replaced`, at the same places; that folder keeps the last one replaced.
- A file whose id the game already has at another place gets a new id.
- Code and programs are left out until you click Bring Code, since the editor builds and runs the code of a game. Bring them only from someone you trust. Export takes code only when you pick the code itself.
- A parcel with a name that leads out of the game's folder, a hidden name or a name Windows reserves is refused whole, and so is a damaged one.

![The Content view asking about a parcel: one file in it, star.png, differs from the game's own, with Keep Mine and Take Theirs](../media/parcel.png)

| Action | Does |
| --- | --- |
| `content_export files=paths [to=file]` | Writes the files and folders, split by `\|` and named from the game's folder, with what they need into one `.parcel`. It goes to `build/exports` and takes the first file's name when `to` is left out. The value is the file it wrote. Needs an open project |
| `content_import files=parcel [clash=stop\|keep\|take] [code=true]` | Brings a parcel in. `stop`, the default, brings nothing when a file differs |

### What uses what

The scan also reads the names of files out of scenes, patterns, code, models, materials, maps and state machines, so the editor knows which file uses which. A model also uses the `.body`, `.motions` and `.flesh` files beside it, and through them the models it borrows clips from. The inspector shows it for the file picked in the Content view: the files that use it, the files it uses, and names it holds that lead to no file, or that nothing uses it. A click on one goes to it.

![A mushroom picture picked in the Content view; the inspector lists the two scenes and the code file that use it](../media/what-uses-what.png)

Searching for `is:unused` lists the pictures, models, sounds, fonts, maps, state machines, ragdolls, rigs, rove files and stances that no scene, code or other file leads to.

![The Content view searching for is:unused: a key, a star, a bush, a sign and a sound that nothing leads to](../media/unused-files.png)

Under **Used by**, type part of a file's name and click it to use that file instead, in every scene, map, model, material and piece of code that names this one. A click on a missing name does the same for a file that was lost. It is one step to undo. Names inside binary files (`.glb`, `.fbx`) cannot be changed and are counted in the message; a model or material can only name files in its own folder or below.

![The inspector of a picture used by a scene, with another file typed in to take its place](../media/replace-file.png)

A name in code counts when it is in quotes, as a path or as the name of a sound in the `sounds` folder. A name the game puts together while it runs cannot be seen, so look before deleting an unused file.

| Action | Does |
| --- | --- |
| `model_export path=... to=... as=... motion=... share=... replace=...` | Writes a model of the game as a `.glb`, `.gltf`, `.fbx`, `.usda`, `.usdc` or `.usdz` file, or with `share` a simpler copy of it ([play.md](play.md#models-from-files)) |
| `content_uses file=...` | Lists the files a file names, one path per line |
| `content_users file=...` | Lists the files that name a file |
| `content_replace file=... with=...` | Makes every file that names the first name the second instead; the first may be missing |
| `content_unused` | Lists the unused files with their sizes in bytes |
| `content_held` | While the game plays, lists the files its code loaded ahead with `assets.load`, each loading, ready, failed (and why) or no longer wanted |
| `content_missing` | Lists names that lead to no file, each after the file that holds it |
| `content_check` | Runs the project's [checks](importing.md#checks) and lists what is wrong: the check, the file, then what is wrong with it |

## Menus

![The Entity menu open over the scene view, with its Physics group and the joints inside it, every entry an action](../media/menus.png)

The menu bar is made from the actions: each action's menu place, such as `Entity/Destroy`, puts it in that menu, in the order File, Edit, Entity, Component, Play, Game, Git, Profile, Window, then any others; File also lists the recent projects. An entry shows the action's title and shortcut and is dim when the action cannot run now, because nothing is selected, the game is not playing, or there is no project. An argument that takes an entity gets the selected one. A menu place with more parts, such as `Entity/Physics/Rope`, puts the action in a group: one row with an arrow, which opens beside the menu when the mouse points at it. An action whose one open argument is a choice is a group with an entry for each choice, such as Theme under Window; so is one whose argument is `listed`, such as the kinds of joint under Physics, though it runs with its default when called without it. Window also lists every view by its name, the open ones marked, and picking one shows it. An action that needs more, such as `view_move` or `play_hold`, ends in three dots: it shows the console with the command written in its command line, to finish and run.

Pressing a title opens its menu and pressing it again closes it; while one is open, moving over another title opens that one. A press anywhere outside the menu, or Escape, closes it. The open menu holds the pointer, so nothing under it is hovered or clicked.

## The finder

![The finder over the editor, finding actions and settings for "co"](../media/finder.png)

Ctrl+K, or Edit and Find, runs `finder_open` and shows the finder over the editor (`src/workshop/finding`), its field ready to type in. As it is typed it lists, up to 12, the actions whose name, title or keywords hold the words, with their shortcuts and dim when they cannot run here; the settings whose names or keywords hold them, such as Tick rate or Theme, which open the Settings view at their page; the scene's entities whose names hold them; and the files of the game's folder whose paths hold them, all without regard to case. A name that is exactly the words comes first, then names that start with them, names that hold them, and those found by a keyword or a folder. Enter picks the first and a click picks any: an action runs, on the selected entity when it takes one, or is written into the console's command line when it needs more; an entity is selected; a scene is opened with `scene_open`; any other file is shown and picked in the Content view. Escape, or a press outside it, closes the finder. It reads the game's files when it opens, up to 4,096, leaving out names that start with a dot. Starting the editor with `--find` opens it with words typed.

### Picking what a field points at

![The finder picking an entity for a child's parent: None and the other entities, the field's pick button beside it in the inspector](../media/reference.png)

A field that points at an entity, and a text field that names a file of a known kind, have a pick button (a magnifier) beside them in the inspector. A link field shows the name of the entity it points at, or None, and its `@id` when clicked to type. The pick button runs `field_pick id=@... field=type.field`, which opens the finder to pick for that field alone, saying what it picks for above the field to type in:

| Field | The finder lists |
| --- | --- |
| A link to an entity, such as Parent's Entity or a navigation agent's Mesh | None, then the scene's other entities, not the one the field belongs to |
| A picture, such as a sprite's, a tile map's, the sky's or particles' Picture | None, then the game's pictures: PNG, JPEG, WebP, GIF, TGA, BMP, HDR, EXR, DDS, KTX2, TIFF, IFF, PCX, PICT, Aseprite and Photoshop files |
| A model (`model_3d.path`) | None, then the game's glTF, FBX, OBJ, DAE, 3DS, DXF, STEP, IFC, IGES, STL and PLY models |
| A scan (`splats_3d.file`) | None, then the game's SPZ, SOG, LAS, XYZ, PTS and PLY files |
| A sound (`sound_3d.clip`) | None, then the game's WAV, AIFF, FLAC, MP3, Ogg Vorbis and Opus sounds, tracker songs and its [sound sets](sound.md#sound-sets) |

Typing narrows the list, Enter picks the first and a click picks any; the pick is one undoable `field_set` step. None clears a link, or empties a file. Escape or a click outside closes the finder without picking, and Ctrl+K opens the plain finder again. A game's own text field gets the same button when it is named `picture`, `model`, `sound`, `font` or `map`, or ends in one after an underscore, such as `hit_sound`. `field_pick` refuses a field that holds neither a link nor a file, and is not an undo step.

## Views and workspaces

![The Code workspace: the scene with the Code and Game tabs above the Error List, the hierarchy and inspector at the sides](../media/docking.png)

The views (`src/workshop/docking`) are arranged as a tree: each split holds two parts side by side or stacked, and each leaf is a group of tabs showing one view at a time. One side of a split keeps its size in pixels and the other takes the rest; neither is made smaller than 120 pixels. When a group's tabs do not fit across it with their names, the tabs not shown shrink to their icons, each name kept as the icon's tip, and the shown tab keeps its name; given room again, the names come back. A name is never cut short.

| Do | Does |
| --- | --- |
| Click a tab | Shows its view. The shown tab of the group last clicked carries the accent along its top |
| Drag a tab | Takes its view out of its group; while it is dragged the view's name follows the pointer and the place it would go is marked in a see-through accent. Over another group's tabs or middle it joins them as a tab; near one of its four edges it splits that group, the view taking that side at 320 pixels. A group left empty goes away with its split. Letting go runs `view_move`, so the console shows it. Let go outside every Lathe window, it opens in [a window of its own](#windows-of-their-own) there |
| Click the cross on the shown tab, or middle click any tab | Closes its view |
| Right click a tab | A menu that closes it, closes the group's other tabs, opens it in a window of its own or docks that window again, or opens a view beside it |
| Click the plus after the tabs | Lists every view with its icon, the open ones marked. Picking one shows it, in this group when it was closed. The Window menu lists them too |
| Drag the gap between two groups | Sizes them, with the pointer shown as a resize arrow over the gap |

Arranging is done by actions, so `view_move`, `view_show`, `view_close` and the workspaces can be run from the console or an agent. They need the editor's window. Ctrl+Z takes back the last change to the panels, whether one was moved, opened, closed or resized, and Ctrl+Y does it again. Scene edits and panel changes are undone in the order they were made, and dragging a divider is one step.

| Action | Does |
| --- | --- |
| `view_show view=console` | Picks a view's tab, or opens a closed view as a tab beside the scene view; the Error List, Output, References, History, Animation, Table, Profiler, Network, Physics and Soft Steps open beside the Console instead. The views are `hierarchy`, `scene`, `game`, `code`, `console`, `inspector`, `ship`, `content`, `shortcuts`, `errors`, `output`, `references`, `changes`, `history`, `settings`, `animation` ([animation.md](animation.md#the-animation-view)), `table` ([below](#the-table-view)), `profiler` ([profiler.md](profiler.md)), `layers`, `states`, `interface`, the game's interface at any screen size ([interface.md](interface.md#the-interface-view)), `mixer` ([sound.md](sound.md#the-mixer-view)), `network` ([networking.md](networking.md#reading-a-shot)), `tone` ([sound.md](sound.md#the-tone-view)), `wave` ([sound.md](sound.md#the-wave-view)), `physics` ([physics.md](physics.md#the-physics-view)), `steps`, the Soft Steps view ([physics.md](physics.md#parts-of-cloth-and-soft-bodies)), `machine`, the State Machine view ([animation.md](animation.md#the-state-machine-view)), `rig`, the Rig view ([animation.md](animation.md#the-rig-view)), `rove`, the Rove view ([animation.md](animation.md#the-rove-view)), `material` ([materials.md](materials.md#the-material-view)), and `tree` ([trees.md](trees.md)) |
| `output_show from=imports` | Shows the Output view with what the build, Lathe, the imports or the checks said (`build`, `lathe`, `imports`, `checks`) |
| `view_close view=inspector` | Closes a view. The last open view stays open |
| `view_move view=game to=scene side=right` | Docks a view into the group holding another: `side=middle` (the default) as a tab, `left`, `right`, `top` or `bottom` beside it |
| `view_detach view=game x=1920 y=0 width=1280 height=720` | Opens a view in a window of its own, at a place on the desktop in pixels |
| `view_attach view=game` | Puts every view of the window holding this one back into the main window |
| `workspace_use name=Code` | Arranges the views as a workspace. Built in are 2D, 3D (a large scene with the Material view beside it), Animate (the scene over a tall Animation view, with State Machine), Interface (the Interface view in the middle), Code, and Profile (the game and scene over the Profiler, [profiler.md](profiler.md)); others are saved ones |
| `layout_reset` | Puts every panel back where it started, at its first size; Window and Reset layout runs it, and undo takes it back |
| `workspace_save name=Mine` | Saves the arrangement as `Mine.workspace` in the `workspaces` folder of Lathe's settings |
| `component_show type=arrive_3d` | Opens one component of the selected entity in the inspector and folds its others away |

### The tool bar

The buttons left and right of the play buttons are yours to choose. Right click the tool bar:

| Entry | Does |
| --- | --- |
| Move left, Move right | Moves the button under the pointer, past the play buttons too |
| Show its name | Puts its name beside its picture |
| Take off tool bar | Removes it |
| Choose buttons... | Opens the Shortcuts view. Pick any action there and press Add to tool bar |
| A saved tool bar | Shows its buttons |
| Save tool bar... | Keeps the buttons under a name |
| Reset tool bar | Puts Create, Undo, Redo, Build and Ship back |

A button does what the action's shortcut would do: it works on what is selected. It is hidden while its action cannot run at all, such as Ship while the game plays, and the last ones are left out when the window is too narrow. An action that has to be given something is added with it from the console: `toolbar_add line="object_make kind=cube" side=right words=on`. The other actions are `toolbar_move`, `toolbar_remove`, `toolbar_use`, `toolbar_save` and `toolbar_reset`.

The tool bar and the saved ones are in the `toolbars` folder of Lathe's settings, for every project on this computer.

A workspace file names the arrangement and writes the tree from the top, a split before its two sides:

```
lathe workspace 1
name "Code"
split across first 240
group 0 hierarchy
split across second 360
split stacked second 300
group 0 code scene game
group 0 console ship content
group 0 inspector
```

`split across` puts its sides left and right, `stacked` top and bottom; `first` or `second` says which keeps the size that follows. `group` gives the shown tab's place and then the views. A view in two groups, a name that is not a view, a shown tab out of range, a split missing a side, splits nested deeper than 24 and lines after the last group are refused with the reason.

The editor saves its arrangement to `workspaces/last.workspace` half a second after it changes and starts with it the next time. The window's place, size and whether it was maximized are kept the same way in `window.lines`, and a window from a screen that is no longer connected opens on the nearest one. `--size` opens at that size instead and leaves the saved place alone; `--workspace` picks one instead, and shots and tests use only the built-in ones and never read or write the settings folder.

### Windows of their own

A view can stand in its own window (`src/program/outposts`), on another screen for instance: drag its tab out of the editor, or right click the tab and pick Open in own window. The window takes the name of the view it shows. It can hold several views, docked and split as in the main window, and tabs are dragged between windows either way. Up to eight can be open.

Every window shows the same scene, selection and history, and shortcuts work in whichever is in front. A game played in a Game view of its own window takes the mouse and keys there. Closing a window docks its views again, and Ctrl+Z undoes opening and docking one like any other change to the panels.

Workspaces keep their windows, and the editor opens them again where they were, moved onto the nearest screen when theirs is gone. In a workspace file each window is a line with its place and size, followed by its own tree:

```
window 1920 0 1280 720
group 0 game
```

## Shortcuts

![The Shortcuts view: every action under its menu, with what it does and its keys in a field](../media/shortcuts.png)

Each action is registered with its own shortcut, and any can be changed. Window > Project > Shortcuts, or `view_show view=shortcuts`, opens the Shortcuts view (`src/workshop/views/shortcuts`): every action under the menu it is in, with its title, what it does and its keys, or "none". The bar of each menu says how many of its actions have keys, and a click on it folds them away; a search opens every menu that has a match. The Search field keeps the actions whose title, name or keys hold what is typed, whatever its case.

| Do | Does |
| --- | --- |
| Click an action's keys | Picks the action, its title in the color of marks, and waits, showing "Press keys"; while it waits no shortcut runs |
| Press keys | With Ctrl, Shift and Alt held as wanted, runs `shortcut_set` with them; keys another action has are refused, the reason in the status bar |
| Escape, or a click elsewhere | Stops waiting and leaves the keys as they were |
| Click Find by keys, then press keys | Leaves only the action those keys run, or says that no action runs on them; Show all brings the others back |
| Import... | Picks an exported file and takes every shortcut from it |
| Export... | Picks a folder and writes the changed shortcuts there as `shortcuts.lines` |
| Clear | Shown while the picked action has keys: takes them away |
| Reset | Shown while the picked action's keys are not its own: gives them back through `shortcut_reset` |
| Reset all | Shown while any action's keys are not its own: gives every action its own back |

| Action | Does |
| --- | --- |
| `shortcut_set action=edit_undo keys=Ctrl+Shift+U` | Gives an action the keys that run it, written as `Ctrl+`, `Shift+` and `Alt+` in that order and then one key; leaving `keys` out takes the shortcut away. Keys another action has, an action that does not exist and keys written another way are refused with the reason. It is not an undo step |
| `shortcut_reset [action=edit_undo]` | Gives an action its own shortcut back, or every action when none is named; Edit and Reset shortcuts runs it for all. One action's own keys are refused while another action has them. It is not an undo step |
| `shortcut_export path=C:/shared` | Writes the shortcuts that differ from their actions' own to a file, or into a folder as `shortcuts.lines` |
| `shortcut_import path=C:/shared/shortcuts.lines` | Takes every shortcut from an exported file; actions it does not name get their own back. A file of another kind is refused and changes nothing. It is not an undo step |

The editor window keeps the shortcuts that differ from each action's own in `shortcuts.lines` in Lathe's settings folder, written after each change and read when it starts, so a shortcut set back to its own is dropped from the file:

```
lathe shortcuts 1
shortcut edit_undo "Ctrl+Shift+U"
shortcut entity_destroy ""
```

A line naming an action that no longer exists, or keys another action has taken, is passed over. Shots and `lathe --mcp` never read or write the file; over MCP a change lasts as long as the server.

## The scene view

![The scene view: three shapes on the grid, the selected circle outlined in blue with its corner and turn handles](../media/scene-view.png)

The scene view (`src/workshop/views/scene`) draws the scene in game units, x to the right and y up, on a grid whose lines step by fives as the view zooms, with the axes marked. Every entity of the scene is a box at its place, by the same world transform the game draws with ([play.md](play.md#shapes-and-cameras)): its `position`, `scale` (one unit when it has none) and `rotation_2d` combined with its parents'. A sprite's box is its picture's, by its `size` and `pivot`, and a ribbon's goes around its outline, so a click anywhere on the picture picks it and its handles stand on its corners. An entity with a `shape_2d` is filled in its color. Entities are drawn from the deepest to the nearest, as in the game. An entity without a position stands at its parent's place, or at the origin. The selected entity keeps its place among them, so a selected floor does not hide what stands on it, and its outline, handles and name are drawn over everything in the color of marks. The first time the view is shown it frames the whole scene.

| Do | Does |
| --- | --- |
| Click an entity | Selects it, as in the hierarchy: anywhere on its box, turned as it is, and at least 12 pixels across, the one drawn on top where boxes overlap. A click on nothing clears the selection |
| Shift and click an entity | Adds it to the selection, or takes it out when it is already in ([selecting many](#selecting-many)) |
| Drag on nothing | Draws a box; letting go selects every entity whose middle is in it. With Shift or Ctrl held the box adds to the selection |
| Drag an entity | Moves it with the pointer, keeping where it was grabbed; the whole drag is one undoable step, "Move entity", that sets `position_2d.value` when the entity has one and `position.value` when it does not (adding the component if it has neither). A click that does not move is not a step. Dragging one of several selected moves them all by the same amount, one "Move entities" step |
| Drag an arrow | The selected entity has a red arrow across and a green one up: dragging one moves the entity along it alone |
| Drag the turn handle | The selected entity has a round handle above it: dragging it turns the entity to face the pointer, one "Turn entity" step setting `rotation_2d.angle` |
| Drag a corner handle | Sizes the selected entity about its middle so the corner follows the pointer, one "Size entity" step setting `scale_2d.value` or `scale.value`. A sprite with a `stretch_2d` gets another `sprite_2d.size` instead, so its kept edges stay as they are, except while the animation view records, which keys the scale. An entity too small on screen has no corner handles until the view is zoomed in |
| Hold Ctrl while dragging | Snaps: a move to the grid's step, a turn to 15 degrees, a size to quarter units |
| Wheel | Zooms by a fifth per notch about the point under the pointer, from 4 to 1,024 pixels a unit |
| Drag with the right or middle button | Pans |

What the pointer would grab is outlined, and the cursor shows what a drag would do: move, size along a corner, or turn.

While the game plays, the view shows the play world and nothing can be moved. Sprites and tile maps are drawn with their pictures, and a click anywhere on a map's tiles picks it. Bones are drawn as kites from joint to tip and skinned sprites as their bent meshes; dragging a bone's body turns it ([animation.md](animation.md#in-the-editor)).

### Selecting many

![Two entities selected at once: both rows marked in the hierarchy and both outlined in blue in the scene view](../media/selecting.png)

Several entities can be selected at once (`src/workshop/choosing`). The last one picked is the one the inspector and the handles show; every selected one is marked in the hierarchy and outlined in the scene view.

| Do | Where | Does |
| --- | --- | --- |
| Click | Hierarchy, scene view | Selects that one alone |
| Ctrl and click | Hierarchy | Adds the row, or takes it out when it is already selected |
| Shift and click | Hierarchy | Selects every row from the one shown to the one clicked |
| Shift and click | Scene view, 2D and 3D | Adds the entity, or takes it out; Ctrl stays for snapping while dragging |
| Drag on nothing | Scene view, 2D | Selects what a box holds, adding to the selection with Shift or Ctrl |
| Delete | Anywhere | With several selected, runs `selection_destroy` in place of `entity_destroy` |
| Ctrl+G | Anywhere | Groups the selected ones through `selection_group` |

| Action | Does |
| --- | --- |
| `selection_set ids="@1 @2"` | Selects those entities, split by spaces or commas, the last the one shown; none clears the selection. An id not in the document is refused |
| `selection_destroy` | Destroys every selected entity, children before their parents, as one step. A selected entity with a child that is not selected is refused before anything is destroyed. Entity > Destroy selected |
| `selection_group [name=Group]` | Makes an entity in the middle of the selected ones and moves them under it, each staying where it stood, as one step; the group goes under their parent when they share one and is selected. Entity > Group, Ctrl+G |
| `selection_merge [name=Merged] [keep=true]` | Writes the selected meshes and models as one `.glb` in the game's `models` folder and puts it in their middle, as one step. Pieces with different material files become one model each. An entity that only draws is taken away; one that does more, such as holding a collider, a script's component or children, stays and stops drawing. With `keep` they all stay as they are. Pieces with an `animation_3d`, `values_3d` or `finish_3d` are refused. Undo brings the pieces back and leaves the file. Entity > Merge into one model |

Alt+Left selects what was selected before, and Alt+Right goes forward again (`selection_back`, `selection_forward`, in the Edit menu). The last 100 are kept while the scene is open. Entities that are gone are passed over, and what changes while a box is drawn counts once.

An action given an entity's `id` from a shortcut gets the one shown.

With several selected, the inspector edits them all. Its title says how many; it shows only the components every one of them has, with the values of the one shown and a dash (—) where theirs differ. Changing a field sets it on every one as one step through `selection_field_set`. Typing or dragging one part of a vector or color changes only that part, each entity keeping its other parts. A component's remove button and Add component work on every one (`selection_component_remove`, `selection_component_add`), and the destroy button destroys them all. The list button beside it shows them in the Table view.

| Action | Does |
| --- | --- |
| `selection_field_set field=type.field values=... [part=n]` | Sets a field on every selected entity as one step, adding its component where it is missing; with `part`, only that part, counted from nought |
| `selection_component_add type=...` | Adds a component to every selected entity that lacks it, one step |
| `selection_component_remove type=...` | Removes a component from every selected entity that has it, one step |

### Pinning fields

Right click a field in the inspector and pick Pin to the top. It then stands in a part named Pinned, above the components, whenever what is selected has it, and no longer in its component's part. A tip on its name says which component it is from. The same menu moves it up and down and unpins it. It works with several entities selected and while the game plays. Lists and the rows a component draws in a way of its own cannot be pinned.

`field_pin field=light_3d.intensity [pin=on] [at=0]` does the same. The pinned fields are in `pins.lines` in Lathe's settings, for every project on this computer.

### Hiding and locking

![A tea stall with its brass pot hidden and one cup locked: closed eyes on the three Pot rows, a lock on the Cup row, and no pot in the 3D scene view](../media/hiding.png)

An entity can be hidden from the scene views or locked against picking (`src/workshop/hiding`). To take one out of the game as well, [turn it off](world.md#turning-entities-off). Neither changes the scene or the game: a hidden entity still plays, and nothing about either is a step to undo. Hiding a parent hides its children, and locking a parent locks them. A hidden entity is neither drawn nor picked in the 2D and 3D scene views; a locked one is drawn but clicks and drawn boxes pass through it, so what stands behind it can be picked. Both stay selectable from the hierarchy.

Each hierarchy row has an eye and a lock at its right end, shown while the pointer is over the row and always on a row that is hidden or locked, drawn in the accent tone when on. A click on either toggles it for that entity.

| Action | Does |
| --- | --- |
| `entity_hide [ids="@1 @2"] [hidden=true\|false]` | Hides the entities named, or the selected ones, or shows them again; with `hidden` left out it toggles. Edit > Hide, H |
| `entity_lock [ids="@1 @2"] [locked=true\|false]` | Locks or unlocks them the same way. Edit > Lock, L |
| `view_show_all` | Shows every hidden entity and [layer](#layers) again; locks stay. Edit > Show all, Shift+H |
| `pick_filter components="mesh_3d shape_2d"` | Lets only entities with one of those components be picked in the scene views; none lets everything be picked again. A name that is not a component is refused |

What is hidden, locked and filtered is kept per project in `view.lines` in the project's folder, beside the project file, so it is the same when the project opens again and is never part of a scene. The file holds a `lathe view 1` line, then a `hidden` line and a `locked` line of entity ids, a `pick` line of component names in quotes, and a `sketches_off` line of the names of [sketches](#sketches) that are off, or a `sketches_hidden` line when all are. The ids the editor makes are random 64-bit numbers, so one file serves every scene of the project.

### Layers

![The Layers view: Scenery locked, Props hidden and Lighting on the lamp that is selected, with the bench gone from the 3D scene view](../media/layers.png)

A layer is a tag: a mark with a name that any number of entities can have. A tag is made in the Layers view (`view_show view=layers`, opened beside the hierarchy) by typing its name into **New tag**, in small letters, digits and `_`, and is kept in the project file as a line such as `tag "enemy"`. The game's code can ask for it by that name ([world.md](world.md#tags)). A tag can also be a component with no fields in the game's code (`src/workshop/layering`, `src/workshop/tagging`):

```cpp
struct [[lathe::tag]] scenery {

};
```

The view lists the tags of the project and of the game's code, a tag from code by its name without the namespace, with how many entities of the open scene have each. The mark at the end of a row is a check when everything selected has the tag and an empty circle when something has not; a click gives the tag to the whole selection or takes it away, as one step to undo. An entity may have several tags, and the inspector shows them with its components. A tag of the project that nothing in the open scene has can be taken off the list with the bin. Each row also has an eye and a lock that hide or lock all of those entities and their children in the scene views, as `entity_hide` and `entity_lock` do for one ([above](#hiding-and-locking)); a click on the name selects them.

| Action | Does |
| --- | --- |
| `tag_make name=enemy` | Adds a tag to the open project |
| `tag_drop name=enemy` | Takes a tag off the project's list; refused while an entity of the open scene has it |
| `entity_tag name=enemy [ids="@1 @2"] [on=toggle\|true\|false]` | Gives entities a tag or takes it from them, the selection when `ids` is left out; `toggle` gives it unless all have it already |
| `layer_hide layer=scenery [hidden=true\|false]` | Hides a layer in the scene views or shows it again; with `hidden` left out it toggles. Shift+H (`view_show_all`) shows hidden layers too |
| `layer_lock layer=scenery [locked=true\|false]` | Locks or unlocks a layer the same way |
| `layer_select layer=scenery` | Selects every entity of the open scene in the layer |

`layer` takes the tag's name with or without its namespace (`scenery` or `game::scenery`); a name that is not a tag, or a component with fields, is refused. The list of tags belongs to the project, so adding or deleting one is no undo step, as with its other settings; a deleted tag comes back by typing its name again. Hidden and locked layers are kept in `view.lines` with the rest, as `hidden_layers` and `locked_layers` lines of tag names. In the picture a yard's ground and lamp posts are tagged `scenery`, its bench `props` and its lamps `lighting`.

### The Table view

![The Table view below the scene: a row for each entity with a 2D shape, its kind and color in columns ready to edit](../media/table.png)

The Table view (`src/workshop/views/table`, `view_show view=table`) lays a component out as a table: a row for each entity and a column for each field. With several entities selected the rows are those; with one or none, every entity in the scene that has the component. Show picks which, from those the rows share, or a data table ([below](#data-tables)). Each cell is the field as written in scene files, typed over and set with Enter as one `field_set` step for that entity alone, a list of names for a field that has them, or a box to check for true and false. A color shows a swatch beside its numbers. A click on a row's name selects that entity when several are not selected already. Columns share the view's width, between 96 and 220 pixels each.

### Data tables

![The Table view with weapons.csv open: a row each for its weapons, their title, damage and kind ready to type over](../media/data-table.png)

![A table of curves: each cell draws its own, and the rifle's climb is open beside the table](../media/curve-table.png)

A double click on a `.csv` or `.tsv` file in the Content view, or the name of any table under Show, opens it in the Table view (`src/workshop/views/rows`). Show lists every table the game's code reads ([scripting.md](scripting.md#data-tables)). Each cell is typed over and set with Enter, true and false are boxes to check, a cell for a `lathe::curve` draws its curve and opens it beside the table with a click, to drag its keys, add one or type them, the plus adds a row, the trash can takes one away and the field after the last column adds a column. The icon on a column's name says what it holds: the key, words, numbers, true and false, or a curve. A column the code has no field for is orange, and its tip says so. Search keeps the rows that hold what is typed. Every change is written to the file at once and can be undone, a running game takes it on the next frame, and a change made to the file in another program shows here. A `.json` or `.xml` file with comments in it is only shown, since writing it would lose them.

| Action | Does |
| --- | --- |
| `table_create path=data/weapons.csv [columns=name,damage]` | Makes a table with one row |
| `table_open path=data/weapons.csv` | Shows it in the Table view |
| `table_read path=data/weapons.csv` | Its rows, one per line with tabs between the values |
| `table_set path=data/weapons.csv key=sword column=damage [value=12]` | Changes one value; nothing leaves the field at what the code gives it. A new value in the first column renames the row |
| `table_row_add path=data/weapons.csv key=axe [after=sword] [like=sword]` | Adds a row, after another one and as a copy of one |
| `table_row_remove path=data/weapons.csv key=axe` | Takes a row away |
| `table_column_add path=data/weapons.csv column=offset.y`, `table_column_remove` | Adds an empty column, or takes one away with its values |

### Data objects

![A tea of the stall's menu open in the inspector: its title, price, heat, color and warmth over time, each with an arrow that gives it back to the code](../media/data-object.png)

A struct of the game's code can keep each of its objects in a file of its own ([scripting.md](scripting.md#one-file-for-each-object)). A click on such a file in the Content view shows its fields in the inspector (`src/workshop/views/singles`), with the same sliders, colors, choices and file pickers a component has. A field the file changes has an arrow that gives it back to the code. Every change is written to the file at once and can be undone, and a running game takes it on the next frame. A file with comments in it is only shown, since writing it would lose them.

**New data object** in the menu of a right click in the Content view makes one in that folder. In a folder no struct names, it makes one of the game's only such struct, and is gray when there are several.

A component's field marked `lathe::object` takes one of these files. Its search button lists only the objects of that struct, and the button before it opens the picked one in the inspector. Deleting an object's file takes it out of a running game too.

| Action | Does |
| --- | --- |
| `object_create type=weapon [name=bows/long] [like=sword]` | Makes an object, as a copy of another one if `like` names it; without a name it takes the first free one |
| `object_show path=data/weapons/sword.json` | Shows it in the inspector |
| `object_set path=data/weapons/sword.json field=damage values=12` | Changes one field; a dot reaches a value inside another, such as `offset.y` |
| `object_reset path=data/weapons/sword.json field=damage` | Gives a field back to the code |
| `object_pick path=data/weapons/sword.json field=picture` | Opens the finder to pick the field's file |

### Languages

The Languages view (`src/workshop/views/languages`, `view_show view=languages`) shows the game's [string tables](interface.md#languages) side by side: a row for each text, under a bar for the part of its key before the first dot, and a column for each language with how many of the texts it has. The project's own language comes first. Each cell is typed over and set with Enter, and an empty one shows the words it is to translate. Orange marks a text that is missing, or that uses other `{0}` places than the project's language. The warning button keeps only the rows with something to fix, and Search looks through the keys and the words.

![The Languages view with a harbor game's texts in English, Arabic, German, Japanese and Polish: groups of rows, a bar with the share that is done over each language, and orange marks on the texts that are missing](../media/languages.png)

A click on a key opens the text beside the table, with every form a language needs for one that changes with a count. "Add a text by key" adds one to the project's language, and "Add language" starts a new table. Only the line of the text that changed is rewritten in its file, so comments and the order of the lines stay. Every change can be undone, and a running game shows it at once.

**Gather** finds the texts the game names and the tables lack (`src/workshop/harvesting`). It reads the `say` and `plural` calls in the game's code, and the fields marked [`lathe::translated`](scripting.md#marks-on-fields) in saved scenes, patterns and data. Each missing key is added to the project's language with words made from its last part, so `menu.new_game` starts as "New game". All of them are one step to undo. A key the code puts together while it runs cannot be found this way.

**Export** writes the texts for a translator, and **Import** takes them back:

| File | Holds |
| --- | --- |
| `.po` | One language beside the project's own, for Poedit, Weblate and other gettext programs, with the language's plural rule in its header |
| `.xliff`, `.xlf` | The same as XLIFF 1.2; files of version 2 are read too |
| `.csv` | Every language in one sheet, with the columns `key`, `form` and a language each; commas and semicolons are both read |

An import changes only the texts that differ, as one step to undo. It leaves out translations a PO file marks as fuzzy, and texts the game does not have, which it counts. An empty text in a file leaves the game's own as it is.

| Action | Does |
| --- | --- |
| `strings_list` | Each language with how many texts it has, lacks, and how many use other arguments |
| `strings_set language=fr key=menu.quit text="Quitter" [form=one]` | Changes a text in one language, or adds it; an empty text takes it out of that language |
| `strings_remove key=menu.quit` | Takes a text out of every language |
| `strings_language_add language=de name=Deutsch` | Makes the table of a new language |
| `strings_gather` | Adds the texts the game names and no table has, and lists each with the file and line that names it |
| `strings_unused` | Lists the texts no code, scene, captions file or data names |
| `strings_export path=out/fr.po [language=fr]` | Writes the texts to a file; a `.csv` holds every language |
| `strings_import path=out/fr.po [language=fr]` | Takes the texts of a file; `language` is for one that does not say its own |

### Presets

![The Presets view beside the inspector: two Light 3D presets, Warm fire marked Default, and two Mesh 3D presets, each with apply, default and delete buttons](../media/presets.png)

A preset is a component's values kept under a name, to give other entities the same values or to start new components from (`src/workshop/presetting`). The Presets view (`view_show view=presets`, opened beside the inspector) has a choice of the selected entity's components, a name field and Save preset, then the project's presets under a bar for each component, which folds them away, each with Apply to the selected entities, Default and Delete. Applying sets the component on every selected entity, adding it where it is missing, as one step. With a default, Add component and `component_add` start the component from the preset in the same step; without one it starts from the type's own defaults.

| Action | Does |
| --- | --- |
| `preset_save id=@... type=light_3d name="Warm fire"` | Keeps an entity's component as a preset; one of the same name is replaced |
| `preset_apply type=light_3d name="Warm fire" [ids="@1 @2"]` | Sets the component on those entities, or the selected ones, as one step |
| `preset_default type=light_3d [name=...]` | Makes a preset the one new components start from; an empty name goes back to the type's defaults |
| `preset_delete type=... name=...` | Deletes a preset |
| `preset_list [type=...]` | Lists presets as component and name, one per line, the default marked `*` |

Presets live in the project's `presets` folder, one `.presets` text file a component (`::` in a component's name becomes `..` in the file's), holding each preset's field lines as scene files write them, so they read well in version control. Names follow the rules of state names.

### Terrain

**Entity > World > Terrain** (`terrain_make`) makes ground that is shaped by hand. It writes a picture of heights, `terrain/ground.png`, and beside it a picture that says where each material lies and five materials: one for the ground, and grass, earth, rock and snow for it to be made of. The entity draws the ground and is solid at once. `width` and `height` are its size in meters, `points` how many heights there are along a side, and `hills` above 0 starts it with hills. Undo takes the files away again.

While ground is selected, the 3D scene view shows its brushes. A ring that follows the ground shows how far the brush reaches. Click a brush to take it up, and click it again or press Escape to put it down.

| Brush | What it does |
| --- | --- |
| Raise ground, Lower ground | moves the ground up or down for as long as the button is held; Shift turns the two around |
| Smooth ground | evens bumps out |
| Flatten ground | brings the ground to the height where the drag began |
| Cut holes, Fill holes | opens the ground, for a cave or a cellar, and closes it |
| Paint ground | lays down one of the material's three layers, or takes them off to show the lowest one |

The two numbers are the reach in meters and how fast the brush works. Each drag is one step to undo. To use other materials, change `layer1`, `layer2`, `layer3` or `from` in the ground's own material ([materials.md](materials.md#layers)).

| Action | What it does |
| --- | --- |
| `terrain_make path=terrain/ground.png width=200 height=40 points=513 hills=0.5` | makes ground with hills |
| `terrain_brush mode=paint layer=3 radius=12 strength=0.4` | takes up a brush |
| `terrain_dab id=@12 mode=raise x=10 z=-4 radius=8 strength=0.5` | uses a brush once, without a window |
| `terrain_hills id=@12 hills=0.5 apart=60 seed=4` | gives the whole ground new hills |

Any `heights_3d` whose picture is a `.png` can be shaped, and a picture made elsewhere is written again with 16 bits a dot. Only ground whose material names a `.png` in `layers` can be painted. The drawn ground takes no part in light baking.

### Paths

**Entity > World > Path** makes a line through points with something along it: a road, a river, a fence or a bent model. `path_make kind=road` does the same. It is an entity with a `path_3d`, and what is built stands below it:

| `kind` | Builds |
| --- | --- |
| `line` | nothing. Code reads the points and walks along them with `lathe::path_spot` |
| `road` | a strip `width` wide with sides `thick` deep |
| `river` | the surface of water. Give it a [material](materials.md) of its own; it is never solid |
| `pieces` | copies of `file` side by side, each `spacing` long, with `post` between them and at both ends. Without a file it is plain boards, `thick` tall |
| `bent` | the model in `file` repeated and bent along the path, for pipes, rails, curbs and walls |

A piece and a bent model lie along their own x axis. `file` and `post` take models, and for pieces also a `.pattern`. At most 1000 pieces are placed, or 200 when they are patterns.

With one path selected, its points show in the 3D scene view:

| To | Do |
| --- | --- |
| Move a point over the ground | drag its square; hold Ctrl for half meters |
| Move it up and down | drag with Shift |
| Add a point | drag the small square between two points |
| Remove one | Alt and click it |
| Type a place | the rows in the Inspector, or `path_point id=@... index=2 x=4 y=0 z=1` |

With `ground` on, everything lies on the [terrain](#terrain), whatever height the points have. It is built when the path or its place changes. After shaping the terrain by hand, or after a change to a parent, **Entity > Built objects** builds it again.

**Entity > World > Shape ground to path** (`path_press id=@...`) works the other way and brings the terrain to the path. A road then lies level across, and under a river a bed is dug, `depth` deep. `edge` says how far beside it the ground slopes back. The points take the ground's height first and `ground` is turned off, since the water would else sink into its own bed. It never happens by itself while a path is dragged: every place the path had passed would keep its cut.

Roads, rivers and bent models are written as models into the `built` folder of the game, one for each path. So they draw, collide, take baked light, count for navigation and ship as any model does, and nothing is computed when the game starts. Commit the folder with the rest. Undo brings back the model too. A file whose path was deleted stays, and can be removed in the Content view.

### Rows of copies

**Entity > World > Rows of copies** (`rows_make`) makes an entity with `rows_3d`, which draws up to 8,192 copies of a model or plain shape: in a line, a grid, a ring or along a `path_3d`. Each copy can be turned and sized a little beyond the one before it, moved, turned and sized at random, and colored from one color at the first to another at the last. A `material_3d` on the entity dresses them all. Game code changes the fields like any others, so a ring can open or a grid grow while the game plays.

**Push on rows** (`push_make`) makes a `push_3d`, a ball or box that moves, turns, sizes and tints the copies inside it and fades toward its edge. Move it, and the copies it reaches follow; its outline shows in the scene view while it is selected. `wave` lets it act in waves that travel along its x, and `mess` makes each copy answer differently. Several pushes add up. `only` keeps one to a single entity with rows.

The copies are drawn and nothing else: nothing collides with them, baked light leaves them out and they leave no streaks of motion. **Turn rows into entities** (`rows_break`) puts an entity in place of each copy, up to 1,000, as they stand without the pushes. From there each can be moved, made solid or deleted alone.

### Overhead pictures

An overhead picture is the level seen from straight above, for a map in the game. **Entity > World > New overhead picture** (`overhead_make`) adds an area over the whole level, or over what is selected, and **Draw overhead pictures** (`overhead_draw`) draws every such area of the scene into its file, as the level looks at that moment. Draw again after changing the level; the areas keep their place.

The area is an `overhead_3d`. Its entity is in the middle of the area and at its top: what is above it is left out, and `height` says how far down it sees. For a house with floors, use one for each floor, placed just under the ceiling. Turning the entity turns the map. While it is selected its box shows in the scene view. Cameras, fog, mist and interface pages are left out of the picture, and so is anything that game code adds or moves.

The game shows the file like any picture and asks where things are on it:

```
lathe::vector2 spot = lathe::overhead_spot ( map, map_position, map_rotation, player_position );
```

`spot` goes from 0 to 1 across and down the picture. `overhead_holds` says whether someone is inside the area, which picks the picture of the floor they are on.

### Solid letters

**Entity > World > New 3D text** (`letters_make words= font=`) puts words in the scene as solid letters with depth: signs, titles and logos. Its `text_3d` takes any TrueType or OpenType font of the game, keeps the font's spacing between pairs of letters, and changes as you type:

| Field | Does |
| --- | --- |
| `words` | What it says; `\n` starts a new line |
| `size`, `depth` | How tall and how thick the letters are, in units |
| `edge` | A slanted edge around the faces; keep it under half of the thinnest stroke |
| `material`, `edge_material` | The faces, and the sides with the edges |
| `spacing`, `gap`, `wrap`, `align` | The room between lines and between letters, the width at which a line breaks, and where the entity is on each line |
| `solid` | Lets things stand on it and run into it |

The last line stands on the entity's place, facing toward positive z. For words in several styles put several texts under one entity. What is built is a model in the `built` folder, as with [paths](#paths), so a game cannot change the words while it runs; for words that change use an [interface page on a surface](interface.md#pages-on-surfaces-in-the-world). A model was chosen over letters drawn from a font at run time because it takes light, shadows, baking and collisions like everything else.

### Blockouts

A blockout tries out a level with plain blocks before there is art. **Entity > World > New blockout** (`blockout_make`) makes one with a first box. **Entity > World > Add block** (`block_add shape=stairs`) adds a box, ramp, cylinder, cone or stairs on top of the selected block, and `block_add shape=box cut=true` takes one out, for doors, windows and tunnels.

| To | Do |
| --- | --- |
| Move, turn or size a block | the tools of the scene view, as for any entity. The Sides tool pulls one side |
| Turn a block into a hole or back | **Entity > World > Cut or fill with block**, or `cut` in the Inspector |
| Give it a material | `material` of its `block_3d`. The walls that a cut leaves take the cut's material |
| Change the look of all the rest | `material` of the `blockout_3d` |
| Change the number of steps or round sides | `sides`, 3 to 32 |

The blocks count from top to bottom as the Hierarchy lists them: a cut takes from the blocks above it, and a block below it fills in again. Drag them in the Hierarchy to change that. While a blockout or a block of it is selected, thin lines show the others, and red ones the cuts. A hidden block is left out.

What stands in the scene is one solid model for each material, with only the outer faces, written into the `built` folder as with [paths](#paths). So a blockout draws, collides and ships like any model. It is built again when a block is moved, added, removed or changed. A blockout holds 256 blocks and 1024 pieces, where each step of stairs is a piece; a large level is better made of several, because only the one that changed is built.

A texture lies on the faces in meters, and does not stretch when a block is sized. To replace a blockout with art, put the art beside it and delete it, or release it with **Entity > Built objects** to keep the plain model.

### Snap points

Walls, floors, pipes and corridors made as [patterns](#patterns) join at the right place by themselves when they carry snap points. Give the pattern an entity where it should join others, turn its front (-z, the blue arrow points away from it) out of the part, and add a `snap_3d`:

| Field | Says |
| --- | --- |
| `kind` | what the point is, such as `wall` or `pipe_small` |
| `fits` | the kinds it joins, with a space between them. Empty joins its own kind. Both points must accept each other |
| `reach` | how near another point must come, in meters |
| `turn` | whether the part is also turned, so that both fronts face each other |

Move a part near another in the 3D scene view and it jumps onto the nearest point that fits, turned as needed. Pull it away and it lets go and has its old turn again. Hold Ctrl, or turn Snap on, to move on the grid past them. A part dropped from the Content view joins in the same way. Points where two parts already meet are left alone.

**Entity > World > Join at snap points** (`snap_join id=@...`) does it for any distance, and for scripts that build levels. Small arrows mark the points while an entity is selected.

### Scatter

**Entity > World > Scatter** (`scatter_make file=trees/oak.glb`) covers an area with models or patterns by rules, for forests, rocks and debris. It is an entity with a `scatter_3d` in the middle of the area:

| Field | Says |
| --- | --- |
| `files`, `shares` | up to four models or `.pattern` files, and how often each is taken |
| `area`, `round` | how wide and deep the area is, and whether it is round |
| `apart`, `most` | the least distance between two, and how many there are at most |
| `slope`, `heights` | the flattest and steepest ground in degrees, and the lowest and highest place |
| `layer` | only where this layer of the [terrain](#terrain) is painted most |
| `clear` | how far they stay from the edge of every [path](#paths), so no tree stands on a road |
| `size`, `turn`, `lean`, `sink` | how each one differs, and how it stands on the ground |
| `seed` | another number places them another way |
| `ground` | on the terrain only; off also covers level ground without terrain, at the height of the entity |

The same rules on the same ground always give the same result, on every machine. It is built when a rule or the entity's place changes, and **Entity > Built objects** builds it again after the terrain or a path changed. What it places are ordinary entities that never move, up to 2000, or 200 when a file is a pattern.

Move, turn, size, swap or delete a single one as you like: the change stays when the scatter is built again, also with another number at most, as long as the rules still place something at that spot. **Entity > Built objects > Undo changes by hand** takes such changes back. With **Keep built objects** all of them are yours, and no rule places them again. The same goes for the pieces along a [path](#paths).

### Patterns

![Four copies of a crate's pattern, their icons blue in the hierarchy, one of them recolored with the mark beside its color that puts the pattern's back](../media/patterns.png)

A pattern (`src/workshop/patterning`) is an entity and everything under it saved as a `.pattern` file, to be placed many times. Entity > Pattern > Make pattern saves the selected entity as `patterns/<name>.pattern` and makes it the first copy. Drag the file from the Content view for more ([above](#placing-files-in-the-scene)). The icon at the top of each copy is blue in the Hierarchy.

A copy follows its pattern and keeps what is changed on it. Any edit to a copy, in the Inspector, with the handles or by an action, marks the field as the copy's own. The Inspector shows such a field with a blue arrow beside its name; the arrow puts the pattern's value back. Where the copy's top entity stands and turns, and what it is under, are always its own and are not marked. The Pattern row under the entity's name has the rest:

An entity deleted from a copy stays deleted there, with what was under it, whatever changes in the pattern's file. Revert to pattern on the copy's top entity brings it back, and Apply to pattern deletes it in the file too.

| Tool | Does |
| --- | --- |
| Revert this entity to the pattern | Puts back everything changed on the selected entity |
| Apply the copy's changes to the pattern | Writes the whole copy's changes to the file, and to every other copy that did not change the same field |
| Unpack | Leaves ordinary entities that no longer follow the pattern |

Each is one step that undo takes back, the file included. A copy knows its pattern by the id of the pattern's top entity, so the file can be renamed and moved. A `.pattern` file copied by hand has the same id and is refused with both names; make a variant instead. A variant is a pattern made from another: it follows the other's changes and keeps its own values.

When a scene opens in the editor, its copies are brought up to their files in one "Update pattern copies" step, for a pattern changed in another scene or by version control. A scene whose copies already match gets no step. A file that is missing or does not read is named in the status line, and its copies stay as they are. Scenes that were not opened since are brought up to date too when the game goes to them while playing in the editor, and in the shipped game; their own files are left alone.

| Action | Does |
| --- | --- |
| `pattern_make id=@... [path=patterns/crate.pattern]` | Saves the entity as a pattern |
| `pattern_place path=... [x= y= z=] [parent=@...]` | Places a copy |
| `pattern_apply id=@...` | Applies the changes of the copy the entity is in |
| `pattern_revert id=@... [path=health.amount]` | Reverts one component or field of the entity, or all of it |
| `pattern_overrides id=@...` | Lists what the entity changed, one component or field a line |
| `pattern_variant base=... path=...` | Makes a variant |
| `pattern_unpack id=@...` | Unpacks the copy the entity is in |
| `pattern_refresh` | Brings the scene's copies up to their files |

### A scene inside a scene

A whole scene can be placed inside another, any number of times: a room in a house, the house in a street. Right-click a `.scene` file in the Content view and pick "Place inside this scene", or drag the file [onto the scene view](#placing-files-in-the-scene). `entity_place path=scenes/room.scene` does the same, and so does `pattern_place`.

The placed scene (`src/world/nesting`) stands under one new entity, named after the file, with a `nested_scene` component that tells which file it is. Move, turn and scale that entity to place the whole scene. It belongs to the scene around it and is never written into the inner scene's own file.

Everything else works as with a [pattern](#patterns). Changes made in the inner scene's file reach every copy, a field changed on a copy keeps its value, and the Scene row in the Inspector reverts, applies and unpacks. Apply writes the copy's changes into the inner scene's file, in one step that undo takes back.

- The cameras of the inner scene are off in the copy, so the scene around it keeps its view. They stay on in the inner scene's own file, and Apply leaves them on. Turn one on in the copy to use it.
- Gravity that the inner scene sets for itself counts only when that scene is the one that is open. In the copy, the gravity of the scene around it holds.
- Its lights, skies, fog and wind come along. Turn off or delete in the copy what the outer scene already has.
- A scene cannot hold itself, also not through other scenes or patterns; the refusal says which file is in the way. Files that came to hold each other outside the editor are named when a scene that uses them opens, and their copies are left as they are.
- A scene knows its inner scenes by their file, so rename and move them in the Content view, which changes every scene that uses them. A scene file copied by hand is a scene of its own.
- Entities that link to each other in the inner scene link to each other in the copy.

To edit scenes next to each other without placing one in the other, open them [beside each other](#several-scenes-at-once).

### 2D objects

Entity, 2D object (`entity_create_2d kind=... [x= y= picture= parent=@...]`) makes a named entity ready for a 2D scene, at `x`, `y` (the origin when left out), selected, as one step:

| Kind | Made with |
| --- | --- |
| `box`, `circle` | A light gray `shape_2d` |
| `sprite` | A `sprite_2d`, showing `picture` when one is given |
| `tile_map` | A `tile_map_2d` sixteen tiles square, cut from `picture` when one is given, ready for the brush |
| `light` | A warm point `light_2d` reaching four units |
| `spot_light` | A spot `light_2d` shining straight down, with shadows |
| `area_light` | An area `light_2d` two units wide, for windows, signs and lava |
| `sun` | A sun `light_2d` slanting down to the right, with shadows |
| `global_light` | A dim global `light_2d`, so the scene is lit evenly before lamps are added |
| `flood_light` | A `flood_2d`, which spreads the light of everything with a `glow_2d` ([play.md](play.md#flood-light)) |
| `room` | A `room_2d` sixteen by nine units, behind everything else, which holds the view of a camera whose target is inside it ([play.md](play.md#rooms)) |
| `camera` | A `camera_2d` ten units high |
| `grains` | An empty `grains_2d` 256 by 144 cells, ready for its brush ([grains.md](grains.md#painting)) |

A picture is a file in the game's folder, so it needs an open project.

![Eight placeholder sprites in a 2D scene, each with a color of its own: a square, a rounded square, a circle, a capsule, a triangle, a diamond, a hexagon and a star](../media/placeholders.png)

Entity, 2D tools, Placeholder sprite (`entity_create_placeholder kind=... [x= y= pixels= parent=@...]`) makes a sprite to stand in until the art is ready: `square`, `rounded`, `circle`, `capsule`, `triangle`, `diamond`, `hexagon` or `star`. Each shape is a plain white picture, 256 pixels square, that takes the sprite's `color`. It is kept as `placeholders/<kind>.png` in the game's folder, made the first time and never written again, so painting over the one file changes every sprite that shows it. Undo takes the sprite away and leaves the file. `pixels` from 16 to 2048 makes a file of its own, such as `star-64.png`.

### Painting tiles

![Painting the walls of a maze: the brush held in the bar, the brick tile picked in the palette, the map's collision boxes in green](../media/tiles.png)

When the selected entity has a `tile_map_2d` ([play.md](play.md#tile-maps)), the bar at the view's top left gains four tools, and a palette of the map's sheet sits in the bottom left corner. It shows up to sixteen tiles across, or eight when the view is narrow, and takes up to 60% of the view's height; the wheel scrolls through the rest. A small dot marks a tile that [places a pattern](play.md#tiles-that-place-patterns). A click on a tile in the palette picks it and takes up the brush; a drag over several takes that part of the sheet as a stamp. Each tool is an action, so its key, the finder and MCP clients reach it the same way:

| Tool | Key | Does |
| --- | --- | --- |
| Brush, `tiles_brush` | B | A drag lays the picked tile in every cell the pointer passes, joining the cells between two frames so a fast drag leaves no gaps |
| Eraser, `tiles_eraser` | D | A drag empties the cells it passes |
| Fill, `tiles_bucket` | G | A click lays the picked tile over every cell joined side by side to the one clicked that holds the same tile, empty cells included |
| Take, `tiles_taker` | I | A drag over cells of the map takes them into the brush as a stamp |

#### Stamps

A stamp is up to 64 by 64 tiles laid as one. While the brush holds one, the outline shows where it will lie, a click lays it, a drag repeats it side by side from where the drag began, and the fill lays it as a pattern. Its empty cells leave what is under them. The Scatter button (`tiles_scatter`), shown while a stamp is held, lays one of its tiles in each cell by chance instead, always the same one in the same cell. On hexagons a stamp keeps to rows, or columns, of the kind it was taken from, so its cells stay beside the same neighbors. Turned and flipped tiles are taken as the plain tile. Picking a single tile puts the stamp down.

`stamp_keep id=@... name=hut` writes the stamp in the brush into the map's [rules file](play.md#tile-rules). The palette shows kept stamps under the sheet, the first 32 of them, and a click takes one up. `stamp_use` does the same by name, `stamp_place id=@... name=hut x= y=` lays one without the view as a single step, and `stamp_drop` takes one out of the file. `tiles_take id=@... x= y= width= height=` and `tiles_pick tile= across= down= id=@...` fill the brush without a drag. Changes to the rules file are not undone by Undo.

![A village painted with stamps: the house picked among the kept stamps under the sheet, ready to be laid](../media/stamps.png)

The cell under the pointer is outlined while a tool is held. Each drag or fill is one undoable step, "Paint tiles", "Erase tiles" or "Fill tiles", that records the map before and after. Choosing a tool again puts it down; so does the move tool (W). While a tool is held over a tile map, clicks paint instead of picking or moving entities. `tiles_pick tile=N` picks a tile by number. The same edits without the view are `tiles_paint id=@... x= y= tile= [width= height=]`, which lays one tile over a rectangle (tile 0 erases), and `tiles_fill id=@... x= y= tile=`. `tiles_rules id=@... path=ground.tiles` starts a [rules file](play.md#tile-maps) for the map, in which tiles can blend with their neighbors, move and get collision shapes; a mistake in that file is shown above the palette with its line. `--act "<action and its arguments>"` runs an action before a shot, as in `--act "tiles_pick tile=3"`; given more than once, the actions run in order.

### In 3D

![The scene view in 3D: the room sample's solids on a ground grid with its red X and blue Z axes, the camera's frustum and the sun drawn as outlines](../media/scene-3d.png)

The 2D and 3D buttons at the top left of the scene view switch it between the flat view above and a 3D view (`src/workshop/views/space`). A scene that holds any `mesh_3d`, `camera_3d` or `light_3d` opens in 3D. The 3D view draws the scene's solids as the game does ([play.md](play.md#solids-and-3d-cameras)), lit by the scene's sun, over a grid on the ground, a unit a line and a brighter line every ten, with the X axis in red and the Z axis in blue. Cameras are drawn as the outline of what they see and lights as a small box with an arrow down their -Z. The selected entity is outlined in blue, the color of marks; a selected navigation mesh is tinted blue with the paths of its agents in yellow ([navigation.md](navigation.md#in-the-editor)). The view looks at a point from around it; the first time it frames the scene's solids, leaving out ground planes.

| Do | Does |
| --- | --- |
| Drag with the right button | Looks around from where the eye stands |
| Hold the right button and press W, A, S, D, Q, E | Flies forward, left, back, right, down and up, at a speed that grows with the distance to the point the view looks at; Shift flies four times as fast. While the right button is held, letters run no shortcuts |
| Alt and drag with the left button | Turns the view about the point it looks at |
| Drag with the middle button | Moves the view and the point it looks at, across the screen |
| Wheel | Moves the eye nearer or farther, by 15% a notch |
| F, or Edit and Frame selected | Looks at the selected entity from a distance that fits its size, or fits everything under it when it draws nothing itself. With nothing selected it frames the whole scene (`view_frame`); in the 2D view it centers the selection |
| Click | Selects the nearest solid, camera or light under the pointer, by its box; a click on nothing clears the selection |
| Drag an entity | Moves it along the ground at its own height, keeping where it was grabbed; one "Move entity" step. Ctrl snaps to half units |

The list beside the tools (`scene_show`) shows one part of how the scene is drawn instead of the lit picture:

| Part | Shows |
| --- | --- |
| Light alone | the light on every surface as if all were the same gray |
| Color, Glow, Metal, Roughness, Shade picture | that value of each material, after its pictures, layers and code |
| Normals, Facets | the direction each pixel is lit by, and the one its triangle faces; red is right, green up, blue toward +Z |
| Shadow rings | which ring of the sun's shadows a pixel takes its shadow from; the colors start over at the seventh ring |
| Lamps | how many lamps a pixel works through, whether they are bright there or not. A picture that is orange or red is slow to draw: shorten the `range` of its lamps |
| Detail levels | how coarse each model is drawn; see [play.md](play.md#detail-of-far-models) |
| Triangle edges | the edges of every triangle that is drawn, the ones behind others too |
| Overdraw | how many times each pixel is drawn, brighter for every surface that lies over it, hidden ones and the backs of solids too. Bright patches are slow to draw: thin out glass, smoke and leaves there |
| Baked light | the [baked light](play.md#baked-light) by itself; purple is what has none |
| Baked texels | the points of the baked light as squares, colored by how many a meter has; gray is what has none |
| Hidden things | the lit picture with a box around everything the graphics card [left out](play.md#detail-of-far-models): red is behind something, blue too small to cover a point. Small scenes, which the card does not cull, show none |

A key under the tools names the colors of the shadow rings, the lamps, the detail levels, the overdraw and the baked texels.

![The Scene view showing the detail levels of a valley of boulders](../media/scene-levels.png)

![The Scene view showing the triangle edges of a market stall and the houses behind it](../media/scene-edges.png)

![The Scene view showing the overdraw of the same stall: the houses are brighter where the street lies behind them](../media/scene-overdraw.png)

![The move handles on the room sample's crate: red, green and blue arrows, the plane squares between them and the middle box](../media/handles.png)

The selected entity carries handles, drawn over everything at the same size on screen whatever its distance, the part under the pointer in yellow. The buttons beside 2D and 3D, W, E and R, or Edit and Move tool, Turn tool and Size tool (`tool_move`, `tool_turn`, `tool_size`) pick them, and T, the Sides button or Edit and Sides tool (`tool_sides`) the last. The move and turn handles line up with the world, or with the grid once it has been turned; X, the Own axes button or Edit and Own axes (`tool_axes axes=own`) lines them up with the entity's own turn instead, and again goes back:

| Tool | Parts |
| --- | --- |
| Move | An arrow for each axis (X red, Y green, Z blue) moves the entity along it, a square between two arrows, on the side facing the eye, moves it across those two, and the middle box moves it across the view. Ctrl snaps the place in the world to half units, or the distance moved when the handles follow the entity's own axes |
| Turn | A ring about each axis, drawn on the half facing the eye inside a gray rim, turns the entity about that axis as the pointer goes around its middle. Ctrl snaps to 15 degrees |
| Size | A knob on each of the entity's own axes sizes it along that axis as the pointer moves along the knob's line, and the middle box sizes it evenly, growing as the pointer moves up and right. Ctrl snaps to quarter units |
| Sides | A knob in the middle of each side of the entity's mesh, faded where the side faces away, moves that side and leaves the one across from it where it is, changing both position and size. Ctrl snaps the width to half units |

![The side knobs on the crate, with those on the sides facing away faded](../media/sides.png)

A tag beside the pointer shows how far the drag has gone: units for a move, degrees for a turn, the new size for a size, the new width for a side. Keys change how it goes, and can be pressed or let go halfway:

| Hold | Does |
| --- | --- |
| Ctrl | Snaps to the steps. The Snap button keeps snapping on, and Ctrl then drags freely |
| Shift | Moves, turns or sizes a tenth as far, for fine work |
| V | Picks up the entity by the corner of its mesh nearest the pointer, marked in yellow, and sets that corner on the nearest corner of another mesh within 24 pixels. Held before the press, it takes the corner under the pointer without going for the handles. On an arrow or a square, only that direction lines up |
| Ctrl and Shift, on the middle box | Rests the entity on the surface under the pointer, touching it with the lowest part of its mesh and of what is under it in the hierarchy |

With the pointer over the scene view, the arrow keys move the selection one move step at a time along the axes nearest to right and away on the screen, and Page Up and Page Down raise and lower it; with Shift, a tenth of a step. In the 2D view they go along X and Y. Each press is one step to undo. `selection_nudge x= y= z=` moves everything selected by the same distance.

`tool_snap move=0.25 turn=5 size=0.1` sets the steps, and `always=true` is the Snap button. Corners and surfaces come from the mesh itself (`src/workshop/latching`): the solids' own and a model file's as it is stored, before any animation bends it.

The ruler button, M or Edit and Measure tool (`tool_measure`) measures: click one point, then another, and a line between them shows the distance and how far apart they are along X, Y and Z. A corner of a mesh within 10 pixels of the pointer is taken exactly; elsewhere the point is on the surface under the pointer, or on the grid. A third click starts again, and Escape puts the tool down. In the 2D view Ctrl takes the grid's crossings. `measure_between from="0 0 0" to="1 2 2"` tells the same without a window.

![The ruler between a top corner of the crate and the tip of the cone: the distance, then how far apart they are along X and Z](../media/measuring.png)

The grid can stand anywhere. Edit and Grid to selected (`view_grid_selected`) puts it at the selected entity, turned as the entity is, and `view_grid_place at="0 2 0" turn="0 45 0"` puts it by numbers, in degrees. The handles then line up with the grid instead of the world, and snapping counts from its middle, so a wing built at an angle is as easy to fill as the rest. Edit and Reset grid (`view_grid_reset`) puts it back on the ground. Where it stands is kept in the project's `view.lines`, never in the scene.

Each drag is one undoable step, "Move entity", "Turn entity" or "Size entity", setting `position.value`, `rotation.value` or `scale.value`, which it adds when the entity has none. A child's values are kept in its parent's space.

Entity and 3D object, or `entity_create_3d kind=cube`, makes a named object as one step, under `parent` when given: `cube`, `sphere`, `cylinder`, `cone`, `capsule`, `torus` and `card` a light gray `mesh_3d` of that shape standing on the ground at the origin, `plane` a darker ground ten units across, `camera` a `camera_3d` three units up and eight back looking slightly down with a 60 degree field, `light` a sun (`light_3d`) turned down from above, `point_light`, `spot_light` and `area_light` a lamp over the middle, `sky` a `sky_3d` with its default colors, `day` a sun that follows a date and an hour, `open_air` a `sky_3d` and `atmosphere_3d` that follow the sun, `wind` a `wind_3d` blowing away from the camera, `fog` a `fog_3d` thickest at the ground, `mist` a `mist_3d` four meters wide, `clouds` a `cloud_3d` that fills half the sky, `water` a `water_3d` to the horizon, `surround` a `surround_3d` ten meters wide, `mirror` a polished card one meter by two with a `flat_mirror_3d`, `decal` a gray `decal_3d` lying on the ground, `scan` a `splats_3d` whose file you pick afterwards, `zone` a `zone_3d` four meters wide with a warm `grading_3d`, `gravity` a `scene_physics` with [gravity of the scene's own](physics.md#settings-and-layers), `cable` a `line_3d` through two points under it, and `sprite` a plain upright `sprite_3d` card ([play.md](play.md#sprites-in-3d)). `entity_create_sprite path="art/tree.png"` makes an upright card showing a picture from the game's folder, as wide for its one meter of height as the picture is, named after the file. An unknown kind is refused. In the menu, `day`, `sky`, `open_air`, `wind`, `fog`, `mist` and `clouds` are under Sky and weather. The 3D view draws at twice its size each way and filters it down, so edges are smooth.

For shots, `--select` picks an entity by name and `--tool` a handle tool.

### View bookmarks

Ctrl and a digit keep where both scene views look as a bookmark of the open scene: the 2D view's middle and zoom, and the 3D view's pivot, turn, tilt and distance (`src/workshop/bookmarking`). The digit alone goes back there, in both views at once, from anywhere in the editor but a text field. Each scene keeps ten, 0 to 9, in the project's `.lathe/bookmarks/<scene>.lines`, so they are there when the scene opens again. A digit that an action's own shortcut uses runs that action instead.

| Action | Does |
| --- | --- |
| `view_bookmark_set slot=1` | Keeps the views as bookmark 1, replacing what it held. Ctrl+1 |
| `view_bookmark_go slot=1` | Moves both views to bookmark 1; an empty bookmark is refused. 1 |
| `view_bookmarks` | Lists the scene's bookmarks, one per line |

## Projects

```
lathe new games Kite
lathe --editor --project games/Kite/project/Kite.lathe
lathe --mcp --project games/Kite/project/Kite.lathe
```

A project file (`src/workshop/project`) names a game and where its parts are. Each path is taken from the project file's own folder:

```
lathe project 1
name "Kite"
scene "Kite.scene"
module "../module"
actions "Kite.actions"
window 1280 720
```

`--project` opens the project's scene, builds its module and reads its action file, so the editor starts ready to edit, play and ship the game; `--scene`, `--module` and `--actions` still replace a part. An optional `style "interface/game.style"` line names the game interface's style sheet ([interface.md](interface.md#styles)), and `strings "strings"` and `language "en"` name the folder of its string tables and the language it starts in ([interface.md](interface.md#languages)); `project_set field=style value=...` sets each of them. The bar then shows the game's name and a Ship button, which runs `game_ship` with the scene as it is in the editor ([ship.md](ship.md)). The name must be a plain file name, since the shipped program is named after it, and `window` is the shipped game's starting size.

### The start page

![The start page: recent projects grouped by when they were opened on the left, opening a project from disk and making a new one on the right](../media/start.png)

Opened with nothing to edit, the editor shows the start page (`src/workshop/hub`, `src/workshop/views/start`) instead of the scene. On the left is Open recent: the projects opened before, each by its name, the folder that holds its game and when it was last opened, grouped as Pinned, Today, Yesterday, This week, This month and Older, in local time. A click opens it as `--project` would, builds its module, and the editor is ready to play. The pointer over a project shows a pin, which keeps it at the top under Pinned, and a remove button, which takes it off the list and leaves its files alone. The search field above the list keeps the projects whose name or path holds the words; Enter opens the first match, or, when the words are a `.lathe` file or a folder holding one, that project. A project that cannot be read leaves the page up and says why in the status bar.

On the right, Get started has Open a project, which opens the system's file dialog for a `.lathe` file, and, while a project is still open behind the page, Back to it. Below it, New project lists the [starters](#starters). Pick one, type a name and press Create or Enter: the project is made in the folder shown, `Documents/Lathe` in the user's home, and opens. A name already taken, or one that is not a plain file name, is refused.

### Starters

![The first person starter in play: steps up to a platform, a ramp, a low beam and a crate, seen from the player's eyes](../media/starter-first-person.png)

A starter (`src/workshop/starter`, `src/workshop/kits`) is a small game that plays and ships as it is. Each is a game folder with a project, a scene, an action file for keyboard, mouse and pad, and a module of two files, `parts/parts.h` with the components and `rules/rules.cpp` with the systems. All of it belongs to the project, to change or delete.

| Starter | `lathe new` name | Plays |
| --- | --- | --- |
| First person | `first_person` | Look with the mouse or right stick, walk, sprint, jump and crouch. The view turns before every drawn picture, not once a tick, and the eyes sink and rise with a crouch. Two plain arms are drawn as [the player's own hands](play.md#a-players-own-hands); replace them with a model |
| Third person | `third_person` | The same keys with the character in view. The body turns to where it walks, and the camera comes closer where a wall is behind it and moves back out when there is room |
| Driving | `driving` | A car with springs, tires and gears on a yard with a ramp and crates. Forward and back drive and reverse, Space or the pad's south button is the hand brake, and R or north sets the car back on its wheels. The camera swings in behind it |
| 2D platformer | `platformer` | Run, sprint, crouch and jump. A jump rises higher the longer the key is held, and the camera follows |
| 2D top-down | `top_down` | A player that moves in every direction in a walled room with pillars, and crates to push. The camera follows |

WASD, the arrow keys and the left stick move. On foot, Space or the pad's south button jumps, Left Control or east crouches, and Left Shift sprints. Speeds, crouch height, camera distance and tilt are fields of the scene's components, with their units, in the Inspector.

![The third person starter in play, with the camera behind the character](../media/starter-third-person.png)

![The driving starter in play, the car in the air after the ramp](../media/starter-driving.png)

![The 2D platformer starter in play](../media/starter-platformer.png)

![The 2D top-down starter in play, the player pushing a crate](../media/starter-top-down.png)

`lathe new games Kite first_person` makes one without the editor. With no starter named it makes the top-down one.

#### Your own starters

**File > Save project as starter** (`starter_save name="Side view"`) copies the open project to `Starters` in the folder new projects go to. The start page then lists it under Your starters, and a project made from it gets its own name and keeps the rest: scenes, files, controls, code and settings.

The copy is made from the files on disk, so save the scene first. Folders named `build`, `.git`, `.svn`, `.vs` and `.vscode` are left out. A starter is never written over: to replace one, delete its folder first.

#### A player for a project you already have

**Entity > Player** (`player_add kind=first_person`) adds the player of a starter to the open scene: `first_person`, `third_person`, `driving`, `platformer` or `top_down`. It brings

- its code, in a folder and namespace of its own in the game's module, such as `module/first_person`, with systems named after it, such as `first_person_walk`,
- the actions the project does not have yet, on free button numbers. An action with the same name is used as it is, and one that means something else is named and nothing is changed,
- the player and its camera, selected, once the code is built. The camera has `shot.rank` 1, so it is shown before a camera without a rank.

The code is the project's to change, and adding the same player again uses it as it stands. The player is one undo step, and its code and controls are the steps before it.

### The File menu

| Entry | Does |
| --- | --- |
| New scene (Ctrl+N) | Shows the New scene panel ([below](#new-scenes-and-templates)) |
| Save scene as template | Saves the open scene as one of the project's templates |
| Open project (Ctrl+Shift+O) | Opens the system's file dialog for a `.lathe` file and opens it in this window. Where there is no system dialog, as on Linux, it shows the start page, whose search field takes a typed path |
| Start page | Shows the start page; the open project stays open behind it, and Back to returns to it |
| Settings (Ctrl+,) | Shows the Settings view ([below](#settings)) |
| 1 Kite, 2 Glean, ... | The nine newest recent projects other than the open one; pinned ones carry the pin |

Opening another project stops play, saves the scene, asks about code files with changes ([below](#saving-before-closing)), closes the project and opens the new one in the same window with the same workspace, theme and shortcuts. If the new one fails to build or load, the start page comes back and the status bar says why.

| Action | Does |
| --- | --- |
| `project_open path=...` | Opens a `.lathe` file, or the one in a folder or its `project` folder, in the editor's window. The open project is refused |
| `project_open_pick` | The file dialog, as File > Open project |
| `start_page` | Shows the start page |
| `project_recent` | Lists the recent projects, pinned first, one per line: path, name, opened time in nanoseconds since 1970 and `pinned` |
| `project_pin path=... [pinned=false]` | Pins a recent project, or unpins it |
| `project_forget path=...` | Takes a project off the recent list |

### New scenes and templates

![The New scene panel over the editor: Empty, 2D and 3D with what each holds, 2D checked, and the name to type over](../media/new-scene.png)

File > New scene, or Ctrl+N, shows the New scene panel over the editor (`src/workshop/views/new_scene`): the templates a scene can start from, each with what it holds, the one picked checked (2D in the 2D view and 3D in the 3D view at first), and a name, "New scene" or the first "New scene 2", "New scene 3" not taken, ready to type over. Create scene, or Enter, runs `scene_new`; Cancel, or Escape, closes it.

| Template | Holds |
| --- | --- |
| Empty | Nothing |
| 2D | A Camera with a `camera_2d` ten units high, and a dim global `light_2d` |
| 3D | A Camera three units up and eight back looking slightly down, a Sun, a Sky and a Ground plane ten units across, as Entity > 3D object makes them |
| Any of the project's own | What was saved with Save scene as template, kept as `templates/<name>.scene` beside the project file |

| Action | Does |
| --- | --- |
| `scene_new path=... [template=Empty]` | Writes the template to a new scene file, adding `.scene` when it is left out and putting a path without a folder beside the project file, saves the open scene and opens the new one. A file that is already there is never written over. The template's name is found in any case |
| `scene_template_save name=... [replace=false]` | Saves the open scene as `templates/<name>.scene`. Empty, 2D and 3D, and names that are not plain file names, are refused; a template of that name is written over only with `replace=true` |
| `scene_templates` | Lists the templates, one a line as name, a tab and what it holds; it runs with nothing open, listing only the built-in ones |
| `scene_new_pick` | Shows the panel, as File > New scene |

### Notes on the scene

![The 3D scene view with notes on a crate, a table and the ground, each a small mark with its words; the Notes view below lists them all](../media/scene-notes.png)

Any entity can carry a note for the people who make the game: what is missing here, who works on it, what a trigger is for. Entity > Write note, or `note_write`, puts one on the selected entity. A note that marks a place and no entity comes from Entity > 3D object > Note, or 2D object > Note.

A note is a `scene_note` component, so its `words`, `color`, `author` and `done` are changed in the Inspector, and undone, copied and saved as everything else. The scene view, in 2D and 3D, shows it as a small mark in its color with its words (`src/workshop/views/notes`). Words past 40 letters are cut short until the entity is selected. Where marks would cover each other, the nearest shows its words and the others only a dot. A click on a mark selects its entity, and a drag moves it. Entities hidden in the Hierarchy hide their marks too; turned off ones keep them.

Window > Notes lists the notes of the open scenes with their color, words, author and entity. A click selects the entity and moves the scene view to it. The box at the left marks a note as done, which hides its mark in the scene view until the entity is selected. The list shows the open notes at first; the choices above it show the done ones or all, and those of one author. A new note takes the name you gave for [working together](sharing.md#working-together) as its author. The search finds words, authors and names, the plus writes a note on the selected entity, and the eye hides the marks in the scene view.

Shipping leaves the notes out of the game, also those in other scenes and in patterns.

| Action | Does |
| --- | --- |
| `note_write [id=@...] [words="..."] [color="1 0.4 0.3 1"] [author="..."]` | Puts a note on an entity, the selected one when left out, or changes the one it has |
| `note_close [id=@...] [done=on]` | Marks a note as done, or opens it again |
| `note_list [which=open] [author="..."]` | Lists the notes: the entity's id, its name, open or done, the author and the words, split by tabs |
| `note_go id=@...` | Selects the entity and moves the scene view to it |
| `note_show [shown=on]` | Shows the marks in the scene view or hides them |

### Still and moving entities

Walls, floors and houses never move, and much can be made ready for them once instead of on every frame. Entity > Still or moving, or `still_mark`, says so: it gives the selected entities and everything under them a `still`. Used on entities that have it, it takes it off. Entities without a `still` may move.

| Field of `still` | Default | What it does |
| --- | --- | --- |
| `light` | on | Bake light gives the entity's mesh or model [baked light](play.md#baked-light), without a `baked_3d` added by hand |
| `paths` | on | Navigation meshes count it. A [navigation mesh](navigation.md) with `from` at still is built from nothing else; with `paths` off, every navigation mesh leaves it out |

Drawing goes by the mark too: a still entity below another is not laid out again when something elsewhere moves.

The mark is a promise and holds nothing in place. An entity that has, or is under one that has, a dynamic or kinematic body, a `walker`, a `thrown`, a `vehicle`, a `follow` or a navigation agent or flyer moves, so the action leaves it out and says how many it left. If a `still` is on such an entity all the same, the Inspector says under it what moves it. When a still entity is somewhere else than it was after its first tick, whatever moved it, the game's log warns once, with the entity's name and what moved it if that is known. The picture stays right even then, but its baked light is gone until the next bake. Moving a still entity in the editor while the game is stopped is fine; bake again afterwards.

| Action | Does |
| --- | --- |
| `still_mark [id=@...] [still=on] [below=on]` | Marks an entity, or the selected ones, and what is under them as still, or takes the mark off |
| `still_list` | Lists the still entities: the id, the name and what moves it anyway, split by tabs |

### Several scenes at once

![Two scenes open together: the Hierarchy shows a header for plaza.scene and one for evening-lights.scene, which is active, and a lantern of the second is selected in the scene view](../media/several-scenes.png)

A level can be split into several scenes, such as one for the town and one for its lights, and edited as a whole. Right-click a `.scene` file in the Content view and pick "Open beside this scene". The Hierarchy then shows a header for each open scene with its entities under it (`src/workshop/views/scening`). Click a header to fold it.

One scene is active, and new entities and placed patterns go into it; an entity made under a parent goes into the parent's scene. Right-click a header to make its scene active or to close it. Undo and redo run through all open scenes in the order the steps were made.

Each scene saves to its own file, and only when something in it changed. A scene that was changed outside while it was open beside another is never written over: saving stops and says so. Closing a scene saves it and takes its steps out of the undo history.

Scenes have to open on their own, so an entity cannot be moved under a parent in another scene, and a field cannot be set to an entity of another scene. Playing runs every open scene together. Shipping, templates, saved versions and shared editing use the main scene, the one that was opened first. Opening another scene in its place closes the ones beside it.

| Action | Does |
| --- | --- |
| `scene_beside_open path=...` | Opens a scene beside the open one |
| `scene_beside_close path=...` | Saves a scene that is open beside the main one and closes it |
| `scene_active path=...` | Makes an open scene the one new entities go into |
| `scene_beside_list` | Lists the open scenes, the main one first, one a line as path, `main` or `beside`, `active` and `changed` |

### Scenes that open by distance

A large level loads in parts when it is made of scene regions: boxes that each name a scene, which opens while the game plays when the player comes near and closes behind them ([scripting.md](scripting.md#scenes-that-open-by-distance)). Nothing has to be built that way from the start (`src/workshop/regioning`):

- Select what belongs together, such as a house with everything in it, and pick Entity, World, Move into a region. The entities move into a scene file of their own in the `regions` folder, with their ids, and a region of their size stands in their place. An entity goes with everything under it, so select the top one.
- Mark what never moves as [still](#still-and-moving-entities) and pick Entity, World, Cut into regions. With nothing selected, everything still is sorted into a square grid, one scene for each cell that has something in it. With a selection, that is cut instead.

Both are one step to undo. A scene cannot point into another, so an entity that points at one that stays, or is pointed at by it, cannot move alone: Move into a region says which field stands in the way, and Cut into regions leaves both where they are.

A selected region shows its box in the scene view, with a second box around it for how near a visitor has to be. Edit region's scene opens its scene [beside this one](#several-scenes-at-once), to see and edit it in its place. Close it again before playing to see it come and go, since a scene that is open in the editor is there from the start.

| Action | Does |
| --- | --- |
| `region_make [id=@...] [path=regions/house.scene]` | Moves the entity, or the selected ones, into a region |
| `region_cut [cell=100]` | Cuts the selected entities, or everything still, into regions of so many units |
| `region_edit [id=@...]` | Opens the region's scene beside this one, or those of all regions |
| `region_list` | Lists the regions, one a line as `@id`, scene, size, and `there` or `missing` |

These need the editor's window; the recent ones also need its recent file. The editor window remembers each project it opens in `recent.lines` in Lathe's settings folder: the newest 30 and every pinned one, with when each was opened:

```
lathe recent 1
project "C:/Users/me/Documents/Lathe/Spark/project/Spark.lathe" 1797614460000000000 pinned
project "C:/Users/me/Documents/Lathe/Kite/project/Kite.lathe" 1797528060000000000
```

Shots never write it; `--recent file` points the editor at another one, which shots read. Local time comes from `GetTimeZoneInformation` on Windows and from `/etc/localtime`, read as a TZif file, on Linux (`src/os/time/clock`).

### Settings

![The Settings view on its Editor page](../media/settings.png)

The Settings view (`src/workshop/views/settings`) keeps the editor's own settings apart from the project's. Every control runs an action, so the same can be done from the console or over MCP. `settings_show page=project` opens it on the Project page, and `row="Intro films"` scrolls to the setting or heading that starts with those words. Labels and fields share the view's width, so the pages fit down to 1100 pixels wide.

| Page | Setting | Action |
| --- | --- | --- |
| Editor | Theme: follow Windows, dark or light | `theme_use theme=dark` |
| Editor | [Language](#the-editors-language) of the menus, buttons and labels | `editor_language language=de` |
| Editor | Interface size, 50 to 200 percent | `zoom_set percent=125` |
| Editor | Tile size: how large pictures are in the Content view | `content_tiles size=large` |
| Editor | Frame rate the editor draws at | `game_frame_rate fps=120` |
| Editor | HDR: off, HDR10 or scRGB, for a display with HDR on in Windows | `display_hdr range=hdr10` |
| Editor | Show stats over the Game view | `game_stats shown=on` |
| Editor | Check code while typing ([above](#the-error-list-and-output)) | `code_checking checking=off` |
| Editor | Code editor: automatic, Visual Studio or VS Code ([above](#code-in-visual-studio)) | `code_editor_use editor=vscode` |
| Editor | Programs that models, pictures and sounds are edited in ([importing.md](importing.md#editing-a-file-in-another-program)) | `program_set kind=models path=C:/tools/Kiln.exe` |
| Editor | Color of each part of the window, for the theme in use; a selected row takes a softer shade of the accent, and what is selected in a scene, a graph or on a timeline is drawn in the color of marks | `editor_color part=accent color=#C2C4C9 theme=dark` |
| Editor | Back to Lathe's colors in both themes | `editor_colors_reset` |
| Code | Size of the code's text, 8 to 32 pixels | `code_text_size size=15` |
| Code | Set of colors: Lathe, Harbor, Ember or Quiet, each for the dark and the light theme | `code_colors_use set=harbor` |
| Code | Color of each kind of word, for the theme in use | `code_color kind=comment color=#677182 theme=dark` |
| Code | Back to Lathe's colors and size | `code_colors_reset` |
| Project | Name, scene, code folder, controls (action file), mixer, shared cache ([importing.md](importing.md#the-cache)), window width and height, full screen or a window to start in, players, compiler | `project_set field=width value=1920`, `project_set field=screen value=window` |
| Project | Pictures: how carefully they are [packed](materials.md#packed-pictures) | `project_set field=pictures value=best` |
| Project | Sketches in the shipped game: [left out, hidden or shown](ship.md#sketches-in-a-shipped-game) | `project_set field=sketches value=hidden` |
| Project | File checks ([importing.md](importing.md#checks)) | `project_set field=check_missing value=stop` |
| Project | Memory budgets for each kind of memory ([profiler.md](profiler.md#memory-budgets)) | `project_set field=memory.sound value=64` |
| Project | Vault for large files ([importing.md](importing.md#large-files-outside-version-control)) | `project_set field=vault value=../vault` |
| Project | Tick rate, catch-up and speed of play ([simulation.md](simulation.md)) | `project_set field=tick_rate value=128` |

The colors of the window stand below the other settings of the Editor page. A click on a swatch opens the color picker, and a color that was changed gets a button that puts Lathe's own back:

![The colors of the editor window in the Settings view](../media/settings-colors.png)

The Code page shows a sample of code in the colors as they are. A click on a swatch opens the [color picker](#picking-colors), a color can also be typed as `#RRGGBB`, and one that was changed has a button that brings the set's own back. Picking a set drops the colors that were changed. The dark and the light theme keep their colors apart.

The Editor and Code pages are kept in `appearance.lines` and `programs.lines` in Lathe's settings folder and applies to every project. The Project page is the open project's `.lathe` file: a change is checked by reading the file back as a project before it is written, so a name that is not a plain file name, an empty scene, a window smaller than 64 pixels or a compiler other than clang or lathe is refused with the reason and the file is left alone. The scene, code folder and controls each have a Browse button for the system's file dialog (for the code folder, pick any file in it); paths are kept from the project's folder. A new scene, code folder or way to pack pictures is used the next time the project opens.

### Checking the project

**Game > Check the project** (`checkup`) looks through the open scene, the game's files and its code, and lists what is slow, risky or out of date in the Checkup view. A click on a line goes to it. The hammer on a line fixes that one, and the one in the bar fixes all that have a fix. Every fix is an ordinary action, so the changes to the scene and to code can be undone.

| It finds | The fix |
| --- | --- |
| An entity marked still that something moves | Takes the mark off |
| A falling body whose collider is a whole model | A shape wrapped around the model |
| Particles with more than 20,000 at once | At most 20,000 |
| A sun with shadow pictures above 4096 | 2048 |
| More than 16 other lights with shadows | No shadows on those that reach least far |
| The same model twice in one place, without children | Destroys the second |
| A file that is named but missing | |
| A `.png` larger than 4096 on a side without an import setting for its size | Imports it at 4096 |
| `lathe::` with a name the SDK does not have | The nearest name it has, when one is near |
| `while ( true )` or `for ( ;; )` with nothing in it that leaves | |
| A `static` value that can change, which starts over when the code reloads | |

The project remembers which version of the SDK it was last checked with, in its cache folder. After an engine update the view says that the engine has changed; run it again then. Read what a name would become before fixing it: the nearest name is a guess. Names used after `using namespace lathe` are not looked at.

`checkup` prints the same list, one per line, with the action that fixes each after the last tab. `code_swap file=module/rules/rules.cpp line=12 from=old_name to=new_name` is the one that changes code.

### Saving before closing

Closing a code file with changes, opening another project, or closing Lathe while code files have changes brings up Save changes? over the window, listing the files with changes. Save writes them and goes on; Don't save drops the changes and goes on; Cancel, or Esc, keeps everything open as it was. Enter is Save. The editor saves the scene as it changes, so a scene is listed only when that failed, with the reason, or when it has no file yet; Save then tries again, or makes `untitled.scene` in the game's folder.

### Recovering after a crash

Because scenes save as they change, a crash can only lose code that was typed and not saved. So every two seconds, while a code file has changes that are not saved, the editor keeps a copy of its text in the game's `.lathe/recovery` folder (`src/workshop/recovering`), with a `.gitignore` beside it so Git leaves the folder out; saving the file, closing it, or choosing Don't save removes its copy. When a project opens and copies are there that differ from the files on disk, the Code view lists them above the editor: Restore opens each file with the changes put back, not saved yet, and one undo takes a file back to what is on disk; Discard drops the copies. Copies that match the disk are removed quietly.

## Playing

Play (`src/play`, the same code a shipped game runs on, see [ship.md](ship.md)) writes the scene's world to its binary form and reads it into a new play world, registers the same modules there (the ones `--module` built), and runs it at the project's tick rate, 60 ticks a second unless Settings says otherwise ([simulation.md](simulation.md#tick-rate)). The hierarchy and inspector then show the play world, and the status bar counts its ticks. The inspector's fields [change the running game](#changing-values-while-it-plays); actions that edit the scene refuse until it stops. Pause stops the ticks and offers Step, one tick at a time; Stop throws the play world away, so the scene, its steps and its saved state are exactly as they were before Play.

With `--actions file`, Play also reads the game's action file ([input.md](input.md)). A click in the game view while playing gives it the keyboard and gamepads, and an accent frame around the view shows it has them; each tick the actions are sampled from the devices and written to the play world's `input` resource before the input phase runs, as in the game itself. Esc, a click outside the view, or Stop gives the keys back to the editor, and everything held is let go.

A game that [looks around with the mouse](input.md#looking-around) holds the mouse as well while it has the keys: the pointer is hidden and stays where the click was. Esc or Stop gives it back there, and so does switching to another window. When the game shows its pointer, for a menu, the keys stay with the game. With several players in the Game view, the mouse follows the one that is steered.

### Changing values while it plays

While the game plays, the inspector's fields stay fields: drag a number, type into it, tick a box, or pick a color, a choice or a layer, and the running game has the new value from its next tick on, paused or not. The scene keeps its own value, so Stop brings it back; [pin the component](#keeping-changes-made-in-play) to keep the new one instead. Each edit runs `play_set`, which sets the field on every selected entity, or on one named with `id`:

```
play_set id=@12 field=light_3d.strength values=2.5
play_set field=position.value part=1 values=4
```

A change belongs to the tick it was made at. [Going back](#rewind) before it shows the value from before, and going forward again makes the change again at the same tick, so the world there is the same, hash for hash. Playing on from an earlier tick drops the changes that came after it. A recording under way ends at the change, since a replay runs the inputs alone again and would not make it.

An entity's parent and its components stay as the game has them, and a file's field takes a typed path but has no pick button. While a recording is being watched, or with several players, every field is only shown: colors with their swatches, gradients as bars and choices by name.

### Keeping changes made in play

![Playing, with a keep pin on each component's header in the inspector and Position's pinned in the accent tone](../media/keep.png)

While the game plays, each component's header in the inspector has a pin in place of its remove button. Clicking it runs `play_keep id=@... type=...`, which marks that component to keep; the pin turns the accent color, and a second click, or `keep=false`, stops keeping it. When play stops, every kept component is copied from the play world into the scene as it is at that moment, all of them as one "Keep play changes" step that undo takes back, and the status bar says how many were kept. A component whose entity is gone from the play world, or that did not change, is left as it was. Playing again starts with nothing kept. The round button beside the pin records the component into a clip instead; see [animation.md](animation.md#recording-play-into-a-clip).

### Rewind

While the game plays, its play world keeps a snapshot every 30 ticks and the input of every tick. The timeline in the bar spans every tick that can be reached; dragging it pauses the game and takes it to that tick by restoring the snapshot at or before it and running the recorded ticks up to it, so the world there is the same, hash for hash, as when it was first played. The hierarchy, inspector and game view show it. The timeline can go forward again as far as the game has played; Resume or Step from an earlier tick plays on with fresh input and replaces what came after it. Up to 36,000 ticks (ten minutes) are kept; when that fills, the older half is dropped. A shipped game keeps no history.

### Recording a clip

![Thirty-six balls falling through lit pegs into bins, recorded from the editor as an animated PNG](../media/clip-plinko.png)

`lathe --editor --project <file> --scene <file> --view game --record clip.png --size 1600x900` plays the scene from its first tick without a window and writes what the editor shows as an animated PNG: one frame every `--record-every` ticks (2 by default, 30 frames a second) for `--record-ticks` ticks (120 by default, two seconds). `--view`, `--select`, `--act`, `--workspace` and `--light` set the editor up as they do for `--shot`, `--play-ticks` plays that many ticks before the first frame, and `--reference` draws on the processor instead of Vulkan. The clip loops forever; browsers show it moving, and viewers that do not know animated PNG show its first frame. It never reads or writes the settings folder.

Each frame stores only the box that changed since the one before, and the pixels in that box that stayed the same are stored clear and drawn over the frame before, so a clip where a few things move stays small. A frame equal to the one before makes the one before last longer instead. `--record-tolerance n` (8 by default, 0 to keep every value exactly) counts a pixel as unchanged while its red, green and blue differ from what the clip already shows by at most n of 255 together; the comparison is with what is shown, not with the frame before, so small changes never add up to more than n. The clip above is 60 frames at 1600 by 900 in 1.5 MB.

The writer and a reader that takes every blend and dispose mode of the format are in `src/image/apng`.

### Changing code while it plays

With a module, the editor's window watches the module's folder. Save a file there and the module is built in the background ([live.md](live.md)); when the build is fine, the authored world takes the new code with every entity and value kept, and so does the play world if the game is playing, so the game goes on from the same tick with the new rules. The status bar says how long the build took. Rewind starts again from the swap, since older marks hold the old code's layouts. A change that does not build leaves the old code running, puts the first problem in the status bar and lists every problem in the Code tab.

Build in the bar, Game > Build or Ctrl+Shift+B (`game_build`) builds at once without waiting for a save, compiling only what changed; Game > Rebuild all (`game_rebuild`) compiles every file again and links anew, ignoring what earlier builds kept. Both run on the same background thread as a save, so the editor and the game keep running, the button reads Building until the build is handed over, and the new code swaps in as above. Play never waits for a build: the code is built when the project opens and after every change.

### Code in Visual Studio

Game code can be written in the Code view, in Visual Studio or in Visual Studio Code. Each build of a module writes a solution beside its Visual Studio project ([build.md](build.md#your-own-editor-and-debugger)): building it in Visual Studio runs `lathe build`, and F5 starts the editor on the project under Visual Studio's debugger, so breakpoints in the module stop the game as it plays. A workspace for Visual Studio Code is written beside it and does the same. Open in code editor starts the program picked as Code editor in the [settings](#settings): Automatic, the default, takes Visual Studio when it is installed and VS Code otherwise.

| Do | Does |
| --- | --- |
| Game and Open in code editor, or the `{ }` button in the Code view | Opens the solution in Visual Studio, or the workspace in VS Code |

| Action | Does |
| --- | --- |
| `code_open [file=path] [line=12] [editor=vscode]` | Opens the whole game, or one file at a line, in the picked program or the one `editor` names. Visual Studio gets the solution, or the file in the Visual Studio already open (`/Edit "file" /Command "Edit.GoTo 12"`), and is the newest one the installer's `vswhere` names. VS Code gets the workspace, and the file with it (`"game.code-workspace" --goto "file:12"`), and is looked for in its usual folders and on `PATH`. When the program is not found, the system's own one for the file opens it. It needs a project with a module, is not a step, and outside the editor's window only says what it would run |
| `code_editor_use editor=vscode` | Picks the program: `automatic`, `studio` or `vscode` |

### The code editor

The Code view edits the game's code in Lathe itself. Double click a `.cpp` or `.h` in the Content view, in its folders or in its tiles, or click a problem in the Code view, and the file opens in a tab, at the problem's line. Each open file has a tab with its mark and a dot while it has changes that are not saved. The file in front fills its tab with the editor's color, so the tab joins the text under it; the others stay flat with dimmer names, and the close button shows on the front tab and on the tab under the pointer, with its room kept on the rest so tabs never shift. Closing a file with changes asks whether to save them first ([Saving before closing](#saving-before-closing)). Several `code_edit` calls in a row, from MCP or `--act`, open every file, the last in front. Over the text the pointer is the text cursor, as it is over every text field in the editor. Saving runs the same build as saving from another editor, so a game that is playing takes the change at once. Problems from the last build are underlined where they are, and their message shows under the pointer.

The editor colors each name by what it stands for, with one set of colors for the dark theme and one for the light (`src/workshop/coloring`), which can be changed under [Settings](#settings) with the size of the text. It reads the whole file, not one line at a time:

| Colored as | What |
| --- | --- |
| Keyword | `int`, `float`, `auto`, `const`, `sizeof`, `true`, `nullptr`, `new` and the other keywords |
| Control keyword | `if`, `else`, `for`, `while`, `do`, `switch`, `case`, `default`, `break`, `continue`, `return`, `goto`, `try`, `catch`, `throw` and the `co_` keywords |
| Type | Structs, classes, unions, `typedef` and `using` names, template parameters, and the fixed-size integers |
| Enum | Enums and their values, also as `kind::VALUE` |
| Function | Functions where they are declared, called or named |
| Macro | Every name a `#define` makes, here or in the files Caliper reads, where it is defined and where it is used |
| Local, parameter | A function's parameters where they are declared and used, and its locals from where they are declared, also names bound by `auto [ a, b ]`, until their block ends |
| Field | Members after `.` and `->`, and the members a struct declares |
| Namespace, global | Names before `::` that are not types, and names declared outside functions |
| String | The text of a string or character literal; its quotes and prefix in a lighter shade, and escapes like `\n` in their own color |
| Number, comment, operator | Numbers with their endings; comments; operators and brackets |
| Directive | `#include`, `#define`, `#pragma once`, `defined` and the other preprocessor words; an `#include`'s file is a string |
| Excluded | Code in an `#if`, `#ifdef` or `#elif` branch that is not taken is grayed, judged for a Windows x64 build (`_WIN32`, `_WIN64`, `_M_X64`, `__clang__` are defined; `__linux__` is not) |

New lines are indented by the brackets around the caret rather than by the line above: one tab more for each open `{`, `(` or `[` (counted from the line that opened it, never from brackets in strings or comments), one more for the single statement after an `if`, `for`, `while`, `else` or `do` with no brace, and one more for a `case`'s body. Enter between `{` and `}` opens the block with the caret inside it, Enter before a `}` puts the brace under the line that opened it, and a line left holding only its indent is emptied. A `}` typed as the first thing on a line moves to the indent of the line that opened it, and a `{` typed there moves back to the level of the `if` above. The editor keeps the file's line ends.

| Keys | Do |
| --- | --- |
| Ctrl+S | Save |
| Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z | Undo, redo; letters typed in a row are one step |
| Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V | Select all, copy, cut, paste; with nothing selected, copy and cut take the whole line |
| Ctrl+D | Duplicate the line or the selection |
| Ctrl+/ | Comment or uncomment the lines |
| Tab, Shift+Tab | Indent; on a selection, indent or outdent every line |
| Ctrl+F, F3, Shift+F3 | Find, next, back |
| Ctrl+Space | Ask Caliper for names here |
| F12, or Ctrl and click | Go to Definition: the body of the function, the struct or enum, or the line that declares the field, variable or macro |
| Ctrl+F12 | Go to Declaration, in the header when there is one |
| Shift+F12 | Find All References to the name under the caret ([below](#find-all-references)) |
| Alt+Left | Go back to where the last jump began |
| Alt+O | Switch between a header and its source |
| Ctrl and the wheel | Larger or smaller code text |
| Arrows, Home, End, Page Up, Page Down | Move; Ctrl moves by words or to the ends of the file, Shift selects |
| Double click | Select a word |
| Esc | Close Caliper or find, then give the keys back to the editor's shortcuts |

A right click in the text opens a menu with these, each beside its keys (`src/workshop/views/coding`). A click inside a selection keeps it. Definitions are looked for in the open files as they stand, the game's code folder and the SDK's header (`src/workshop/declaring`); a local is found in its own function first.

| Action | Does |
| --- | --- |
| `code_edit file=path [line=12]` | Opens a file in the code editor, at a line when one is given |
| `code_save` | Saves the file in front |

### Caliper

Caliper is the code editor's completion. Typing a name, a `.` or `->` after a variable, or `::` after a namespace or type opens it under the caret with the names that fit, best first: names that start with what was typed, then names that start with it in another case, then names whose letters come in order (`pj` finds `player_jump`). Each shows its kind and, for a function, its parameters. Up and Down pick, Tab or Enter put the name in, Esc closes it, and a click takes one. It shows eight at a time and scrolls with the pick.

It knows the C++ keywords, everything the SDK declares, and the structs, fields, enums, values and functions in the module's `.h` and `.cpp` files, read with the same reader reflection uses; after `.` it finds the variable's type a few hundred lines back and offers that type's fields. A name it does not know after `owner::` is offered from the file's own uses after the same `owner::`, and words already in the file are offered too. The names are read again after every save and every build.

### The Error List and Output

![The Error List under the code editor, with the same warning underlined in the code](../media/errors.png)

Every build of the game's code, when the project opens and after every save, fills the Error List (`src/workshop/views/errors`) and writes to the Output view (`src/workshop/views/output`). In the editor, errors are underlined in red, warnings in yellow and notes in gray, with the message under the pointer. A file that did not change keeps its warnings: the build keeps what the compiler said beside each object (`.said`) and reads it back when the object is reused, so a warning does not vanish just because its file was not compiled again.

The code is also checked as it is typed, so mistakes show before a build (`src/code/build/checking`). When the file in front has changes that are not saved and typing has paused for 0.6 seconds, clang reads the editor's text, not the file on disk, with the module's own flags and `-fsyntax-only`, in the background; its errors and warnings for that file replace the last build's in the squiggles and the Error List, and the rest of the build's problems stay. Saving builds as before, and the build's answer takes over again. Nothing is written by a check.

The Error List has a row for each problem: its mark, the message, the file and the line. The Errors, Warnings and Messages buttons show their counts and hide or show their rows, and the search field keeps the rows whose message or file holds the words. A click picks a row and a double click opens its file at its line.

Analyze code, beside the search field and in the Game menu, looks for mistakes that a build does not see (`src/code/build/analyzing`). It follows the paths through each of the game's source files without running them and finds empty pointers that are read, divisions by zero, values used before they are set and memory used after it was freed. It works in the background, four files at a time, on the files as they were last saved. Each problem is a warning in the Error List, and the messages under it say which path leads there. The list goes back to the build's own problems at the next build. The action is `code_analyze`; without a window it waits and returns the problems as text. It needs clang, also when the game is built with Lathe's own compiler.

Check while playing, in the project's settings, watches the code while the game runs in the editor. An index outside its array, an empty pointer that is used, a sum, difference or product that does not fit its type and a shift by too many bits are written to the [Log](#the-log) as errors with their file, line and column, once for each place. The game goes on afterward, except after a division by zero or the use of an empty pointer, which stop the program. The setting is the line `guard on` in the `.lathe` file, takes effect the next time the project opens and needs clang; shipped games are built without it.

The Output view shows the output from Build, from Lathe, from Imports ([importing.md](importing.md#the-cache)) or from Checks ([importing.md](importing.md#checks)), picked above it. Build has one block per build: when it started, each problem as `file(line,column): level: message`, and how it ended, with the time and the counts. A double click on a problem's line opens it. Lathe is everything the editor said, as in the Console. Clear all empties the one shown; Build keeps its newest 4000 lines.

### The Log

![The Log tab under a pier at sunset: notes about the rising water, and the failed check that paused the game at tick 169](../media/log.png)

The Log view (`src/workshop/views/log`) lists what the game's code [wrote to its log](simulation.md#writing-to-the-log): the level, the tick, the system and the message. The buttons above it count the errors, warnings, notes and details and hide or show them, and the search field keeps the lines whose message or system holds the words. The list follows the newest line until it is scrolled up. A message that starts with a place, as `file(line,column): message`, shows the file without its folder, and a double click opens the code there. In a narrow view the buttons show only their counts, and the pointer over a message tells its system. In a networked game the server and every player have a log each, picked on the right. The log stays when the game stops, until it is played again.

Pause on errors, on the right of the bar, pauses the game after a tick that wrote an error or failed a [check](simulation.md#checks), and picks the line that caused it. In a networked game it watches the side the Game view shows.

| Action | Does |
| --- | --- |
| `play_log_pause on=on` | Pauses the game after a tick with an error; `on=off` lets it go on, and without a value it switches over |
| `play_log level=warning search=door last=20` | Returns the newest lines of the log, oldest first; `side="player 1"` reads a player's in a networked game |
| `play_log_clear` | Empties the log |

### Sketches

![The Sketches view under the Game view: the names a system draws under, each with a switch, and what is drawn at this tick](../media/sketches.png)

What the game's systems [sketch in the world](simulation.md#sketching-in-the-world) shows in the Game view and in the Scene view, in 2D and 3D. The Sketches view (`src/workshop/views/sketches`) lists it. Names has a switch for each name, its color and how many it draws now. Drawn at this tick has every sketch with its kind, name, system, entity, place or words, and the ticks it still shows, newest first; a click on one selects its entity. Draw turns all of them on or off. The list of systems and Selected only show one system's sketches, those about one entity, or both together; what they leave out is still kept. In a networked game the view and the pictures can show what the server draws in place of what each player's game draws.

On the [timeline](#rewind) the view and the pictures show what was drawn at the tick it stands on. Systems of the `frame` phase run for the Game view, so theirs show when it does. The names that are off are remembered for the project, only for you.

| Action | Does |
| --- | --- |
| `play_sketches name=sight last=20` | Returns what is drawn at the tick the game is on, oldest first |
| `play_sketch name=sight on=off` | Turns one name off or on, or all without a name; without `on` it switches over |
| `play_sketch_filter system=aim entity=@5 side=server` | Shows only that system's, that entity's or the server's; without arguments all of them |
| `play_sketch_clear` | Forgets every sketch that is kept |
| `play_sketches_show` | Opens the Sketches view |

### Find All References

![References for speed, grouped by file](../media/references.png)

Shift+F12 on a name in the code editor, or `code_references name=...`, finds every place the game's code uses it (`src/workshop/referencing`). It reads every `.cpp`, `.h` and other C or C++ file under the module's folder with the same reader the coloring uses, so only whole names count, never words in comments, text or code an `#if` leaves out; a file open in the editor is read as it is there, changes not saved included. The References view lists them grouped by file, each with its line number and its line; a double click opens it. Over MCP or `lathe do` the action returns them as `file(line,column): line`.

| Action | Does |
| --- | --- |
| `code_references name=speed` | Finds every use of a name in the game's code and shows them in the References view |

### Git Changes

The Git Changes view (`src/workshop/views/changes`, `src/workshop/versioning`) is source control for the game's folder, run through the `git` program: the one on the PATH, else Git for Windows, else the one Visual Studio installs, else `/usr/bin/git`. It reads the repository in the background, so the window never waits on Git, and reads again every few seconds while it shows.

At the top are the branch, how many commits it is ahead of and behind its remote, and Fetch, Pull (only when the branch can move forward without a merge), Push (setting the remote branch the first time) and Refresh. Below are the commit message and Commit Staged, or Commit All when nothing is staged, which stages every change first. Staged Changes and Changes list the files with their marks (M changed, A added, D deleted, R renamed); the pointer over a file shows Stage or Unstage, and over a list's title Stage All or Unstage All. A click on a file shows its changes under the lists, with added lines marked, and a double click opens it in the code editor. A game that is not in a repository gets Create Git Repository. What Git refuses, such as a push with no remote, shows in red with Git's own words.

Each button runs an action, so the same works over MCP; there each action runs Git and waits for it.

| Action | Does |
| --- | --- |
| `git_status` | The branch line, then each change as its two status letters and its path |
| `git_stage path=...`, `git_unstage path=...` | Stage or unstage a file, or everything with `path=.` |
| `git_commit message=... [all=true]` | Commit the staged changes, or every change |
| `git_fetch`, `git_pull`, `git_push` | Talk to the remote |
| `git_init` | Make the game's folder a repository |

## The Game view

![The Game view shaped as a phone held upright, a pier at sunset between dark bars, with Aspect set to 9:16 phone in its bar](../media/game-aspect.png)

The bar over the Game view shows the game's size, and its settings for while it runs:

| Setting | Does |
| --- | --- |
| Aspect | The shape the game is drawn in: Project window (the project's width and height, the default), Free (the whole view), or 16:9, 16:10, 4:3, 21:9, 9:16 phone and 1:1, centered with dark bars around, so a game can be checked on screens it may run on. Not kept between runs |
| Color vision | Shows the game as a player with weak red, green or blue sees it, or with the filter that helps such a player ([interface.md](interface.md#color-vision)). In a view under 860 pixels wide it is only in Play > Preview > Color vision. Not kept between runs |
| Stats | Shows the profiler's frames a second, frame and tick times, draw calls, triangles, entities, memory and costliest systems in the game's top right corner, starting the profiler when it is not recording ([profiler.md](profiler.md#statistics-overlays)); the Scene view's Stats button does the same over the scene |
| Frame rate | Screen rate, unlimited, 30, 60, 120, 144 or 240 frames a second. The screen's rate is the default and follows the window from screen to screen; the editor waits for each frame's turn on a high resolution timer, so the frames come evenly. While nothing on the screen changes the editor draws only about 15 times a second, 5 when another program is in front, and is back at the full rate the moment the mouse moves, a key goes down or something moves by itself. The game's own ticks stay at the project's tick rate either way |

The window never waits for the graphics driver. The first time a driver sees Lathe, or after an update of either, it has to compile what draws the scene; that runs on other threads, and the Scene and Game views say so and fill in when it is done, while the rest of the editor stays in use.

Stats and the frame rate are kept with the theme in `%APPDATA%\Lathe\appearance.lines` and come back the next time.

### Previewing a device

![The Game view showing a pier at sunset on an upright phone, with its frame, camera cut-out, quality tier and Touch in the bar](../media/game-device.png)

The device list in the bar shows the game as a phone, a tablet, a handheld, a laptop or a television would. The game is drawn at the device's own resolution and scaled to fit the view, inside a frame, with the camera cut-out where the device has one.

| Device | Screen | Edges kept free | Touch | Quality |
| --- | --- | --- | --- | --- |
| Phone, upright | 1080 × 2340 | 110 above, 70 below | yes | Medium |
| Phone, sideways | 2340 × 1080 | 110 left and right, 60 below | yes | Medium |
| Small phone | 720 × 1280 | 48 above | yes | Low |
| Tablet | 2048 × 1536 | 40 above and below | yes | Medium |
| Handheld | 1280 × 800 | none | yes | Medium |
| Laptop | 1920 × 1200 | none | no | Medium |
| Television | 3840 × 2160 | 192 left and right, 108 above and below | no | High |

These are typical devices, not particular models. The free edges go into the safe area, so an interface anchored to it moves clear of the camera and the corners. Insets that the game's own style asks for still count when they are larger.

With Touch on, the left mouse button is a finger on the screen: it presses on-screen controls, drags and swipes, and `held.screen ( )` reports it. The mouse does not turn the camera while it is a finger. The quality list draws the game at the Low, Medium or High tier of `quality_3d` without changing the scene; Scene quality uses what the scene asks for. The preview does not slow the computer down to a device's speed, so frame times still have to be measured on the device.

| Action | Does |
| --- | --- |
| `game_stats [shown=on\|off]` | Shows or hides the stats; switches them over without `shown` |
| `game_frame_rate fps=screen\|unlimited\|30\|60\|120\|144\|240` | Caps the frames a second |
| `game_color_vision kind=full\|red\|green\|blue [show=filter\|seen] [strength=1]` | Shows the game with a color vision filter, or as seen without one |
| `game_captions shown=off\|speech\|all [text=guard.halt] [speaker=names.guard]` | Picks which [captions](sound.md#captions) the game shows, and shows one text now |
| `play_flashes [ticks=600] [every=1] [draw=card\|processor]` | Plays the game on and lists [flashes and stripes](interface.md#flashes-and-stripes) that can harm players. Play > Preview > Check for flashes |
| `game_aspect aspect=project\|free\|16:9\|16:10\|4:3\|21:9\|9:16\|1:1` | Shapes the Game view. Play > Preview > Aspect |
| `game_device [device=none\|phone\|phone_wide\|small_phone\|tablet\|handheld\|laptop\|television] [touch=on\|off] [quality=low\|medium\|high\|scene]` | Previews a device; choosing one sets touch and quality to what it has. Play > Preview > Preview device |

A change is saved to the scene file after each frame that made one. With no scene the editor starts an untitled scene in memory; `--shot` fills it with a few entities and draws one frame without a window, for pictures and the spacing audit.

## The Tests view

![The Tests view below the scene, two tests passed and two failed, with what failed and where under them](../media/tests.png)

The Tests view lists the [tests in the game's code](scripting.md#tests-that-play-the-game). It is not open at first; Window and Tests shows it. The buttons run all tests, run those that failed last time, and leave out those still waiting; a test under the mouse has a button that runs it alone. Tests run one after another between the editor's frames, so the window stays usable, and not while the game is playing. The search filters by title and name, and the count of failed tests shows only those when clicked.

Each test shows whether it passed, how many ticks it ran and how long that took. What failed stands below it with its file, line and tick. A double click opens the code there. Under a test whose [picture](scripting.md#tests-of-pictures) changed are three buttons: the kept picture beside the new one in the File Viewer, where the two differ, and keep the new one.

![A changed picture: the kept one and the new one side by side in the File Viewer, and the Tests view below](../media/test-pictures.png)

When the module's code changes, the results are cleared, because they were those of the old code.

| Action | What it does |
| --- | --- |
| `test_run [only=name] [failed=true] [wait=true]` | Runs tests; with `wait` it answers when all are done, with every result |
| `test_stop` | Leaves out the tests that have not started |
| `test_list [only=name]` | Returns every test and its result |
| `test_report path=file.xml` | Writes the last results as JUnit XML |
| `test_picture only=name [picture=title] [difference=true]` | Shows a picture a test keeps beside the new one in the File Viewer, or where they differ; an assistant gets it back |
| `test_accept [only=name] [picture=title]` | Keeps the new pictures of the tests that failed over them |

## The journal

Every change the editor makes to a document goes through the journal (`src/workshop/journal`), so every change can be undone, redone, saved and, later, sent to collaborators. A document is one scene in a world with its scene set.

| Call | Records |
| --- | --- |
| `journal_create ( doc )` | A new entity in the document's scene, with a new stable id; returns the id |
| `journal_destroy ( doc, id )` | Removes an entity; one with children is refused until they are moved or destroyed |
| `journal_set ( doc, id, "health.amount", "2.5" )` | Sets a field, adding its component if needed. Values are written as in scene files: numbers, `true`, quoted text, `@id` links |
| `journal_add ( doc, id, "label" )`, `journal_remove ( doc, id, "label" )` | Adds a component with its defaults, or removes one |
| `journal_move ( doc, id, parent, order )` | Moves an entity under another, or to the top with parent 0; moving an entity under itself or its own child is refused |
| `journal_file ( doc, path, before, after, write, title )` | Writes a file of the game's, such as a state machine, through the given writer and keeps its text before and after |

Each change is an operation holding the entity's id, the component's name, and the component or whole entity before and after, written as scene lines. Undoing applies the before lines, redoing the after lines, so links, texts and buffers come back exactly, and hierarchy lists are rebuilt. A file change writes the file's whole text back instead, byte for byte, through the writer it was made with.

`journal_begin ( doc, title, actor )` and `journal_end ( doc )` group changes into one step: a drag that sets a field a hundred times is one step with one operation, the first value before and the last after. Outside a group, each change is a step of its own, titled after what it did. `journal_cancel ( doc )` undoes an open group and records nothing.

`journal_undo` and `journal_redo` move through the steps. `journal_saved` marks the saved point; `journal_dirty` is true whenever the document is elsewhere. A new change after undoing past the saved point drops the redo steps and the saved state can no longer be reached, so the document stays dirty until it is saved again.

A change that cannot be made (an unknown entity, type or field, a value of the wrong kind) is refused with the reason in `doc.problem`, and leaves the document exactly as it was.

### The History view

The History view (`src/workshop/views/history`, Window > Project > History) lists what has been done to the scene: the scene as it was opened, then every step with its number, title and who did it (an editor user, an MCP client or a command). The current step is marked, steps that were undone are dimmed with a redo mark until something new replaces them, and the step the scene on disk matches carries the save mark. A click on any row undoes or redoes as many steps as it takes to get there, through `edit_history`, so it is one action in the log. It refuses while the game plays.

| Action | Does |
| --- | --- |
| `edit_history step=2` | Goes to a step: 0 is the scene as it was opened, the count of steps the newest |
| `edit_history_list` | Lists the history, one step per line with its number, title and who did it; `*` marks the current step and `saved` the saved one |

### Saved states

![The States view under the scene: two saved states of a tea stall, the first being compared, and the key light's intensity shown as 34 in the state and 60 now](../media/states.png)

The history ends when the editor closes; a saved state lasts. A state is the open scene kept as it is under a name (`src/workshop/shelving`), to compare with or go back to later. The States view (`view_show view=states`, Window > Project > States) has a field for a new state's name and Save state, then the scene's states, newest first, each with Compare, Restore and Delete.

Compare lists what differs between the state and the scene now (`src/workshop/comparing`): a bar for each entity that was added, removed or changed, and under a changed one a row for each field that differs, with its value in the state, then its value in the scene. The comparison stands beside the list of states, or in its place when the view is narrow. A top entity moved in the Hierarchy is listed as Place, with what it came after then and now; the ones that only made room are not. The list follows every change, undo and redo until Stop comparing. Restore puts the scene back as the state was in one step that undoes: entities made again with their own ids, changed and destroyed, children before their parents. With `components`, only those components are put back, on the entities in both.

| Action | Does |
| --- | --- |
| `state_save name="First camp"` | Keeps the scene now as a state; a state of the same name is replaced. Edit > Save state |
| `state_list` | Lists the scene's states, newest first, one per line |
| `state_compare name=...` | Compares with a state; an empty name stops comparing |
| `state_restore name=... [components="position rotation"]` | Puts the scene back as the state was, or only the named components, as one step |
| `state_delete name=...` | Deletes a state |

#### Commits of a scene

![The States view with the commits of a tea stall on the left, and on the right the key light's color and intensity and the pot's roughness, each with its value in the commit and its value now](../media/versions.png)

When the game's folder is in a Git repository, every commit that changed the scene is a state as well (`src/workshop/revisiting`). The branch button in the States view lists them under the saved states, each with its day, its message, Compare and Restore, and Git > Compare scene with last commit goes straight to what has changed since. The comparison reads the same way: entities, components and fields, the commit's value and then the scene's, rather than lines of a file. Values are what is compared, so a number written another way or a field left at its default is no difference. Restoring a commit is one step that undoes, and leaves the repository alone.

Any other scene is compared by its file, the version on disk against the one in the commit, and so are patterns, [material graphs](materials.md#material-graphs) and [state machines](animation.md#state-machines) (`src/workshop/contrasting`). A graph lists its nodes and their inputs; a machine lists its states, transitions, parameters and events by name, so states written in another order are no change. In Git Changes, Compare parts over a picked file opens the same comparison.

| Action | Does |
| --- | --- |
| `scene_versions [file=...]` | Lists the commits that changed the scene, newest first, up to 50 |
| `scene_compare [version=HEAD] [file=...]` | Compares with a commit, branch or tag; `file` names another scene, a pattern, a material graph or a state machine in the game's folder. Git > Compare scene with last commit |
| `scene_restore [version=HEAD] [components="position rotation"]` | Puts the open scene back as it was in a commit, or only the named components, as one step |

A state's name is 1 to 64 letters, digits, spaces, dashes and underscores (presets use the same rule). States are scene files kept in the project's `.lathe/states/<scene>` folder, so each scene has its own and any can be opened as a scene. They need a project; without one the actions say so.

## Tutorials

![The Tutorial view under the scene on step 2 of Your first scene, the Hierarchy tab marked in blue, with Skip step and Stop](../media/tutorial.png)

A tutorial walks through the editor a step at a time (`src/workshop/tutoring`). Each step names a view and an action: the view's tab is marked in the color of marks, blue unless a theme changes it, and brought forward, and the step goes on as soon as that action runs, from a button, a menu, a shortcut, a command or an MCP client alike. The Tutorial view (`view_show view=tutorial`, Window > Help > Start tutorial) shows the step, which view it is in and what it waits for, with Skip step and Stop, and lists the tutorials to start when none runs. One is built in, Your first scene (`first_scene`): make an entity, name it, give it a component, change a value and play.

A project adds its own as `.tutorial` text files in its `tutorials` folder:

```
lathe tutorial 1
title Lights
step inspector field_set
Turn the lamp up: set its intensity in the inspector.
step game play_start
Press Play to see it lit.
```

`step` names a view by its key (`hierarchy`, `scene`, `game`, `inspector`, `content` and the others `view_show` takes) and the action that ends the step; the lines under it are the step's words. A step in a view that does not exist, or one that waits for nothing, makes the file refuse to load.

| Action | Does |
| --- | --- |
| `tutorial_start [name=first_scene]` | Starts a tutorial, the built-in one when no name is given. Window > Help > Start tutorial |
| `tutorial_skip` | Goes on to the next step without waiting |
| `tutorial_stop` | Ends the tutorial |
| `tutorial_list` | Lists the tutorials, one per line as name and title |

## Actions

Every operation is an action, defined once in `src/workshop/actions`: a name (`entity_create`), a title, a sentence on what it does, a menu place, a default shortcut, finder keywords, what it needs (an open scene, a selection, play stopped, an open project, a place to play, the game playing), typed arguments, and a run function. Running one checks its needs and arguments, opens one journal step titled after the action and named after who ran it, runs it, and keeps the step only if it succeeded. An action run while the editor holds a step open, as it does through an inspector drag, joins that step instead of making its own.

| Argument kind | Takes |
| --- | --- |
| text | Any text |
| number, whole | A number, or a whole number, inside its least and most |
| truth | `true` or `false` |
| entity | `@id`, or `none` |
| choice | One of its listed choices |

Arguments have defaults and can be required; an unknown argument, a missing one, or a value the kind cannot take is refused with the reason, and nothing changes.

The same definition is every door:

| Door | How |
| --- | --- |
| Command | `actions_command ( registry, context, "field_set id=@5 field=health.amount values=4" )`. Values with spaces are quoted, with `\"` and `\\` inside |
| Command line | `lathe do level.scene field_set id=@5 field=position.value "values=1 2 3"` opens the scene file (or starts it), runs the action and saves the file if it changed. `--module <folder>` builds and loads a module first so its components can be used. `--project <file>` opens the scene as a part of that project, which actions that write into the game's folder need, such as `light_bake` |
| Open editor | `lathe do --open play_start` runs the action in the editor that is open ([below](#commands-to-the-open-editor)) |
| MCP tool | `lathe_<name>`, with a JSON schema made from the arguments: types, descriptions, choices as enums, entity patterns, the required list. `lathe tools` prints them all |
| Finder | `actions_search ( registry, context, "undo", ready, found )` matches names, titles and keywords whatever the case, and with `ready` lists only what can run here |
| Menu and shortcut | Carried by the definition for the shell |

A game adds its own with the `action` attribute on a function of its code, and they come through every door above ([scripting.md](scripting.md#actions-of-your-own)). They change with the code: a build adds, replaces and removes them, and shortcuts people gave them stay.

The built-in actions: `entity_create`, `entity_destroy`, `entity_move`, `entity_rename`, `component_add`, `component_remove`, `component_json`, `component_fill`, `field_set`, `edit_undo`, `edit_redo`, the play tools below, `game_ship`, the content actions and `scene_open` ([above](#the-content-view)), `finder_open` ([above](#the-finder)), `entity_create_3d`, `tool_move`, `tool_turn`, `tool_size` and `view_frame` ([above](#in-3d)), `navigation_create` and `navigation_bake` ([navigation.md](navigation.md#in-the-editor)), `echo_point_create` and `echoes_bake` ([play.md](play.md#rooms-that-echo)), the bone and skin actions ([animation.md](animation.md#in-the-editor)), `code_open` ([above](#code-in-visual-studio)), the shortcut actions ([above](#shortcuts)), the zoom actions, and the view and workspace actions ([above](#views-and-workspaces)). `game_ship` needs an open project and is not a step: it ships the scene as it is in the editor, saved or not ([ship.md](ship.md)).

### Components as JSON

`component_json id=@5 type=game::health` returns a component's values as a JSON object, and `component_fill` sets them from one, adding the component if the entity lacks it. A fill is one undo step, and MCP has both as `lathe_component_json` and `lathe_component_fill`.

```
{"alive":true,"amount":4.5,"where":{"x":1.0,"y":-2.25,"z":0.1},"steps":[1,-2,3],"target":12}
```

| Field | As JSON |
|---|---|
| True or false | `true`, `false` |
| Number | A number. Whole numbers past 9007199254740992 either way are written as text, since many programs round them; `"inf"`, `"-inf"` and `"nan"` stand for what JSON has no number for |
| Choice with names | Its name; the number is taken too |
| Vector, color or other struct | An object of its own fields |
| Several values | A list, which must hold exactly that many |
| Link to an entity | The entity's id without the `@`, or `null` |
| Text | Text |
| List | A JSON list with any number of items; a buffer of `uint8_t` or `uint16_t` is text in hex |

A field that is left out keeps its value, and a field renamed with `was` is still found by its old name. A name the component does not have, a number that does not fit, a fraction for a whole number or an id nobody has refuses the whole fill, and the answer says where: `game::spot.where.y: a number is expected`. Nothing is changed then, not even the fields that were fine. An entity's parent is changed with `entity_move`, not with a fill.

Engine code uses the same reader and writer for any reflected type, resources and events included: `record_write` and `record_read` in `src/world/records`.

### Commands to the open editor

```
lathe do --open entity_create
lathe do --open view_show view=game
lathe do --open play_start --project games/Yard/project/Yard.lathe
```

`lathe do --open` hands the action to an editor that is already open on this computer, which runs it as if it were typed in its Console: the change is an undo step there, made by "command line", the new entity is selected, and the Console shows the line and its answer. The command prints the answer and returns 0, or `refused:` with the reason and 1. An action that needs a window or a running game works too, so a script can start the game, step it and stop it.

With several editors open, `--project` says which one is meant; without it the command lists the projects that are open and runs nothing. If one project is open twice, the editor opened last gets it. An action that asks for a file by dialog still asks in the editor.

Each editor listens on a port of its own that only this computer can reach, and writes the port and a new key to a file in your Lathe settings folder, which only your account can read. A program without the key is disconnected before its command is read. The file goes away with the editor.

### Links into the editor

A `lathe:` link leads into the project that is open, from a note, a document or a chat:

| Link | Does |
| --- | --- |
| `lathe:file/scenes/yard.scene` | Shows and picks the file in the Content view |
| `lathe:entity/42/scenes/yard.scene` | Selects the entity and looks at it; asks first when that scene is not the open one |
| `lathe:do/entity_create%20name%3DRock` | Shows the whole action and runs it only when you press Run |

Copy link in the menu of an entity or of a file copies one, and `link_copy line="entity_create name=Rock"` makes one for an action. Letters other than plain ones, digits and `/ . - _` are written as `%` and two hex digits. A note that holds a link has a button for it in the Notes view, and `link_open link=...` follows any. A link never reaches a file outside the game's folder, and nothing it asks to run starts by itself, nor with Enter.

`lathe link <link>` hands one to the editor that is open. `lathe link --register` makes this computer open `lathe:` links with that Lathe, for your account only: on Windows in the registry under `HKEY_CURRENT_USER\Software\Classes\lathe`, on Linux as `lathe-links.desktop` among your programs. Lathe never does this unless you run it.

### Scripts of actions

A script is a text file, named with the ending `.steps`, with one action on each line. `script_run path=tools/crates.steps` runs it, from the console, `lathe do`, MCP, a shortcut or another script; Game, Run script picks the file. A path is taken from the project's folder when a project is open.

```
# two crates, one on the other
crate = entity_create
entity_rename id=$crate name="Crate"
field_set id=$crate field=position.value values="0 1 0"
lid = entity_create parent=$crate
entity_rename id=$lid name="Lid"
```

- `name = action ...` keeps the action's answer, such as the id of a new entity, and `$name` in a later argument stands for it. `$$` is a dollar sign.
- Empty lines and lines starting with `#` are skipped.
- Every line is read, and every action looked up, before the first one runs, so a misspelled action changes nothing.
- The script stops at the first action that is refused and names its line. Scene edits next to each other are one undo step, and the ones since the last finished step are taken back when a line is refused. An action that is not a scene edit, such as `scene_open` or `game_ship`, finishes the step before it; what it did stays.
- A script can run another, up to eight deep.

`lathe do level.scene script_run path=crates.steps` runs one without a window, saves the scene if every line succeeded, and returns 1 if not, so it can be a step of an outside build.

## Play tools

The editor's Play, Pause, Resume, Step and Stop buttons run actions (`src/workshop/playing`), so an MCP client can do everything the buttons do and more. None of them is a step of the scene. They need a place to play, which the editor and `lathe --mcp` have and `lathe do` on a scene file does not; `lathe do --open` plays in the open editor.

| Action | Does |
| --- | --- |
| `play_start [paused=true]` | Copies the scene into a play world with the game's code, or starts a server and its players when the project plays [more than one](networking.md#playing-over-the-network-in-the-editor). The editor's window runs it at the project's tick rate unless paused; without a window, ticks run only when stepped |
| `play_step [ticks=N]` | Runs N ticks, 1 to 36,000, and returns the world's hash |
| `play_hold action=name [ticks=N] [x=1] [y=0]` | Holds one of the game's actions for the coming N ticks, as if a player pressed it; `x` and `y` aim a stick, whose `y` counts down the screen, so up is -1. A held button is pressed on its first tick. Needs an action file: the project's, or the editor's `--actions` |
| `play_rewind tick=N` | Takes the game back to tick N, or forward again within what it has played, and pauses there; returns the world's hash |
| `play_picture [out=file.png] [width=1280] [height=720] [samples=0] [bounces=8]` | Draws the game as it is, the engine's shapes and the game's own drawing, with the reference renderer: no window and no GPU needed. With `samples` it follows the light of the 3D scene from surface to surface ([play.md](play.md#stills)). Without `out` it is saved as the next number in the game's `pictures` folder. An MCP client gets the picture in the answer, and a file only when it names one |
| `play_set field=type.field values=... id=@id part=n` | Sets a field in the running game, on the selection when `id` is left out; `part` sets one number of it. See [Changing values while it plays](#changing-values-while-it-plays) |
| `play_read id=@id` | Returns the entity from the play world, every saved component written as in scene files |
| `play_status` | Stopped, or the tick, paused or not, the entity count, the ticks rewind can reach and the world hash |
| `play_pause [paused=false]` | Pauses, or lets it go on |
| `play_record` | Starts recording from this tick: each tick's world, input and hash. In a networked game it keeps the server's world and each player's own instead. Rewinding cuts the recording back to that tick, or drops it when going back before it began; a change of code ends it |
| `play_record_save [out=run.replay]` | Stops recording and writes the replay, without `out` as the next number in the game's `recordings` folder; it can be saved again until the game stops |
| `play_replay path=run.replay` | Opens the replay's world with the game's code as it is now, apart from the game being played, runs every recorded input and checks the hash after each tick. The recording of a [dedicated server](networking.md#servers) is run with everything its players did, and compared with the worlds it kept. Answers with the number of ticks, or fails naming the first tick that made a different world. A replay recorded before a change that alters the game fails at the first tick the change shows |
| `play_fuzz path=run.replay runs=50 seed=1` | Plays the recording again and again with its input changed at random: stretches held, copied from elsewhere, with the game's buttons mashed or all down, and with the sticks and the aim thrown about. Every run is played twice, and the first one that stops the game, leaves a NaN in a component or makes a different world the second time is saved in the project's `recordings` folder, to watch and to check with `play_replay`. The run being played is kept there as `fuzz.replay`, so when the game's code takes the editor down with it, `play_fuzz path=recordings/fuzz.replay runs=0` plays that very run. The editor waits while it works |
| `play_watch path=run.replay` | Plays a recording back in the Game view, as does a double click on it in the Content view. Pause, step, rewind and the timeline work as in a game |
| `play_watch_side side="player 2"` | Shows the same tick of the recording as another side had it: `server` or a player. The Game view's bar has the same choice |
| `play_watch_marks [on=true]` | Plays only the parts of the recording that the game marked, and lists the marks; the Game view's bar has the same switch, and the timeline shows the parts |
| `play_stop` | Throws the play world away; the scene is as it was |

A replay holds the world of every tick with a description of its types, and for a game that is not networked also the inputs and the hashes. `play_replay` runs the inputs again to see whether the game still does the same. `play_watch` runs no ticks: it shows the worlds as they were kept, with the sounds the ticks played, so a recording can be watched after the game's code has changed. Components and fields are matched by name as in a scene, and one the game no longer has is left out. Only the frame and draw systems run, with today's code. Of a tick's world a recording keeps what changed since the tick before.

![A match watched as player 1 had it: the side is picked in the Game view's bar, and the recording is in the Content view](../media/recording-view.png)

A program can build a level with the editing actions, play it and take a picture. Here a client named Level Tools plays a game with walls and coins through `lathe --mcp --project games/Glean/project/Glean.lathe`:

```
lathe: Level Tools ran lathe_play_start paused=true: playing a copy of the scene, paused at tick 0
lathe: Level Tools ran lathe_play_hold action=move ticks=120 x=0 y=1: holding move for 120 ticks
lathe: Level Tools ran lathe_play_step ticks=120: tick 120
lathe: Level Tools ran lathe_play_hold action=move ticks=75 x=1 y=0: holding move for 75 ticks
lathe: Level Tools ran lathe_play_step ticks=75: tick 195
lathe: Level Tools ran lathe_play_picture out=<path>: drew tick 195, 1280x720
lathe: Level Tools ran lathe_play_stop: stopped; the scene is as it was
```

![The picture it took: two coins gathered on the way up, the player against the top wall](../media/glean-agent.png)

```
lathe do level.scene entity_create
created @5849132375326253672
lathe do level.scene field_set id=@5849132375326253672 field=position.value "values=1.5 -2 0.25"
set
```

## MCP

`lathe --mcp` offers every action to other programs over MCP; see [mcp.md](mcp.md).

## The editor's language

![The editor in German, with the Settings view open; the names in the hierarchy and the files stay as they were given](../media/editor-german.png)

Settings > Editor > Language shows the editor's menus, buttons, labels and hints in another language. The choice is kept for the next start. Components and their fields keep the names they have in code. Names of actions, their arguments, project files and your own names stay as they are too, so scripts and agents work the same in every language.

A language is a phrase file, named after its code. Lathe looks in the `languages` folder of its settings first, then among the ones it brings, so your own file goes first:

```
lathe phrases 1
language de "Deutsch"
phrase "Save" "Speichern"
phrase "New scene" "Neue Szene"
phrase "# files" one "# Datei" other "# Dateien"
```

Each phrase is the English words exactly as the editor shows them, then the translated ones. A phrase that counts has `#` for its number and a text for each form the language has: `zero`, `one`, `two`, `few`, `many` and `other`, of which `other` is required. Words without a phrase stay English. Views show the names of your files, states, systems and languages with `gui::label_name`, which never translates.

![The list of languages in the settings, each with its flag and its own name](../media/editor-languages.png)

Besides English, Lathe comes with Spanish, French, German, Swedish, Turkish, Russian, Italian, Brazilian Portuguese, Polish, Ukrainian, Japanese, Korean and Simplified Chinese. They cover every menu, every action, the views' titles and the most common labels; long descriptions are still in English. A language of your own shows a globe in place of a flag. Japanese, Korean and Chinese are drawn with the system's own font for that language, since the three write some of the same characters differently.

To translate more, choose the language, run `editor_phrases` and open the views you want; `editor_phrases out=de.phrases` then writes the file with every word that was drawn without a translation at its end, ready to fill in.

## Testing the window

`lathe --editor ... --frames N --feed steps.lines` runs the editor's real window for N frames and plays a script into it: steps such as `at 12 click 1300 100`, `at 16 type "Spark"`, `at 20 key Ctrl+S`, `at 22 wheel 640 400 -1`, `at 24 press 10 10 right`, `at 26 hold W`, `at 28 let W`, `at 29 turn 40 -8`, `at 30 grab "out.png"` and `at 31 probe`. `turn` moves the mouse that far across and down in its own steps, as when a playing game looks around, and leaves the pointer where it is; click in the Game view first, so the game has the mouse and the keys. `hold` keeps one key down, such as Alt, Ctrl, Shift or a letter, until `let` lets it go. They go into the editor's own event queue at that frame, never to the system, so the window opens behind the others and takes no keys from the desktop. While a feed runs, the real mouse and keyboard are ignored and a playing game steps one tick a frame, at the project's own tick rate. The window is 1600 by 900 unless `--size` says otherwise. `at 32 window 1` sends the steps after it to the first window opened beside the main one, `window 2` to the second, and `window 0` back to the main one. `grab` saves what the window drew, and one more picture for each extra window with its key at the end of the name; `probe` prints the pointer, the focused field, the status and every hovered, pressed or focused part with its box.