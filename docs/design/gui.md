# The interface system

`src/gui` is one interface system for games and for the editor. The editor is its first and hardest user, so every part is proven by daily use before games get it.

## Shape

- A retained tree of nodes holds everything that lasts longer than a frame: layout results, scroll positions, focus, hover, running transitions, text-editing state.
- Code talks to it in an immediate style. Each frame the code says what should exist (`gui::button ( "Play" )`), nodes are matched to last frame's by id, and the call returns what happened (`pressed`, `hovered`, `changed`). Tool code stays short and can never show stale data.
- Games can also load interface documents: a tree of nodes with styles and bindings, written by the designer and stored in the lines format. Documents build the same nodes and go through the same layout, style, input and paint.

## Frame

| Step | Does |
| --- | --- |
| Input | Pointer, keys, text, gamepad and IME events are turned into hover, capture, focus moves and edits |
| Build | Immediate calls and documents produce this frame's nodes; ids match them to last frame's |
| Style | Each node's look is resolved from the theme, its class, its state, and any running transition |
| Layout | Measure from the leaves up, arrange from the root down. Only subtrees marked dirty are redone. |
| Paint | Nodes emit canvas commands in tree order (see [graphics.md](graphics.md)) |

## Ids

A node's id is a hash of its parent's id and a key: a label, a pointer-sized value or a loop index the caller pushes. Ids are stable across frames as long as the code's shape is, which is what keeps focus, scroll and animation attached to the right thing.

## Layout

| Model | For |
| --- | --- |
| Row and column | Main axis and cross axis, gap, padding, grow and shrink weights, alignment, wrap |
| Grid | Fixed, fractional and content-sized tracks, spans |
| Anchors | Edges and centers pinned to the parent with offsets, for HUDs and overlays |
| Scroll | A viewport over larger content with smooth wheel scrolling and scroll bars |
| Virtual list | Only the visible rows of a long list exist as nodes |

Sizes are in pixels after scaling by the window's scale factor. Everything sits on a 4 px grid by default: spacing and sizes come from a short list of tokens, so even spacing is the path of least effort. Final positions are rounded to whole pixels; text baselines line up across a row.

## Style

A theme is a table of tokens (colors, radii, spacing, type sizes) plus rules per node class and state (normal, hovered, pressed, focused, disabled, selected). Dark and light themes ship with the engine; games define their own. A transition names a property, a duration and an easing; values in motion end exactly on their target and on whole pixels, never jiggling.

## Widgets

Label, rich text, image, icon, button, toggle, checkbox, radio, slider, number field with drag-to-change, text field (caret, selection, clipboard, undo, IME), multi-line text, drop-down, combo with search, color field with a picker, vector and curve fields, tabs, tree, table with sortable and resizable columns, list, menu and menu bar, tool bar, tooltip, splitter, scroll area, progress bar, property grid built from reflection, node graph canvas, timeline strip. Each widget is built from the layers below and is replaceable.

Popups such as menus, drop-downs and tooltips are layers inside the window. The interface never opens another system window and never uses a system dialog; file choosing is a view.

## Input

- Pointer: hover, press, capture while dragging, double-click, wheel, drag and drop between nodes and from the system.
- Keyboard: a focus ring, Tab order from layout order, arrow-key moves inside groups, shortcuts routed from the focused node outward.
- Gamepad: directional focus moves by geometry, accept and back.
- Touch: the same pointer path, with larger hit areas chosen by the theme.

## World interface

A tree can be drawn into a texture and placed on a surface in the scene, with pointer rays mapped back to it.

## Checks that run by themselves

Every text node knows whether its text was cut, wrapped when it should not have been, or sits off the pixel grid; every row knows whether its children share a baseline and even gaps. `lathe --audit` draws every registered view at 1920 and 1100 wide in both themes on the reference backend and lists every node that fails a check, so the spacing audit is a test and not an eyeball job.

## Folders

| Folder | Holds |
| --- | --- |
| `src/gui/nodes` | The tree, ids, per-frame matching |
| `src/gui/layout` | The layout models |
| `src/gui/style` | Themes, tokens, states, transitions |
| `src/gui/input` | Pointer, focus, keyboard, gamepad, text editing |
| `src/gui/paint` | Canvas output |
| `src/gui/widgets/<name>` | One folder per widget |
| `src/gui/documents` | Interface documents and bindings |
| `src/gui/audit` | The checks above |
