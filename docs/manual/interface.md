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

![An options menu over a small harbor game: a title, two sliders, a check and two buttons in a panel, with the day, the boats in port and the coins in the corners](../media/interface-menu.png)

## Widgets

| Call | Makes | Returns |
| --- | --- | --- |
| `panel ( key )` | A column on the style's panel tone, padded, with rounded corners | |
| `row ( key )`, `column ( key )` | A row or a column, children spaced by the style's gap | |
| `grid ( key, cell_width, cell_height )` | Cells of one size that wrap to the width | |
| `columns ( key, count, cell_height )` | A grid of `count` columns sharing its width; cells are square when `cell_height` is 0 | |
| `scroller ( key )` | A column that scrolls with the wheel and clips its children | |
| `list ( key, count, row_height, first, last )` | A list of any length ([Long lists](#long-lists)) | `true`, with the rows to add in `first` and `last` |
| `tiles ( key, count, across, cell_height, first, last )` | The same with cells side by side | |
| `menu ( key, open )` | A menu for the widget before it ([Menus](#menus)) | `true` while it is open |
| `tip ( words )`, `tip_panel ( )` | A tip beside the widget before it ([Tips](#tips)) | `true` while it shows |
| `drag ( group, value )`, `drop ( group, value )`, `dragged ( group, value )` | Dragging things ([Drag and drop](#drag-and-drop)) | |
| `marker ( key, entity, lift )` | A holder above something in the world ([Markers](#markers)) | `true` when it is in view |
| `prompt ( action )` | The key or button of an action ([Prompts](#prompts)) | `false` when it has none |
| `end ( )` | Closes the last container | |
| `space ( weight )` | Empty room that takes a share of what is left | |
| `label ( words )` | Text | |
| `rich ( words )` | Text with styles, pictures, keys and links ([Rich text](#rich-text)) | The name of the link that was clicked, or `nullptr` |
| `flow ( key )` | A holder that puts its children side by side and starts a new line when one does not fit, for tags, small buttons and pictures | |
| `button ( words )` | A button | `true` on the frame it is clicked |
| `check ( words, value )` | A box and its words; either one ticks it | `true` when `value` changed |
| `slider ( key, value, least, most )` | A slider | `true` when `value` changed |
| `field ( key, text, size )` | A one-line text field over the game's own `char` buffer | `true` when Enter or a click elsewhere commits it; the text is cut to `size` without splitting a letter |
| `picture ( path, width, height )` | A picture from the game's folder | |
| `progress ( key, amount )` | A bar filled from 0 to 1 | |
| `control ( action, pad, index )` | A button that shows a control of an action and, clicked, takes the next one pressed ([input.md](input.md#changing-the-controls)). `pad` picks the pad's; `index` counts them: 0 to 3 are left, right, up and down of a stick made of four keys | `true` while it waits for a press or an answer |
| `controls ( )` | A list of every action's controls, keys and pad side by side, with a button that resets them all; put it in a `scroller` when it may not fit | |
| `thumb_stick ( action, size )`, `thumb_button ( action, words, size )` | A round stick or button for a thumb that works an action, 160 and 88 wide unless told otherwise ([input.md](input.md#touch-pens-and-on-screen-controls)) | `true` while a finger or the mouse holds it |
| `controls_reset ( action )` | Brings back the game's own controls for one action, or for all without a name | |

`label`, `button` and `check` take an optional `index` and `key` after their words. A node's id is its key (its words when no key is given), its index and its parent's id, so two buttons with the same words in one row need different indexes, and a label whose words change every frame (a score) keeps no state anyway.

`add ( item, &result )` is the call all of these make: a `ui_item` (kind, key, index, words, value, least, most, width, height, and the text buffer for a field) in, a `ui_result` (`clicked`, `changed`, `hovered`, `pressed`, `focused`, `value`) out.

### Rich text

`rich` shows text with marks in square brackets. It breaks into lines at the width it has, with words of every size on one baseline:

```
screen.rich ( "Take [accent]three[/] [icon icons/herb.png] herbs to [link map_healer]the healer[/]. Hold [prompt use] to talk." );
```

| Mark | Does |
| --- | --- |
| `[name]words[/]` | Dresses the words with a class of the style sheet, or with a tone such as `accent` or `danger`. A class can bring its own font, size and color. Marks may sit inside each other, and `[/]` closes the last one |
| `[icon path]` | A picture from the game's folder, a little taller than the text |
| `[prompt action]` | The key or button of an action, as [`prompt`](#prompts) shows it |
| `[link name]words[/]` | Words the player can click or reach with the keys or a pad; `rich` returns the name on the frame of the click |
| `[[` | A plain `[` |

A mark that means nothing stays in the text, so a mistake is easy to see. Double every `[` in text that came from a player, or their name could hold a link. Class `rich` dresses the plain words, `link` the links with their hover and focus; without `link` a link is underlined in the accent tone. `align` with center or end places the lines across the width. A text whose first letter is Hebrew or Arabic runs from the right; a run of several words of the other direction inside it keeps the order of the main text, so put such a run in a line of its own. The lines follow the width of the frame before, as cells in a grid do.

In a [page](#pages) the kinds are `rich` and `flow`. Values put into rich text with `{ }` are always plain text, `{@use}` shows the key itself, and a link presses the input action it is named after; `[link screen help]` opens the screen `help`.

### Long lists

A `scroller` adds and lays out everything in it, which is right for a few dozen things. `list` holds as many rows as an `int32_t` can count and asks only for those in sight:

```
int32_t first = 0;
int32_t last = 0;

screen.list ( "scores", scores.count, 28.0f, first, last );

for ( int32_t i = first; i < last; i++ ) {

	screen.row ( "score", i );
	screen.label ( scores.names [ i ], 0, "name" );
	screen.end ( );
	screen.size ( 0.0f, 28.0f );

}

screen.end ( );
```

Give each row its number as its index, so it keeps its state while it scrolls, and make it exactly as high as the list was told. `tiles` does the same with cells side by side, for a bag of hundreds of things; they share the width. Both take the look of a `scroller` and scroll with the wheel, and with keys and the pad: moving to a widget that is out of sight scrolls it into sight, in every kind of scroller.

### Tips

`tip ( "Sells for half" )` right after a widget shows those words beside it once the pointer has rested on it for 0.4 seconds, or the focus when keys or a pad steer. It works after `end` as well, for a whole panel; where one tip lies inside another the inner one shows. `tip_panel` opens one that holds anything:

```
if ( screen.tip_panel ( ) ) {

	screen.label ( item.title );
	screen.style ( "title" );
	screen.label ( item.words, 0, "words" );
	screen.end ( );

}
```

A tip keeps inside the safe area and goes above the widget when there is no room below. The class `tip` dresses it.

### Menus

`menu` right after a widget gives it a menu of its own. It opens at the pointer on a right click, under a finger held for half a second, or below the widget when it has the focus and the player presses the `menu` action:

```
screen.button ( item.title, i );

if ( screen.menu ( ) ) {

	if ( screen.button ( "Use" ) )
		bag.use ( i );

	if ( screen.button ( "Drop" ) )
		bag.drop ( i );

	screen.end ( );

}
```

Like a tip it works after `end` for a whole panel, and where a widget with a menu lies in another one with a menu, the inner one opens. A click on a button inside closes it, and so do a click elsewhere, which does nothing else, and the `back` action; checks and sliders leave it open. While it is open, keys and the pad move inside it, and the focus goes back afterwards.

For a list of choices, open it yourself: `screen.menu ( "sizes", screen.button ( "Window size" ) )` drops it below the button, at least as wide as the button, or above when there is no room. One menu is open at a time. The class `menu` dresses the holder and `menu_item` its buttons. In a page a `menu` holds what the widget before it offers.

### Drag and drop

`drag` makes the widget before it something to pick up, and `drop` makes it a place to let go. The group is a word of your own, so that a sword cannot be dropped on a slot for potions, and the value is a number of your own, such as the slot it came from:

```
for ( int32_t i = 0; i < 20; i++ ) {

	int32_t from = -1;

	screen.panel ( "slot", i );
	screen.picture ( icon ( i ), 48.0f, 48.0f );
	screen.end ( );
	screen.drag ( "item", i );

	if ( screen.drop ( "item", from ) )
		swap ( from, i );

}

int32_t held = -1;

if ( screen.dragged ( "item", held ) ) {

	screen.picture ( icon ( held ), 48.0f, 48.0f );
	screen.end ( );

}
```

Dragging starts once the pointer has moved a few pixels with the button down, so a button can be clicked and dragged. `dragged` draws what is carried at the pointer, above everything else; without it only the place below the pointer is outlined. With keys or a pad, `confirm` picks up the focused thing, moving the focus carries it, `confirm` lets it go and `back` puts it back. A button that can be dragged is clicked by the same `confirm`. As with every widget, what follows from a drop reaches the game's rules through `press` or a command, not by writing to the world here.

### Markers

`marker` opens a holder whose bottom middle stays on an entity, so a name, a health bar or a quest mark follows it. `lift` is added to its place in meters. The holder says `false`, and needs no `end`, while the entity is out of view:

```
if ( screen.marker ( "name", who, { 0.0f, 2.2f, 0.0f }, false, index ) ) {

	screen.label ( title );
	screen.progress ( "health", health );
	screen.end ( );

}
```

With `edge` on, a marker for something out of view waits at the edge of the safe area in its direction, also for things behind the camera, and `outside` says so. It follows the drawn place between ticks, so it does not shake. Markers lie below the rest of the interface. Several ones of the same key need their own index.

`find ( entity, lift, spot )` and `find ( place, spot )` say where something is on the screen, whether it is in view and how far away, to fade or shrink a marker with the distance. They use the live camera, of 3D when there is one and else of 2D. For split screens, give the camera of the player. Walls do not hide a marker: ask a ray on the tick where that matters.

### Prompts

`prompt ( "use" )` shows the key or button that does something, for the device the player touched last: `E` on the keyboard, `X` on an Xbox pad, `Square` on a DualSense. It follows changed controls and switches the moment the player picks up the pad or moves the mouse. An action of several keys shows them all, a stick shows once. It adds nothing and says `false` while the player uses the touch screen, or for an action without a key.

`prompt_words ( "use" )` gives the same as words, for a sentence: `screen.say ( "hint.open", { screen.prompt_words ( "use" ) } )`. `device ( )` says which device it is.

The class `prompt` dresses the box around each key. To show pictures, name a folder in the style sheet with `prompts icons/prompts`. The interface looks there for `keys/e.png`, `keys/space.png`, `keys/mouse_left.png`, `xbox/south.png`, `playstation/south.png` or `nintendo/south.png`, and so on with the names of the [action file](input.md#the-action-file) in small letters, `_` for a space and `left_stick_move` for a whole stick; a sign such as `-` is `code_45`. Where there is no picture the words show.

## Pages

A page is a file that describes a part of the interface, so a menu or a heads-up display needs no code and can be changed while the game runs. Put an `interface_page` on an entity and give it the file: the game then shows it every frame, with the values of that entity, or of the one in `about`. `order` says which page lies on top, and `on` shows or hides it.

Code can show a page too, anywhere in what it builds. The call returns the name of the button that was clicked, or an empty text:

```
[[lathe::system ( frame )]]
void bag_screen ( const bag_open& open, lathe::ui screen ) {

	int32_t slot = 0;

	if ( lathe::event_key ( screen.page ( "hud/bag.page", open.owner, &slot ) ) == lathe::event_key ( "use" ) )
		screen.press ( "use_item" );

}
```

A page is a `.page` file with a list of widgets. Each has a `kind`, and those that hold others list them in `holds`:

```
{
	"page": [
		{
			"kind": "panel",
			"pinned": true,
			"at_y": 1,
			"move_x": 24,
			"move_y": -24,
			"width": 240,
			"holds": [
				{ "kind": "label", "words": "Health {health.now:0} of {health.most:0}" },
				{ "kind": "progress", "value": "health.now", "most": "health.most" },
				{ "kind": "label", "words": "Low!", "style": "alarm", "shown": "health.now < 20" },
				{ "kind": "button", "words": "Heal {@heal}", "press": "heal", "enabled": "potions.count > 0" }
			]
		}
	]
}
```

The kinds are `column`, `row`, `panel`, `grid`, `scroller`, `list`, `screen`, `marker` and `tip`, which hold others, and `label`, `button`, `check`, `slider`, `picture`, `progress`, `prompt`, `space`, `part` and `rich`; `flow` and `menu` hold others too. A page never writes to the world: a click presses an input action, so it works the same in a replay and in an online game.

### The Page view

Component > Logic > Interface page writes a page and gives it to the selected entity, and a double click on a page in Content opens it. The Page view (Window > Project > Page) then shows it: the page in the middle, laid out for a screen size of your choice, and beside it the list of its widgets and the fields of the selected one.

- **Add widget** puts a new widget into the selected holder, or after the selected widget. **Put in** puts a holder around it.
- Drag a widget into another holder or to another place in its own. A line shows where it will go. A pinned widget moves freely instead, away from its pin.
- Drag the small square at its corner to size it.
- **More screens** shows an upright phone and a tablet beside the chosen screen, and **Boxes** outlines every widget.
- A double click on a part opens its page. `page_part` writes a widget to a page of its own and places it here as a part.

The view draws with the game's own style sheet and string tables. Widgets that are hidden or switched off in the game are drawn all the same, so you can work on them. A value the open scene has is shown as it is; one it does not have shows in braces. Of several screens in a page it draws the one that holds the selection, and a tip shows while it or something in it is selected. The pointer does not use the widgets here: play the game or open the [Interface view](#the-interface-view) for that.

Every change is a step to undo. The actions are `page_create`, `page_add`, `page_set`, `page_place`, `page_move`, `page_copy`, `page_wrap`, `page_part`, `page_remove`, `page_given`, `page_read` and `page_edit`.

### Pages on surfaces in the world

An `interface_panel` beside the `interface_page` takes the page off the screen and puts it on a surface in the 3D world: a terminal, a keypad on a door, a shop sign, a menu that floats before the player. **Entity > World > Interface panel** (`panel_make file=terminal.page`) makes one.

| Field | Says |
| --- | --- |
| `size` | how wide and high it is in meters; the entity's scale counts too |
| `across`, `down` | how many pixels the page is laid out in. More make its words smaller and sharper |
| `curve` | how far it bends around whoever stands before it, in degrees. 0 is flat, 90 is a quarter of a ring, and less than 0 bends it away like an advertising pillar |
| `reach` | how far from the camera it can be clicked, in meters |
| `clicks` | whether it can be clicked at all |
| `lit` | on lets lamps and shadows fall on it like on paper; off lets it glow like a screen |

It faces along the entity's own Z axis, as an upright sprite does, and is not seen from behind. `size.x` stays its length along the bend, so a page keeps its shape when `curve` changes. Where the page draws nothing one looks through it; give its outermost widget a class with a fill for a solid screen.

The mouse works on it through the game's camera, also on a bent one and with a split screen. While the game holds the mouse for looking around, the middle of the view is the pointer: the left button or the `confirm` action of the [style sheet](#focus-keyboard-and-gamepad) presses what is there. The nearest panel gets the click, and a solid thing in between blocks it. The game's interface on the screen comes first. A button's `press` goes to the game's actions as from any page. Turn `clicks` off for a panel that should not react to the shots of a player.

The game's style sheet and string tables apply. Its `reference` size and safe area do not, because a panel has its own number of pixels. The 12 panels nearest to the camera are drawn anew each frame; those farther away stop. The scene view shows them too, without clicks. A panel shows one page: code that builds an interface with `lathe::ui` draws to the screen, and reaches a panel by the values the page shows.

A panel is drawn a frame after the page was, so it can lag one frame behind what a value says.

### Values in a page

Words take values in braces. `{health.now}` is the field `now` of the component `health`; a digit after a colon is the number of decimals. `value`, `least`, `most`, `repeat`, `shown` and `enabled` take a value without braces.

| Written | Gives |
| --- | --- |
| `health.now` | A field of a component of the entity, or of a resource |
| `bag.slots[2].count`, `bag.slots.count` | A place in a list, and how many places it has |
| `party.leader.health.now` | A field of the entity that another field holds |
| `item[bag.slots[$].item].name` | A field of a row of a data table, found by its id, its key or its number |
| `choice.volume` | A setting of the player, kept with `lathe::choices` ([scripting.md](scripting.md)). A check or a slider with this `value` also changes it |
| `$` | The number of this repeat, from 0 |
| `$title` | A value given to a part |
| `{@jump}` | In words only: the key or button of an action |
| `'red'`, `12`, `true` | Itself |

They can be put together with `+`, `-`, `*`, `/`, `>`, `<`, `>=`, `<=`, `==`, `!=`, `and`, `or`, `!` and parentheses. Each sign needs a space on both sides, except `!` in front of a value. Words that begin with `#` are looked up in the [string tables](#languages), and the braces in what they find are filled in the same way.

A component that the entity does not have makes the value missing: words leave it out, and `shown` and `enabled` count it as false. `shown` with only the name of a component asks whether the entity has it. The log says once when a value could not be read.

### Repeating

`repeat` puts a widget there several times: `4`, `bag.slots.count`, or `every enemy` for each entity that has the component `enemy`, whose values it then shows. For a `list` it is the number of rows, and only those in sight are built ([Long lists](#long-lists)). A widget is there at most 1024 times outside a `list`.

`about` changes whose values a widget and all it holds show, to an entity that a field holds.

### Reusable parts

A `part` places another page inside this one. `given` hands it values, which it reads with `$`:

```
{ "kind": "part", "file": "hud/slot.page", "repeat": "bag.slots.count", "given": "title=Slot {$}; count={bag.slots[$].count}" }
```

`given` at the top of a page holds the values it uses when nobody gives any, and those the designer shows. A change in the part shows in every page that places it. Parts can lie in each other 8 deep. The name of a click inside a named part is `part/button`.

### Different screens

`view` keeps a widget to `wide` screens or `tall` ones, such as a phone held upright. Sizes are reference units ([Scaling and the safe area](#scaling-and-the-safe-area)). `pinned` with `at_x` and `at_y` pins a widget to a point of its holder, `fill_x` and `fill_y` stretch it, and `bleed` lets it reach the edges of the screen.

A page keeps the state of the game out of the file on purpose. It names fields instead of holding small programs, so it can be checked, shown in the designer without a running game, and never changes what the game does. Whatever needs more than that belongs in a system that writes a field for the page to show.

## Layout

The interface fills the game's view inside its safe area. The top level is a column from the safe area's top left; children of a row or column are laid out one after another, and every node lands on whole pixels.

These change the item just added, or the container just closed with `end`:

| Call | Does |
| --- | --- |
| `size ( width, height )` | A fixed size; 0 keeps that side fitted to its content |
| `grow ( weight )` | Takes a share of the room left in its row or column |
| `align ( lathe::ui_align::CENTER )` | How a container lines up its children across its axis: `START`, `CENTER`, `END` or `STRETCH` |
| `gap ( amount )`, `padding ( amount )` | A container's spacing |
| `anchor ( lathe::ui_anchor::BOTTOM_RIGHT, dx, dy )` | Takes the item out of the flow and pins it to a corner, an edge's middle or the center of its parent (`TOP_LEFT`, `TOP`, `TOP_RIGHT`, `LEFT`, `CENTER`, `RIGHT`, `BOTTOM_LEFT`, `BOTTOM`, `BOTTOM_RIGHT`), moved by `dx` and `dy` (right and down are positive) |
| `anchor_at ( x, y, dx, dy )` | The same at any fraction of the parent: 0 is the left or top, 1 the right or bottom |
| `stretch ( across, down )` | Stretches an anchored item across its parent's width or height, `dx` and `dy` in from both sides |
| `bleed ( )` | Anchors to the whole screen instead of the parent, past the safe area: for backgrounds and full-screen fades |

A heads-up display is usually a handful of anchored containers at the top level:

```
screen.row ( "health" );
screen.anchor ( lathe::ui_anchor::TOP_LEFT, 16.0f, 16.0f );
screen.progress ( "bar", hp / max_hp );
screen.end ( );
screen.label ( "12 / 30", 0, "ammo" );
screen.anchor ( lathe::ui_anchor::BOTTOM_RIGHT, -16.0f, -16.0f );
```

## Scaling and the safe area

The style sheet's `screen`, `match`, `safe` and `insets` lines ([Styles](#styles)) set how the interface fits the screen:

| Setting | Means |
| --- | --- |
| `screen 1920 1080` | The screen size the interface is written for. Without it nothing scales, so sizes are pixels |
| `match 0.5` | 0 scales with the width, 1 with the height, and between them the two blend: the scale is (width / reference width) to the power 1 - match times (height / reference height) to the power match, so 0.5 keeps the area in proportion on any aspect ratio. 0.5 when left out |
| `safe 0.05` | A margin kept clear on every side, as a fraction of the screen, up to 0.5 (0.05 is the usual television safe area) |
| `insets 0 44 0 34` | Extra room kept clear on the left, top, right and bottom, in pixels: a phone's notch or rounded corners |

Every size, offset, gap and padding a game passes is in reference units and multiplied by the scale; the style's text size, control height, spacing and radius are scaled too. Each is rounded to whole pixels after scaling, so text is drawn at its true size and edges stay sharp instead of a finished picture being stretched.

### The player's text size

`screen.text_size ( 1.5 )` draws every text half as large again, for players who find it too small. It takes 0.5 to 3, counts from the next frame and stays until it is set again, so a game calls it once after reading its settings and again when the player moves the slider:

```cpp
if ( screen.slider ( "Text size", kept.text_size, 1.0f, 2.0f ) )
	screen.text_size ( kept.text_size );
```

Text sizes from style classes grow as well, and so do buttons and fields, also those whose class sets a height. Below 1 only the words get smaller. Gaps, padding, pinned places and sizes set with `size` stay, so leave room for longer lines: the Interface view shows any screen with larger text, and its check lists what no longer fits.

![The Interface view showing a market menu with its text at 150 percent; the picked line is 36 pixels tall instead of 24](../media/text-size.png)

### Color vision

`screen.color_vision ( lathe::ui_vision::GREEN_WEAK, 1.0f )` shifts the colors of the whole picture, world and interface, so that a player who confuses some colors can tell them apart. The kinds are `RED_WEAK`, `GREEN_WEAK` and `BLUE_WEAK`; `FULL` turns the filter off. The second number is the strength from 0 to 1, for a slider in the settings. The filter stays until it is set again.

It takes the difference such a player cannot see and moves it into colors they can. Black, white and grays stay as they are. With the filter off nothing is drawn differently and it costs nothing; with it on, the finished picture passes through one more full-screen pass.

![The Game view with red, orange and green posts as a player with weak green sees them, all close to the same yellow, and the color vision list in the bar](../media/color-vision.png)

The list in the Game view's bar shows the game with each filter, and as each player sees it without one. A game should still not tell things apart by color alone: add a shape, a mark or a word.

### Flashes and stripes

Play > Preview > Check for flashes plays the game on for ten seconds and looks at every frame for what can harm players with photosensitive epilepsy. `play_flashes ticks=1200` does the same from the console and for agents, for as many ticks as you ask. It lists each finding with its time:

| Finds | When |
| --- | --- |
| Flashes of light | More than three within a second, each a change of at least a tenth of full brightness, with the darker side below 80 percent |
| Flashes of red | More than three within a second to or from a saturated red, however dim |
| Stripes | Five or more even pairs of dark and light stripes, standing, lying or slanted, over a quarter of the screen |

Flashes count when they cover a quarter of any part of the screen a third as wide and a third as high, so a blinking lamp passes and an explosion that fills the view does not. Play the loudest moments of the game before you check: only what is on the screen is looked at. The check finds the usual causes and does not replace a certified test.

### Screen readers

On Windows a shipped game tells screen readers such as Narrator and NVDA what its interface shows, without any work in the game. Each widget is told with its words, its kind, its value and its place on the screen:

| Widget | Told as | The reader can |
| --- | --- | --- |
| `label` | Text | Read it |
| `button`, controls | Button | Press it and move the focus to it |
| `check` | Check box, on or off | Switch it |
| `slider` | Slider, 0 to 100 percent | Set it |
| `field` | Text field with what is typed | Write in it |
| `progress` | Progress bar in percent | Read it |
| `picture` | Picture with its key as the name | Read it |

When the focus moves with the keyboard or a gamepad, the reader follows and says the new widget. A widget switched off with `enabled` is told as not available. Rows, columns and grids that only arrange things are left out, panels and screens stay as groups. Give pictures and buttons that show only an icon a key that makes sense when read aloud.

The game writes this down only once a reader asks, so it costs nothing for everyone else. Text drawn with the canvas, and things in the world, are not told. On Linux screen readers are not reached yet.

## Styles

A style sheet is a text file in the game's folder, named by the project's `style` line. It sets the screen fit, the tones and sizes every widget uses, fonts, and classes that dress widgets, with a look for each state:

```
lathe style 1
screen 1920 1080
safe 0.05
font title "fonts/title.ttf"
tone accent 0.9 0.5 0.1
size text 18
size control 40

class button
	fill control
	outline border 1
	radius 6
	padding 12
	hover fill accent
	pressed fill 0.5 0.3 0.1
	focused outline accent 2
	disabled ink text_dim

class title
	font title
	text 32
	ink accent
```

| Line | Sets |
| --- | --- |
| `screen`, `match`, `safe`, `insets` | The screen fit ([Scaling and the safe area](#scaling-and-the-safe-area)) |
| `font name "path"` | A TrueType, OpenType or web font (`.ttf`, `.otf`, `.ttc`, `.woff`, `.woff2`) from the game's folder, up to 8 |
| `tone name color` | One of the shared tones: `background`, `panel`, `raised`, `border`, `text`, `text_dim`, `accent`, `accent_text`, `control`, `control_hover`, `control_press`, `accent_soft`, `warning`, `danger` |
| `size name number` | `text` (the text size), `control` (a control's height), `radius`, `space`, `space_small`, `space_large` |
| `prompts folder` | Pictures of keys and buttons ([Prompts](#prompts)) |
| `wrap`, `navigate`, `confirm`, `back`, `menu`, `push`, `repeat`, `step`, `blocks` | Focus and screens ([Focus, keyboard and gamepad](#focus-keyboard-and-gamepad), [Screens](#screens)) |
| `class name` | Starts a class; the lines after it belong to it |

A color is a tone's name or three or four numbers from 0 to 1 (red, green, blue and an alpha of 1 when left out). In a class:

| Line | Sets |
| --- | --- |
| `fill color`, `ink color`, `outline color width`, `accent color` | The background, the text, the frame (1 pixel when the width is left out) and the accent: a check's box when ticked, a slider's filled part and a progress bar |
| `hover`, `pressed`, `focused` or `disabled` before one of those | That color in that state |
| `radius`, `padding`, `text`, `width`, `height`, `gap` | Sizes, in reference units like everything else |
| `font name` | A font declared above |

A class named after a widget dresses every widget of that kind: `panel`, `row`, `column`, `grid`, `scroller`, `label`, `button`, `check` (the box), `slider`, `field`, `picture`, `progress`, `thumb_stick` with its `knob`, `thumb_button`, `tip`, `dragged`, `marker`, `prompt`, `rich`, `flow` and `menu`. `style ( "title" )` dresses the item just added with any class. A widget no class dresses keeps the default look.

Hover and press blend in over a few hundredths of a second, as in the editor; focused and disabled replace the colors outright. `enabled ( false )` disables every item added after it until `enabled ( true )`: they draw in their disabled look and take no clicks, and the frame ends with everything enabled again.

Reading refuses, with its line, a sheet of another version, an unknown setting, tone or class setting, a class or font named twice, a font used before it is declared, a state before something that is not a color, a color that is not one, and a number out of its range. Comments start with `#`.

The editor and a shipped game look at the sheet's file and its font files four times a second and read them again when one changes, so the interface restyles while the game runs. String tables are watched the same way, and the game goes on in the language it was speaking. A sheet that no longer reads leaves the last good one in place; the problem, with its line, is kept on the stage (`sheet_problem`). A shipped game whose sheet does not read refuses to start and says why.

## Focus, keyboard and gamepad

Buttons, checks, sliders, fields and controls take focus, so a whole interface works without a mouse:

| Input | Does |
| --- | --- |
| Arrow keys, or the `navigate` action | Moves focus to the nearest widget in that direction, preferring the ones in line with it. At an edge focus stops, or with `wrap on` goes round to the far end of the same row or column |
| Tab, Shift+Tab | The next or previous widget in the order the code adds them, wrapping the same way |
| Enter, or the `confirm` action | Clicks a focused button, ticks a check, starts editing a field |
| Left and right on a focused slider | Move it by `step` of its range instead of moving focus |
| The `menu` action | Opens the menu of the focused widget ([Menus](#menus)) |
| Escape, or the `back` action | Closes an open menu, else the top screen ([Screens](#screens)); `back ( )` reads true for that frame |

The first press only shows focus, on the widget last focused or else the first one, so a stray press never clicks anything. The focused widget is drawn in its class's `focused` look, or with an accent ring when no class gives one. While keys or the pad steer, the mouse is kept from the widgets; moving or clicking it hands over to the pointer and the focus hides until the next press. While a field is being edited, keys go to the field: Enter commits it and Escape leaves it.

The pad works through the game's action file. The style sheet names the actions, and these are the defaults:

```
navigate ui_move
confirm ui_confirm
back ui_back
menu ui_menu
push 0.5
repeat 0.4 0.12
step 0.1
wrap off
```

`navigate` is a stick action: the pad's stick, its d-pad as buttons, or keys. `push` is how far it must go to count, `repeat` the seconds before a held direction repeats and between repeats. These actions are read on the frame, apart from the tick's actions, so menus answer at the display's rate and replays are not changed by them. An action file for them:

```
action ui_move stick
action ui_confirm button
action ui_back button
action ui_menu button
bind ui_move buttons dpad_left dpad_right dpad_up dpad_down
bind ui_move stick left_x left_y dead 0.3 flip_y
bind ui_confirm pad south
bind ui_back pad east
bind ui_menu pad north
```

## Screens

Menus open over the game as a stack of screens:

```
if ( screen.button ( "Options" ) )
	screen.push ( "options" );

if ( screen.screen ( "options" ) ) {

	screen.panel ( "options panel" );
	screen.anchor ( lathe::ui_anchor::CENTER );

	if ( screen.button ( "Back" ) )
		screen.pop ( );

	screen.end ( );
	screen.end ( );

}
```

| Call | Does |
| --- | --- |
| `push ( name )` | Opens a screen on top of the stack, from the next frame |
| `pop ( )` | Closes the top screen; focus goes back to where it was under it |
| `screen ( name )` | When that screen is open, adds its container over the whole safe area and returns true; close it with `end ( )` |
| `top ( name )`, `depth ( )` | Whether that screen is on top, and how many are open |
| `back ( )` | Whether back was pressed this frame |

Only the top screen takes the pointer, keys and pad; what lies under it, other screens and the heads-up display, is drawn but inert, and focus moves only inside it. While any screen is open the action context named by `blocks` (`game` unless the style sheet says otherwise) is off, so the game's own buttons stop reaching the tick; closing the last screen turns it back on. A menu's buttons still press their actions, which reach the tick whatever context they are in.

## Languages

A game's text lives in string tables, one file per language in the folder the project's `strings` line names; `language` names the one it starts in, which is also where a key the current language lacks is looked up:

```
lathe project 1
...
strings "strings"
language "en"
```

`strings/fr.strings`:

```
lathe strings 1
language fr "Français"
string menu.resume "Reprendre"
string score "Score : {0}"
plural lives one "{0} vie" other "{0} vies"
```

| Line | Means |
| --- | --- |
| `language code "Name"` | The table's language, by its code (`fr`, `pt-BR`), and its name in that language; once per table |
| `string key "text"` | A text; `{0}` to `{9}` are filled with the arguments, `{0:number}` or `{0:date}` in the language's own [format](#numbers-and-dates), `{{` and `}}` are braces |
| `plural key form "text" ...` | A text that changes with a count: any of `zero`, `one`, `two`, `few`, `many` and `other`, which it needs |

Game code names text by key:

```
screen.label ( screen.say ( "score", points ), 0, "score" );
screen.label ( screen.plural ( "lives", lives ), 0, "lives" );

if ( screen.button ( screen.say ( "menu.resume" ), 0, "resume" ) )
	screen.press ( "resume" );
```

`say ( key, ... )` takes up to three arguments: whole numbers, fractions or words. `plural ( key, count, ... )` picks the form by the count, which is also `{0}`, with the language's own rule (`src/gui/languages/plurals` knows 43 languages): English and German say one for 1, French one for 0 and 1 and many for whole millions, Russian and Ukrainian one, few and many by the last digits, Polish, Czech and Slovak their own, Arabic all six, and Japanese, Chinese, Korean, Thai and Vietnamese never change. The text returned stays good until the frame ends. The controls list takes its words from `controls.keyboard`, `controls.controller`, `controls.reset`, `controls.press_key`, `controls.press_button`, `controls.unset`, `controls.taken` (`{0}` is the control, `{1}` the action), `controls.swap_question`, `controls.swap`, `controls.cancel`, `controls.way`, `controls.hold`, `controls.press`, the sides `controls.left`, `right`, `up`, `down`, `less` and `more`, and each action's name from `controls.` and the name, all in English when no table has them. A `control` on a screen of your own asks with `controls.swap_with`, where `{0}` is the other action. Give a widget whose words come from a table a key of its own, as above, so it keeps its id, and with it its focus and state, when the language changes.

A key the current language lacks falls back to the project's language, and one no table has says itself; both are listed once each in the stage's `languages.missing`. `language ( "fr" )` switches the language from game code and returns the one in use (`language ( )` only returns it), and the `game_language language=fr` action switches it from the editor, the console or MCP. Tables are read when the game starts; a table that does not read is left out and its problem, with its line, is kept in the stage's `strings_problem`. Shipping copies the tables to `strings` beside the game.

The [Languages view](editor.md#languages) edits every table side by side, and trades them with translators as PO, XLIFF and CSV files.

### Numbers and dates

`{0}` writes a number as it is. With a colon and a format, the number is written the way the language does (`src/gui/languages/customs`):

| In a text | English | German | Hindi |
| --- | --- | --- | --- |
| `{0:number}` | 1,234,567.5 | 1.234.567,5 | 12,34,567.5 |
| `{0:number.2}` | 1,234.50 | 1.234,50 | 1,234.50 |
| `{0:percent}`, given 0.5 | 50% | 50 % | 50% |
| `{0:date}` | 12/31/25 | 31.12.25 | 31/12/25 |
| `{0:date.long}` | December 31, 2025 | 31. Dezember 2025 | 31 दिसंबर 2025 |
| `{0:time}` | 3:04 PM | 15:04 | 3:04 pm |

`number` shows up to three decimals and leaves out zeros at the end; `number.2` always shows two, from 0 to 9. `percent` takes a share, so 0.5 is 50, and `percent.1` shows a decimal. A date or a time is a whole number of seconds since the start of 1970, in the time zone it should be shown in. Each language can use its own format for the same argument, so a translator can write `{0:date.long}` where the English text has `{0:date}`.

The formats of 64 languages come from the Unicode Common Locale Data Repository, version 46. A language that is not among them uses the English ones. Bengali, Marathi, Persian and Burmese numbers use their own digits.

### Sorting and capitals

Languages sort the same letters differently: Ä comes near A in German and after Z in Swedish. These calls follow the player's current language:

```cpp
if ( screen.order ( first.name, second.name ) > 0 )
	swap ( first, second );

screen.label ( screen.capitals ( screen.say ( "menu.play" ) ), 0, "play" );
```

| Call | Result |
| --- | --- |
| `order ( a, b )` | Below 0 when `a` comes first, above 0 when `b` does, 0 when they are the same text |
| `capitals ( words )` | The text in capitals |
| `small_letters ( words )` | The text in small letters |

Capitals can be longer than the text they came from: German `straße` becomes `STRASSE`. Turkish and Azerbaijani keep i and ı apart, Greek drops its accents in capitals and writes ς at the end of a word, and Lithuanian keeps the dot under an accent. The text returned stays good until the frame ends.

The order is the one of the Unicode Collation Algorithm, version 16, with the rules of 45 languages from the Unicode Common Locale Data Repository, version 46 (`src/stock/characters/collating`). A language without rules of its own uses the common order. Chinese characters, and those used in Japanese and Korean, sort by their number in Unicode, not by sound or strokes. Danish sorts small letters before capitals, and Thai counts spaces and punctuation, where the repository has it the other way.

### Files for one language

A picture with words in it or a spoken line can have its own file in each language. Put it in a folder named after the language, next to the string tables, under the same path it has in the game's folder:

| File | Used |
| --- | --- |
| `sounds/hello.wav` | In every language without a file of its own |
| `strings/fr/sounds/hello.wav` | In French |
| `strings/pt/art/sign.png` | In Portuguese, and in Brazilian Portuguese when `strings/pt-BR` has no `art/sign.png` |

Scenes and game code keep naming `sounds/hello.wav` and `art/sign.png`; the current language decides which file is read. When the language changes, pictures change with the next frame, and a sound that has another file starts again in the new language. Files that are the same in both languages are not read again. A new file in a language's folder is found the next time the language changes or the game starts.

Pictures drawn on sprites, the interface and flat lights, and sounds played as clips follow the language. Models and their materials, music and films do not. Shipping copies the folder of every language that has a string table.

### Test languages

Two languages are always there to try an interface with before anything is translated. They are made from the project's own language when they are picked, in the Interface view's language list, with `game_language` or with `language ( )` in game code, and are never written to a file.

| Language | Shows |
| --- | --- |
| `en-XA` | Every text accented, between brackets and longer: twice as long up to ten letters, two fifths longer above. A text without brackets is not in a table, a missing bracket means the text is cut off, and a missing accent means the font lacks the letter |
| `ar-XB` | Every text from right to left, as Arabic and Hebrew are read |

The arguments `{0}` to `{9}` keep working in both.

![The same menu six times: in English, German, Japanese and Arabic, then in the accented and the right to left test language. German writes the amount and the date its own way, and the lines Japanese and Arabic do not have yet stay in English](../media/interface-languages.png)

### Text of every script

Lathe knows every character of Unicode 16 (`src/stock/characters`), and its text follows the standard's rules:

| Rule | What it does |
| --- | --- |
| Whole characters | The caret in a field steps over a letter with its accents, a flag or a joined emoji at once |
| Line breaks | Wrapped text breaks where its script allows it: between Chinese characters, after a hyphen, never before closing punctuation or at a no-break space |
| Direction | Hebrew and Arabic run right to left, with the numbers and Latin words inside them running left to right. A line that starts in one of them begins at the right edge, and brackets turn round |
| Joined letters | Arabic letters take the shape their neighbors ask for, pairs such as lam and alef become the one shape the font has for them, and vowel marks sit where the font puts them |
| Reordered letters | In the scripts of India and Southeast Asia, from Devanagari and Tamil to Thai, Khmer and Burmese, consonants join into one shape and vowel signs move to the side they are drawn on. The caret treats such a syllable as one |
| Missing characters | A character the font lacks is drawn from another that has it. In a game that is the first such font of its [style sheet](#styles), so it looks the same on every machine; in the editor it is a font installed on yours. The project's [checks](importing.md#checks) list the characters none of them has |
| Accents and case | The editor's searches find a letter in any case, and an accent whether it was typed as one character or two |

In a field a click places the caret, dragging selects and a double click selects a word, in either direction. A value longer than its field slides to keep the caret in sight. The code editor follows the same rules in lines with such text, and keeps plain lines on its grid.

These rules follow Unicode 16, and are checked against the test cases published with it.

## The Interface view

![The Interface view: a game's options menu laid out for its 1280 by 720 window, its Resume button picked, with the list of widgets and the button's box, class, colors and state beside it](../media/interface-view.png)

The Interface view (Window > Art > Interface) lays the game's interface out for a screen size and scales the picture to fit the view. It draws the running game while one plays, and otherwise the open scene.

| Control | Does |
| --- | --- |
| Screen size | The size the interface is laid out for: the project's window, or one of eight sizes from 1280 x 720 to 3840 x 2160, wide, tablet and phone screens among them |
| Language | The language the game speaks, when it has string tables |
| Text | The text size a player might set, from 75 to 200 percent |
| Pick | On, a click outlines a widget and shows its facts. Off, the mouse, and after a click the keyboard, use the game's widgets as in the Game view |
| Boxes | Outlines every widget |
| Safe area | Shades what lies outside the safe area |

The list beside the picture holds the widgets of the last frame, each inside its container. Pointing at a row tints the widget, a click picks it, and the arrow folds a container. Below are the picked widget's path, class, place and size in screen pixels, padding and gap, fill, text size and color, and state. A path is the keys from the outermost container in, `options/Resume`, with `#2` after a key that was given index 2. A sheet or string table that does not read shows its problem in the bar.

Open screens, the language and the text size are shared with the Game view, so a menu opened in one is open in the other.

| Action | Does |
| --- | --- |
| `interface_screen size=project\|1280x720\|1920x1080\|...` | Sets the screen size |
| `interface_show what=safe\|boxes\|pick [shown=on\|off]` | Sets one of the three switches; switches it over without `shown` |
| `game_text_size times=1.5` | Sets the text size, from 0.5 to 3; nothing is saved |
| `interface_pick path=options/Resume` | Picks a widget and returns its box, spacing, text size and state; an empty path picks nothing |
| `interface_tree` | Lists every widget with its path, place, size and state |
| `interface_audit` | Lists text that is cut short, widgets that overlap or spill out of their container, and parts off the screen |

The last three work without the view, on the interface as the game last drew it, for instance after `play_picture`.

These use the interface of the playing game as a player would, for scripts and assistants. Each step is one frame and one tick, also while the game is paused, and each answers why when it could not be done. A name is a widget's path, the end of it, or the words it shows. [Tests](scripting.md#tests-of-menus) have the same calls.

| Action | Does |
| --- | --- |
| `interface_find [name=Resume] [kind=button]` | Draws a frame and returns the widgets that match, with their paths, words, values and states |
| `interface_press name=Resume [kind=button]` | Scrolls to a widget and clicks it |
| `interface_slide name=volume share=0.25` | Moves a slider, from 0 to 1 |
| `interface_write name=name [words="Ada"]` | Replaces what a field holds and presses Enter |
| `interface_drag name=sword [onto="slot 3"] [x=40] [y=0]` | Drags a widget onto another or by a distance |
| `interface_steer way=up\|down\|left\|right\|confirm\|back` | Moves the focus, confirms or goes back as a pad does |

## Clicks become input

`press ( action )` presses an action from the game's action file ([input.md](input.md#the-action-file)) for the next tick, as if its key went down and came up again. Tick systems read it in the `input` resource like any other button, replays record it, and the frame never writes the world. An action pressed twice in one frame is pressed once. A game without an action file has no actions to press.

## Where it is drawn

The interface is drawn over the game after its draw systems, at the size of the game's view: in the editor's Game view, in a shipped game's window (resizing the window resizes the interface), and in pictures taken with `play_picture`. Text uses the game's font unless a class names another. The pointer is the mouse over the game; in the editor it reaches the game's interface while it is over the Game view, and typing reaches a focused field while the game has the keyboard. The default style is dark, with 16 pixel text and 32 pixel controls.

## The engine side

`gui::stage` (`src/gui/game/stage`) is a game's interface between frames: the node context, the style and its scaled copy, the fit and safe area, the style sheet with its fonts, the pointer and keys, and the queue of pressed actions. String tables are read by `gui::strings_read` (`src/gui/languages/strings`), plural forms come from `gui::plurals_form` (`src/gui/languages/plurals`), and `play::interface_strings_load` loads a game's tables onto its stage; the editor's own text can use the same tables later. Focus moves with `gui::focus_step` and `focus_order` (`src/gui/game/focus`) over the widgets laid out the frame before, and `play::interface_steer` reads the pad's actions on the frame side into the stage. Anchors, column grids and skins (`src/gui/skins`, a class's looks per state) are part of the shared interface system, so editor views can use them too; the editor's own dark and light themes do not use skins. `gui::sheet_read` (`src/gui/game/sheet`) reads a sheet, and `play::interface_style_load` and `interface_style_poll` (`src/play/interface`) load it with its fonts and read it again when it changes. `play::play_draw` begins it before the frame phase, ends and paints it after the draw phase, and `play::play_tick` turns its queue into one-tick holds on the actions. `code::module_output` carries the stage to the SDK calls `ui_add`, `ui_set` and `ui_press`.