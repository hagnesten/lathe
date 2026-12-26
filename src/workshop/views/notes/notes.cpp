#include "workshop/views/notes/notes.h"
#include "workshop/hiding/hiding.h"
#include "workshop/naming/naming.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "play/drawing/drawing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_notes ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	int32_t box = gui::panel ( ui, "notes", gui::tone::PANEL, made.look.space_small, made.look.space );
	stock::list < scene_remark > notes;
	stock::text typed;
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.doc || !in ) {

		gui::label ( ui, "No scene is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	noting_gather ( *in, notes );

	int32_t bar = gui::row ( ui, "notes bar", made.look.space_small );
	int32_t search = ui.nodes.count ( );

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( gui::field_kept ( gui::text_field ( ui, "notes search", made.notes_search.get ( ), typed ) ) )
		made.notes_search = typed;

	gui::field_hint ( ui, search, "Search notes" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );

	if ( shell_icon_tool ( made, "Write a note on the selected entity", "note_write", gui::glyph::ADD, gui::tone::NONE, made.selected && !made.play.playing ) )
		wanted = stock::text ( "note_write" );

	if ( shell_icon_tool ( made, made.handles.notes ? "Hide the notes in the scene view" : "Show the notes in the scene view", "note_show", made.handles.notes ? gui::glyph::EYE : gui::glyph::HIDDEN, gui::tone::NONE ) )
		wanted = stock::text ( made.handles.notes ? "note_show shown=off" : "note_show shown=on" );

	gui::end ( ui );

	views_notes_filter ( made, notes );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : made.notes_search;
	int32_t list = gui::scroller ( ui, "note rows", 0.0f );
	int32_t shown = 0;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < notes.count ( ); i++ ) {

		if ( !noting_wanted ( notes [ i ], made.notes_which, made.notes_author ) )
			continue;

		if ( !filter.empty ( ) && !stock::contains_folded ( notes [ i ].author.get ( ), filter.get ( ) ) && !stock::contains_folded ( notes [ i ].words.get ( ), filter.get ( ) ) && !stock::contains_folded ( naming_title ( *in, notes [ i ].one ).get ( ), filter.get ( ) ) )
			continue;

		views_notes_row ( made, *in, notes [ i ], i, wanted );
		shown++;

	}

	if ( notes.empty ( ) )
		gui::label ( ui, "No entity has a note", gui::tone::TEXT_DIM );
	else if ( shown == 0 )
		gui::label ( ui, filter.empty ( ) && made.notes_which == NOTING_OPEN && made.notes_author.empty ( ) ? "Every note is done" : "No note matches the search", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_notes_filter ( shell& made, const stock::list < scene_remark >& notes ) {

	gui::context& ui = made.ui;
	const char* names [ 3 ] = { "Open notes", "Done notes", "All notes" };
	stock::list < stock::text > which;
	stock::list < stock::text > authors;
	int32_t picked = -1;
	int32_t bar = gui::row ( ui, "notes filter", made.look.space_small );

	gui::align ( ui, bar, gui::node_align::CENTER );
	authors.push ( stock::text ( gui::phrases_say ( ui.phrases, "Everyone" ) ) );

	for ( const char* name : names )
		which.push ( stock::text ( gui::phrases_say ( ui.phrases, name ) ) );

	for ( const scene_remark& note : notes )
		if ( !note.author.empty ( ) && authors.find ( note.author ) < 0 )
			authors.push ( note.author );

	if ( !made.notes_author.empty ( ) && authors.find ( made.notes_author ) < 0 )
		made.notes_author = stock::text ( );

	int32_t first = ui.nodes.count ( );

	if ( gui::choice ( ui, "notes which", names [ made.notes_which ], which, picked ) && picked < which.count ( ) )
		made.notes_which = picked;

	gui::grow ( ui, first, 1.0f );

	if ( authors.count ( ) > 1 ) {

		int32_t second = ui.nodes.count ( );

		if ( gui::choice ( ui, "notes author", made.notes_author.empty ( ) ? "Everyone" : made.notes_author.get ( ), authors, picked ) && picked < authors.count ( ) )
			made.notes_author = picked > 0 ? authors [ picked ] : stock::text ( );

		gui::grow ( ui, second, 1.0f );

	}

	gui::end ( ui );

}

void workshop::views_notes_row ( shell& made, const world::world& in, const scene_remark& note, int32_t index, stock::text& wanted ) {

	gui::context& ui = made.ui;
	stock::text title = naming_title ( in, note.one );
	stock::text line = noting_line ( note.words );
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "note " ).number ( index ).get ( ), made.look.space, made.look.space_small );
	bool clicked = gui::nodes_press ( ui, row );
	bool hovered = ui.nodes [ row ].hovered;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = made.selected == note.id ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;

	bool ticked = gui::check ( ui, "note done", note.done, index ) && !made.play.playing;

	gui::swatch ( ui, "note color", note.color, NOTES_SWATCH, index );

	int32_t words = gui::label_name ( ui, line.get ( ), note.done ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	ui.nodes [ words ].tip = note.words;

	if ( !note.author.empty ( ) ) {

		int32_t author = gui::label_name ( ui, note.author.get ( ), gui::tone::TEXT_DIM );

		gui::size ( ui, author, NOTES_AUTHOR_WIDTH, 0.0f );
		ui.nodes [ author ].cut_end = true;
		ui.nodes [ author ].tip = note.author;

	}

	stock::text link = beckoning_within ( note.words );
	bool follows = !link.empty ( ) && shell_icon_tool ( made, "Open link", "link_open", gui::glyph::LINK, gui::tone::NONE );
	int32_t name = gui::label_name ( ui, title.get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, name, NOTES_NAME_WIDTH, 0.0f );
	ui.nodes [ name ].cut_end = true;
	gui::end ( ui );

	if ( follows )
		wanted = action_line ( "link_open" ).text ( "link", link ).take ( );
	else if ( ticked )
		wanted = action_line ( "note_close" ).entity ( "id", note.id ).text ( "done", note.done ? "off" : "on" ).take ( );
	else if ( clicked )
		wanted = action_line ( "note_go" ).entity ( "id", note.id ).take ( );

}

bool workshop::views_notes_place ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, note_mark& out ) {

	if ( made.scene.space ) {

		world::placed_transform placed = play::drawing_place ( in, one );
		handle_view seen = views_space_view ( made.scene.orbit, x, y, width, height );
		const double at [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };

		if ( !handling_screen ( seen, at, out.x, out.y ) )
			return false;

		out.away = 0.0f;

		for ( int32_t i = 0; i < 3; i++ )
			out.away += static_cast < float > ( ( at [ i ] - seen.eye [ i ] ) * ( at [ i ] - seen.eye [ i ] ) );

	} else {

		double wx = 0.0;
		double wy = 0.0;

		if ( !views_scene_place ( in, one, wx, wy ) )
			return false;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, wx, wy, out.x, out.y );

	}

	return out.x >= x && out.x <= x + width && out.y >= y && out.y <= y + height;

}

stock::text workshop::views_notes_short ( const stock::text& words ) {

	stock::text line = noting_line ( words );
	int32_t letters = 0;

	for ( int32_t i = 0; i < line.size ( ); i++ ) {

		if ( ( static_cast < uint8_t > ( line.get ( ) [ i ] ) & 0xC0u ) == 0x80u )
			continue;

		if ( letters == NOTES_LETTERS )
			return stock::writer ( ).add ( stock::text ( line.get ( ), i ) ).add ( "..." ).take ( );

		letters++;

	}

	return line;

}

void workshop::views_notes_marks ( const shell& made, const world::world& in, float x, float y, float width, float height, stock::list < note_mark >& out ) {

	stock::list < scene_remark > notes;

	out.clear ( );

	if ( !made.handles.notes || !made.font )
		return;

	noting_gather ( in, notes );

	for ( const scene_remark& note : notes ) {

		note_mark mark;

		if ( note.done && note.id != made.selected )
			continue;

		if ( hiding_under ( made.hiding.hidden, in, note.one ) || hiding_tagged ( made.hiding.hidden_layers, in, note.one ) || !views_notes_place ( made, in, note.one, x, y, width, height, mark ) )
			continue;

		mark.id = note.id;
		mark.chosen = note.id && note.id == made.selected;
		mark.words = mark.chosen ? note.words : views_notes_short ( note.words );
		stock::bytes_copy ( mark.color, note.color, sizeof ( note.color ) );
		out.push ( stock::move ( mark ) );

	}

	stock::sort_stable ( out, [ ] ( const note_mark& a, const note_mark& b ) { return a.chosen != b.chosen ? a.chosen : a.away < b.away; } );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		note_mark& mark = out [ i ];
		fonts::text_style style;

		style.size = made.look.text;
		style.wrap = mark.chosen ? NOTES_WRAP : 0.0f;

		if ( !mark.words.empty ( ) )
			fonts::layout_text ( *made.font, mark.words.get ( ), mark.words.size ( ), style, mark.laid );

		mark.width = stock::ceil ( mark.laid.width ) + NOTES_DOT * 2.0f + made.look.space_small * 3.0f;
		mark.height = stock::ceil ( stock::max ( mark.laid.height, NOTES_DOT * 2.0f ) ) + NOTES_GAP * 2.0f;
		mark.leaning = mark.x + NOTES_LEAN + mark.width > x + width;
		mark.left = stock::round ( stock::max ( x, mark.leaning ? mark.x - NOTES_LEAN - mark.width : mark.x + NOTES_LEAN ) );
		mark.top = stock::round ( stock::max ( y, mark.y - NOTES_RISE - mark.height ) );
		mark.open = !mark.words.empty ( );

		for ( int32_t k = 0; k < i && mark.open; k++ ) {

			const note_mark& over = out [ k ];

			if ( over.open && mark.left < over.left + over.width + NOTES_GAP && over.left < mark.left + mark.width + NOTES_GAP && mark.top < over.top + over.height + NOTES_GAP && over.top < mark.top + mark.height + NOTES_GAP )
				mark.open = false;

		}

		if ( mark.open )
			continue;

		mark.width = NOTES_DOT * 2.0f;
		mark.height = NOTES_DOT * 2.0f;
		mark.left = mark.leaning ? mark.x - NOTES_LEAN - NOTES_DOT : mark.x + NOTES_LEAN - NOTES_DOT;
		mark.top = mark.y - NOTES_RISE - NOTES_DOT;

	}

}

uint64_t workshop::views_notes_pick ( const shell& made, const world::world& in, float x, float y, float width, float height, float px, float py ) {

	stock::list < note_mark > marks;

	views_notes_marks ( made, in, x, y, width, height, marks );

	for ( const note_mark& mark : marks ) {

		float reach = mark.open ? 0.0f : NOTES_REACH - NOTES_DOT;

		if ( px >= mark.left - reach && px <= mark.left + mark.width + reach && py >= mark.top - reach && py <= mark.top + mark.height + reach && hiding_pickable ( made.hiding, in, world::scenes_find ( in, mark.id ) ) )
			return mark.id;

	}

	return 0;

}

void workshop::views_notes_draw ( const shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height ) {

	stock::list < note_mark > marks;

	views_notes_marks ( made, in, x, y, width, height, marks );

	if ( marks.empty ( ) )
		return;

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t i = marks.count ( ) - 1; i >= 0; i-- ) {

		const note_mark& mark = marks [ i ];
		float bend = mark.leaning ? mark.x - NOTES_LEAN : mark.x + NOTES_LEAN;

		graphics::canvas_line ( paint, mark.x, mark.y, bend, mark.y - NOTES_RISE, NOTES_STEM, mark.color );
		graphics::canvas_circle ( paint, mark.x, mark.y, NOTES_POINT, mark.color );

		if ( !mark.open ) {

			graphics::canvas_circle ( paint, bend, mark.y - NOTES_RISE, NOTES_DOT, mark.color );

			continue;

		}

		graphics::canvas_rounded ( paint, mark.left, mark.top, mark.width, mark.height, NOTES_RADIUS, gui::style_color ( made.look, gui::tone::RAISED ) );
		graphics::canvas_frame ( paint, mark.left, mark.top, mark.width, mark.height, NOTES_RADIUS, 1.0f, mark.color );
		graphics::canvas_circle ( paint, mark.left + made.look.space_small + NOTES_DOT, mark.top + NOTES_GAP + stock::max ( mark.laid.line_height, NOTES_DOT * 2.0f ) * 0.5f, NOTES_DOT, mark.color );
		graphics::canvas_text ( paint, *made.font, made.ui.face, made.look.text, mark.laid, mark.left + made.look.space_small * 2.0f + NOTES_DOT * 2.0f, mark.top + NOTES_GAP, gui::style_color ( made.look, gui::tone::TEXT ) );

	}

	graphics::canvas_clip_pop ( paint );

}