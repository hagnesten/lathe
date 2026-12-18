# The interface system

`src/gui` is one interface system for the editor and for games. The design is in [design/gui.md](../design/gui.md); this page covers what exists.

## A frame

```
gui::context ui;
gui::theme look = gui::style_dark ( );

gui::nodes_begin ( ui, look, &font, width, height, pointer );

int32_t side = gui::panel ( ui, "side", gui::tone::PANEL, 8.0f, 8.0f );

gui::size ( ui, side, 240.0f, 0.0f );
gui::label ( ui, "Scene" );

if ( gui::button ( ui, "Play" ) )
	start_playing ( );

gui::end ( ui );
gui::nodes_end ( ui );
gui::paint_all ( ui, canvas );
```

Code says each frame what should exist; calls return what happened. Behind the calls is a tree of nodes, kept from frame to frame and matched by id, so hover, press, focus and scroll stay with the right thing. A focused node that is not made in a frame gives up the focus.

## Ids

A node's id comes from its parent's id, a key (a label or any text) and an index. The same key under the same parent is the same node in every frame, whatever order the code builds things in; the same key with another index, or under another parent, is another node.

## Layout

| Call | Does |
| --- | --- |
| `row ( ui, key, gap, padding )`, `column ( ... )` | A box that lays its children out across or down, with a gap between them and padding inside; `end ( ui )` closes it |
| `panel ( ui, key, tone, gap, padding )` | A column with a fill and the theme's corner radius |
| `size ( ui, node, width, height )` | A fixed width or height; 0 keeps the size of the content |
| `grow ( ui, node, weight )`, `space ( ui, key, weight )` | Takes a share of the free room, by weight |
| `align ( ui, node, how )` | Start, center, end, or stretch across (the default; a fixed size is kept) |
| `selectable ( ui, words, selected )` | A row that highlights when hovered and, when selected, is tinted with the see-through accent with a 2 px accent mark at its left; returns true when clicked |
| `tree_row ( ui, words, glyph, depth, fold, selected )` | A selectable row of a tree, 22 pixels tall: indented 14 pixels a level, then a fold arrow (`TREE_LEAF` for none, `TREE_CLOSED` or `TREE_OPEN`), the icon and the words; the highlight spans the whole row. Returns `TREE_PICKED` when clicked, or `TREE_FOLDED` on a press of the arrow, which does not pick the row. The editor's hierarchy and the content view's folders are trees |
| `viewport ( ui, key, draw, given )` | A growing box whose contents are drawn by `draw ( given, canvas, x, y, width, height )` at paint time, clipped to the box; the editor's game view is one. A viewport whose node is marked focused gets a frame in the accent tone, as the game view does while it holds the keys |
| `scroller ( ui, key, gap, padding )` | A column that grows into the room it is given and scrolls when its children are taller: they keep their whole sizes, are moved up by the scroll, and are clipped to it, for drawing and for the pointer, so a child out of sight cannot be hovered or clicked. A wheel notch over it scrolls 48 pixels, the first scroller under the pointer taking the wheel; the scroll stops at both ends and a thin bar shows where it is, the children kept 6 pixels clear of it. `end ( ui )` closes it |
| `slider ( ui, key, value, least, most, out )` | A track with a thumb, a control's height tall and 160 px wide unless sized. A press on it takes the pointer: while held, the thumb follows it, clamped to the ends, and the call returns true with the new value in `out` whenever it changes. A press that starts elsewhere does not grab it. The editor's timeline is one |
| `tab ( ui, key, words, shown, marked )` | A tab, a control's height tall: the shown one is filled in the panel tone, so it joins the panel below it, and carries a line of the accent along its top when `marked`; the others are dim until hovered. Clicks like a button. Tabs give way when their row is too narrow, the widest first, until they fit, and their words are cut to match. The editor's view groups are headed by tabs |
| `grip ( ui, key, across )` | A gap the theme's small spacing wide (across) or tall, which shows a line when hovered and the accent while held. A press on it holds it until the button comes up, wherever the pointer goes, and the call returns true while it is held; the editor sizes its view groups with them |
| `overlay ( ui, key, x, y, width, height, tone )` | A box placed at a point on the screen, outside the flow: it takes no room from its neighbors and is drawn over whatever came before it. A size of 0 keeps the size of its content. `end ( ui )` closes it |
| `grid ( ui, key, cell_width, cell_height, gap )` | A box that lays its children out in cells of one size, left to right, wrapping onto as many rows as they need; it is as many columns wide as fit the width it had last frame, and as tall as its rows. `end ( ui )` closes it |
| `icon ( ui, key, glyph, size, tone )` | A square holding an icon in one tone. With an icon face set in `ui.icons` (the editor gives it Segoe Fluent Icons) each glyph is that face's letter, `icon_code` naming which: folder, file, scene, code, picture, sound, game, list, replay, play, pause, stop, step, ship, add, undo, redo, remove, search, hierarchy, inspector, console, content, keys, camera, box, circle, down, right, close, record, settings, entity, check, warning, save and zoom. Without one, the first nine and the box and circle are drawn with shapes and the rest are left out. The logo glyph is always drawn with shapes: Lathe's mark, a tile in the accent with an L and a dot in the accent's text tone |
| `with_icon ( ui, node, glyph, tone )`, `icon_only ( ui, node )`, `flat ( ui, node )` | Puts an icon, 16 pixels, before a button's, tab's, row's, label's or field's words, in `tone` or the words' own; `icon_only` shows the icon alone while the node keeps its words for tips and tests; `flat` leaves a button unfilled until hovered, as the editor's tools are |
| `picture ( ui, key, path, size, tone )` | A square showing a picture file through the canvas's picture cache ([graphics.md](graphics.md#canvas)), fitted and centered; the picture icon when the file does not read |
| `tile ( ui, key, words, glyph, selected, index, shown )` | A cell with an icon above its name, or the picture at `shown` when given, lit when hovered and filled with the accent when selected. A click returns `TILE_PICKED`; the second press of a double click returns `TILE_OPENED`. In a grid a long name breaks onto a second line after a dot, dash, underscore or space, and the rest is cut in the middle to fit |
| `choice ( ui, key, shown, options, picked )` | A control showing a value with a mark to open it. A press opens its list of options below it, or above it when there is no room below; picking one closes the list and the call returns true the next frame with the option's place in `picked`. A press elsewhere or Escape closes the list |
| `tip ( ui, node, words )` | Words shown under a node after the pointer has rested on it for 0.6 seconds, broken into lines of at most 380 pixels at spaces and kept inside the window; a press, a move to another node or an open list hides it |
| `floating ( ui )` | Draws the open choice's list and the tip; called last, at the root, so they lie over everything |
| `blocking ( ui, node )` | Makes an overlay hold the pointer: it gets a border, and while the pointer is over where it was last frame, nothing outside it is hovered, so nothing under it can be pressed |
| `keys_field ( ui, key, shown, out )` | A field showing keys that, once clicked, shows "Press keys" in the accent and waits for the next keys pressed, `ui.keys.chord`, written as `Ctrl+`, `Shift+` and `Alt+` and the key; it returns true with them in `out`, and Escape or a press elsewhere stops it waiting. It holds the focus while it waits, so the editor runs no shortcuts |
| `menu_title ( ui, key, words, open )`, `menu_item ( ui, key, words, keys, enabled )` | A menu's title, filled while open, which returns true on the press itself; and a menu entry with its shortcut at the right, filled under the pointer, dim and dead when not enabled, which clicks like a button |
| `check ( ui, key, value )` | A box 18 pixels square, filled with the accent and a check mark when `value` is true; returns true when clicked |
| `swatch ( ui, key, color, size )` | A square of one color with a border |
| `number ( ui, key, shown, value, step, out )` | A field for a number. A press and a move of 3 pixels or more drags it: `out` is the value at the press plus `step` for each pixel moved, and the call returns `NUMBER_DRAGGING` while held and `NUMBER_DONE` on release. A press without a move edits `shown` as text, as `text_field` does; Enter or a click elsewhere returns `NUMBER_DONE` with the number read, or `NUMBER_WRONG` when it is not one |
| `text_field ( ui, key, shown, out )` | A field showing a value. A click focuses it with the value and the caret at the end; typing, Backspace, Delete, Left, Right, Home and End edit at the caret, a whole UTF-8 character at a time. Enter, or a click elsewhere, commits: it returns true with the text in `out`. Escape lets go without committing. Only one field holds focus. `field_hint ( ui, node, words )` gives it a hint drawn in the dim tone while it is empty and not focused |

When children need more room than there is, the growing ones give it back by weight, and text is clipped to its own box, so nothing spills over a neighbor. A line of text wider than its box is cut at the last letter that fits and ends in three dots (`paint_fit`), unless it is a field being edited; `keep_end ( ui, node )` cuts it at the front instead, for paths whose end matters, `keep_start ( ui, node )` says the end may be cut, for names that give way to other controls, and a node's `cut_middle` keeps both ends, for file names. A node with a `shrink` weight, as tabs have, gives up room when its row has none to spare and nothing grows. An empty field is as wide as its hint. A node's `inset` adds padding on the left and right only, for bars whose height is fixed.

Measuring goes from the leaves up and arranging from the root down. Text is measured with the font it will be drawn in. Free room is shared by weight with the remainder given to the last grower, so nothing is lost, and every position and size is rounded to whole pixels.

## The audit

`audit_run ( ui, notes )` (`src/gui/audit`) walks a laid-out tree and names what looks wrong: text wider than its box, so it is cut (unless the node was made to cut at the front, the middle or, with `keep_start`, the end, or shrinks as tabs do); two boxes of one parent that overlap; a box that spills out of its parent, unless the parent scrolls or wraps; a box partly off the screen; and a control (field, button, row, tab, menu entry or choice) squashed below three quarters of the theme's control height. `audit_write` writes a note as one line with the words nearest the node, its box and, for cut text, how much text there is for how much room. `lathe --editor --shot ... --audit` prints the notes for the frame it draws, and `shell_audits_clean` keeps the editor's own layouts free of them at 1920 by 1080 and 1100 by 700.

## Themes

A theme is a table of tones (background, panel, raised, border, text, dim text, accent, accent text, control at rest, hovered and pressed, a see-through accent for marks over other things, an amber for warnings and a red for closing) and sizes (a 4 px corner radius, 4, 8 and 16 px spacing, 13 px text, 24 px controls). `style_dark` and `style_light` are built in: the dark one in deep blue-tinted grays, the light one with white panels on a pale background, both with one blue accent.

## Input

The interface reads a `pointer_state` (position, whether the main button is down, whether the pointer is inside, whether the right or middle button is held for panning, the wheel's notches since the last frame, whether this press is the second of a double click, which the editor's window sets for presses within 450 ms and 4 pixels of the one before, whether the right button is down, whether Alt and Shift are held, the letters A to Z held as bits in `letters` (left empty while a field has the keyboard), and the time in seconds, which tips and flying wait on) given each frame, and a `keyboard_state` in `ui.keys` (the text typed since the last frame, the editing keys pressed, and the last key pressed with the Ctrl, Shift and Alt held, as `chord`); it never reads the system itself, so tests drive it by passing values. A node is hovered when the pointer is inside where it was last frame. A button presses when the pointer goes down over it and clicks once, when the pointer comes up over it after that; a press that started elsewhere, or a release away from it, does not click.

## Painting

`paint_all ( ui, canvas )` draws the tree in order through the canvas ([graphics.md](graphics.md)): fills as rounded rectangles, buttons in their control tone for their state with centered text, labels at the start of their box, centered down it.

States change color smoothly. `nodes_end` keeps, for every node that is hovered or pressed or still fading, how far it has come: toward hovered over 0.12 seconds and toward pressed over 0.06, by the pointer's time since the last frame (`nodes_glow`); `paint_shade` blends the rest, hover and press tones by those amounts along a smooth step. When the time is 0 or goes backward, as in tests and shots, every amount snaps to its end, so pictures do not depend on timing. A node may name its own hover tone and ink (`hover_fill`, `hover_ink`, as the window's Close does with red and white), draw with square corners (`square`), and size its icon (`icon_size`). A scroller whose box is sized by what it holds sets `bar_room` to leave room for its bar, as the menus do when they scroll.

## Tests

`gui_lays_out_rows_and_columns`, `gui_buttons_click_once`, `gui_ids_follow_keys`, `gui_paints_on_the_reference`, `gui_fields_edit_and_commit`, `gui_fields_show_a_hint_while_empty`, `gui_sliders_follow_the_pointer`, `gui_scrollers_scroll_and_clip`, `gui_viewports_draw_inside_their_box`, `gui_long_words_end_in_dots`, `gui_tabs_grips_and_overlays`, `gui_blocking_overlays_hold_the_pointer`, `gui_tabs_shrink_to_fit`, `gui_grids_wrap_tiles`, `gui_pictures_show_in_tiles`, `gui_audit_finds_trouble`, `gui_tips_and_choices`.