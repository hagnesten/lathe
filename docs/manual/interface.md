# Game interface

A game builds its menus and heads-up display with the same interface system the editor is drawn with (`src/gui`): the same nodes, layout, widgets and paint. Game code builds the interface again every frame, keyed by text, so a widget keeps its state while the words around it change.

## Building an interface

A system in the `frame` or `draw` phase takes a `lathe::ui` and calls it in order. Containers are opened and closed with `end`:

```
[[lathe::system ( frame )]]
void pause_menu ( const score& points, lathe::ui screen ) {

	screen.panel ( "pause" );
	screen.label ( "Paused" );

	if ( screen.button ( "Resume" ) )
		screen.press ( "resume" );

	if ( screen.button ( "Quit" ) )
		screen.press ( "quit" );

	screen.end ( );
	screen.size ( 240.0f, 0.0f );

}
```

The generator refuses `lathe::ui` in a tick phase. The interface reads the world like any frame system; it never writes tick state. A click becomes input for the tick (see [Clicks become input](#clicks-become-input)), and a frame system may keep its own frame state (`[[lathe::resource ( frame )]]`), such as which page of a menu is open.

## Widgets

| Call | Makes | Returns |
| --- | --- | --- |
| `panel ( key )` | A column on the style's panel tone, padded, with rounded corners | |
| `row ( key )`, `column ( key )` | A row or a column, children spaced by the style's gap | |
| `grid ( key, cell_width, cell_height )` | Cells of one size that wrap to the width | |
| `scroller ( key )` | A column that scrolls with the wheel and clips its children | |
| `end ( )` | Closes the last container | |
| `space ( weight )` | Empty room that takes a share of what is left | |
| `label ( words )` | Text | |
| `button ( words )` | A button | `true` on the frame it is clicked |
| `check ( words, value )` | A box and its words; either one ticks it | `true` when `value` changed |
| `slider ( key, value, least, most )` | A slider | `true` when `value` changed |
| `field ( key, text, size )` | A one-line text field over the game's own `char` buffer | `true` when Enter or a click elsewhere commits it; the text is cut to `size` without splitting a letter |
| `picture ( path, width, height )` | A picture from the game's folder | |
| `progress ( key, amount )` | A bar filled from 0 to 1 | |

`label`, `button` and `check` take an optional `index` and `key` after their words. A node's id is its key (its words when no key is given), its index and its parent's id, so two buttons with the same words in one row need different indexes, and a label whose words change every frame (a score) keeps no state anyway.

`add ( item, &result )` is the call all of these make: a `ui_item` (kind, key, index, words, value, least, most, width, height, and the text buffer for a field) in, a `ui_result` (`clicked`, `changed`, `hovered`, `pressed`, `focused`, `value`) out.

## Layout

The interface fills the game's view. The root is a column from the top left; children of a row or column are laid out one after another, and every node lands on whole pixels.

These change the item just added, or the container just closed with `end`:

| Call | Does |
| --- | --- |
| `size ( width, height )` | A fixed size; 0 keeps that side fitted to its content |
| `grow ( weight )` | Takes a share of the room left in its row or column |
| `align ( lathe::ui_align::CENTER )` | How a container lines up its children across its axis: `START`, `CENTER`, `END` or `STRETCH` |
| `gap ( amount )`, `padding ( amount )` | A container's spacing |

## Clicks become input

`press ( action )` presses an action from the game's action file ([input.md](input.md#the-action-file)) for the next tick, as if its key went down and came up again. Tick systems read it in the `input` resource like any other button, replays record it, and the frame never writes the world. An action pressed twice in one frame is pressed once. A game without an action file has no actions to press.

## Where it is drawn

The interface is drawn over the game after its draw systems, at the size of the game's view: in the editor's Game view, in a shipped game's window (resizing the window resizes the interface), and in pictures taken with `play_picture`. Text uses the game's font. The pointer is the mouse over the game; in the editor it reaches the game's interface while it is over the Game view, and typing reaches a focused field while the game has the keyboard. The default style is dark, with 16 pixel text and 32 pixel controls.

## The engine side

`gui::stage` (`src/gui/game/stage`) is a game's interface between frames: the node context, the style, the pointer and keys, and the queue of pressed actions. `play::play_draw` begins it before the frame phase, ends and paints it after the draw phase, and `play::play_tick` turns its queue into one-tick holds on the actions. `code::module_output` carries the stage to the SDK calls `ui_add`, `ui_set` and `ui_press`.