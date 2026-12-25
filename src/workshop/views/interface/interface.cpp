#include "workshop/views/interface/interface.h"
#include "workshop/views/game/game.h"
#include "workshop/calling/calling.h"
#include "workshop/naming/naming.h"
#include "workshop/picking/picking.h"
#include "workshop/playing/playing.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/tree/tree.h"
#include "gui/skins/skins.h"
#include "gui/languages/disguising/disguising.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_interface ( shell& made ) {

	gui::context& ui = made.ui;
	previewing_state& kept = made.previewing;

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < INTERFACE_VIEW_NARROW;

	views_interface_bar ( made, narrow );

	int32_t both = gui::nodes_add ( ui, gui::node_kind::BOX, "interface parts", 0 );

	ui.nodes [ both ].axis = narrow ? gui::node_axis::COLUMN : gui::node_axis::ROW;
	ui.nodes [ both ].gap = made.look.space_small;
	gui::nodes_push ( ui, both );
	gui::grow ( ui, both, 1.0f );

	int32_t at = gui::viewport ( ui, "interface", views_interface_draw, &made );
	bool started = ui.pointer.down && !ui.was_down;
	bool over = ui.nodes [ at ].hovered;

	gui::grow ( ui, at, 1.0f );
	kept.hovered = over && kept.picking ? previewing_under ( kept, ui.pointer.x, ui.pointer.y ) : PREVIEWING_NONE;

	if ( started && over && kept.picking )
		kept.picked = kept.hovered >= 0 ? kept.stage.traces [ kept.hovered ].path : stock::text ( );

	if ( started && ( kept.active || ( over && !kept.picking ) ) ) {

		kept.active = over && !kept.picking;
		shell_capture ( made, kept.active );

	}

	ui.nodes [ at ].focused = made.captured && kept.active;

	int32_t side = narrow ? gui::row ( ui, "interface side", made.look.space_small ) : gui::column ( ui, "interface side", made.look.space_small );

	if ( narrow )
		gui::size ( ui, side, 0.0f, stock::min ( views_interface_facts_height ( made ), stock::round ( last->height * INTERFACE_VIEW_BELOW ) ) );
	else
		gui::size ( ui, side, INTERFACE_VIEW_SIDE, 0.0f );

	views_interface_tree ( made );
	views_interface_facts ( made, narrow );
	gui::end ( ui );
	gui::end ( ui );

}

float workshop::views_interface_facts_height ( const shell& made ) {

	return INTERFACE_VIEW_ROW * static_cast < float > ( INTERFACE_VIEW_FACTS ) + made.look.space * 2.0f;

}

void workshop::views_interface_bar ( shell& made, bool narrow ) {

	gui::context& ui = made.ui;
	const previewing_state& kept = made.previewing;
	const gui::language_set& languages = kept.stage.languages;
	const stock::text& problem = !kept.stage.sheet_problem.empty ( ) ? kept.stage.sheet_problem : kept.stage.strings_problem;
	int32_t bar = gui::row ( ui, "interface bar", made.look.space_small );
	stock::list < stock::text > sizes;
	int32_t sized = -1;

	gui::size ( ui, bar, 0.0f, GAME_BAR );
	gui::align ( ui, bar, gui::node_align::CENTER );
	ui.nodes [ bar ].inset = made.look.space;

	for ( const preview_size& one : previewing_sizes )
		sizes.push ( stock::text ( one.title ) );

	int32_t size = ui.nodes.count ( );

	if ( gui::choice ( ui, "screen", previewing_sizes [ kept.size ].title, sizes, sized ) )
		shell_act ( made, action_line ( "interface_screen" ).text ( "size", previewing_sizes [ sized ].name ) );

	gui::tip ( ui, size, shell_tip ( made, "interface_screen" ).get ( ) );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ bar ].id );
	bool tight = before && before->width < INTERFACE_VIEW_TIGHT;

	if ( tight )
		gui::grow ( ui, size, 1.0f );

	if ( languages.current >= 0 ) {

		stock::list < stock::text > names;
		int32_t spoken = -1;

		for ( const gui::language_table& one : languages.tables )
			names.push ( one.name );

		stock::list < stock::text > codes;

		for ( const gui::language_table& one : languages.tables )
			codes.push ( one.code );

		gui::disguising_offer ( languages, codes, names );

		int32_t language = ui.nodes.count ( );

		if ( gui::choice ( ui, "language", names [ languages.current ].get ( ), names, spoken ) )
			shell_act ( made, action_line ( "game_language" ).text ( "language", codes [ spoken ] ) );

		gui::tip ( ui, language, shell_tip ( made, "game_language" ).get ( ) );

	}

	const double times [ INTERFACE_VIEW_WORDS ] = { 0.75, 1.0, 1.25, 1.5, 2.0 };
	stock::list < stock::text > words;
	int32_t worded = -1;
	int32_t text = ui.nodes.count ( );

	for ( double one : times )
		words.push ( stock::writer ( ).add ( "Text " ).fixed ( one * 100.0, 0 ).letter ( '%' ).take ( ) );

	if ( gui::choice ( ui, "text size", stock::writer ( ).add ( narrow ? "" : "Text " ).fixed ( static_cast < double > ( kept.stage.words_next ) * 100.0, 0 ).letter ( '%' ).get ( ), words, worded ) )
		shell_act ( made, action_line ( "game_text_size" ).real ( "times", times [ worded ] ) );

	gui::tip ( ui, text, shell_tip ( made, "game_text_size" ).get ( ) );

	if ( !tight )
		gui::space ( ui, "middle", 1.0f );

	if ( !problem.empty ( ) ) {

		int32_t said = gui::label ( ui, problem.get ( ), gui::tone::WARNING );

		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].shrink = 1.0f;
		gui::tip ( ui, said, problem.get ( ) );

	}

	const int32_t marks [ PREVIEWING_MARKS ] = {
		views_interface_mark ( made, "Pick", "pick", "Pick: clicks pick a widget to look at; when off they use the widget", kept.picking, gui::glyph::SEARCH ),
		views_interface_mark ( made, "Boxes", "boxes", "Boxes: outline every widget", kept.boxes, gui::glyph::LAYERS ),
		views_interface_mark ( made, "Safe area", "safe", "Safe area: shade what lies outside it", kept.safe, gui::glyph::EYE )
	};

	for ( int32_t at : marks )
		if ( narrow )
			gui::icon_only ( ui, at );

	gui::end ( ui );

}

int32_t workshop::views_interface_mark ( shell& made, const char* words, const char* what, const char* note, bool shown, gui::glyph shape ) {

	gui::context& ui = made.ui;
	int32_t at = ui.nodes.count ( );

	if ( gui::selectable ( ui, words, shown ) )
		shell_act ( made, action_line ( "interface_show" ).text ( "what", what ).text ( "shown", shown ? "off" : "on" ) );

	gui::with_icon ( ui, at, shape );
	gui::tip ( ui, at, note );

	return at;

}

void workshop::views_interface_tree ( shell& made ) {

	const gui::glyph shapes [ ] = { gui::glyph::BLANK, gui::glyph::BOX, gui::glyph::HIERARCHY, gui::glyph::HIERARCHY, gui::glyph::HIERARCHY, gui::glyph::HIERARCHY, gui::glyph::BLANK, gui::glyph::TEXT_FILE, gui::glyph::PLAY, gui::glyph::CHECK, gui::glyph::INSPECTOR,gui::glyph::RENAME, gui::glyph::PICTURE, gui::glyph::CHART, gui::glyph::GAME };
	gui::context& ui = made.ui;
	previewing_state& kept = made.previewing;
	const gui::stage& on = kept.stage;
	int32_t box = gui::panel ( ui, "interface tree", gui::tone::PANEL, 0.0f, made.look.space_small );
	int32_t closed_depth = -1;

	gui::grow ( ui, box, 1.0f );
	gui::scroller ( ui, "widgets" );

	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float room = ( last ? last->width : INTERFACE_VIEW_SIDE ) - made.look.space * 4.0f;

	if ( on.traces.empty ( ) ) {

		int32_t said = gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "The game draws no interface. A frame system that takes a lathe::ui builds one." ), room ).get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ said ].padding = made.look.space_small;

	}

	for ( int32_t i = 0; i < on.traces.count ( ); i++ ) {

		const gui::stage_trace& one = on.traces [ i ];

		if ( closed_depth >= 0 && one.depth > closed_depth )
			continue;

		bool holds = i + 1 < on.traces.count ( ) && on.traces [ i + 1 ].depth > one.depth;
		int32_t closed = holds ? kept.folded.find ( one.path ) : -1;
		int32_t row = ui.nodes.count ( );
		int32_t did = gui::tree_row ( ui, one.path.get ( ), shapes [ static_cast < int32_t > ( one.kind ) ], one.depth, !holds ? TREE_LEAF : closed >= 0 ? TREE_CLOSED : TREE_OPEN, kept.picked == one.path );

		closed_depth = closed >= 0 ? one.depth : -1;
		ui.nodes [ row ].words = one.words.empty ( ) ? one.key : one.words;

		if ( on.ui.nodes [ one.node ].disabled )
			ui.nodes [ row ].ink = gui::tone::TEXT_DIM;

		if ( ui.nodes [ row ].hovered )
			kept.hovered = i;

		if ( did == TREE_PICKED )
			kept.picked = one.path;
		else if ( did == TREE_FOLDED && closed >= 0 )
			kept.folded.remove ( closed );
		else if ( did == TREE_FOLDED )
			kept.folded.push ( one.path );

	}

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_interface_facts ( shell& made, bool beside ) {

	gui::context& ui = made.ui;
	const previewing_state& kept = made.previewing;
	const gui::stage& on = kept.stage;
	int32_t box = gui::panel ( ui, "interface facts", gui::tone::PANEL, 0.0f, made.look.space );
	int32_t trace = previewing_find ( on, kept.picked );

	if ( trace < 0 )
		trace = kept.hovered;

	gui::size ( ui, box, beside ? INTERFACE_VIEW_BESIDE : 0.0f, beside ? 0.0f : views_interface_facts_height ( made ) );
	gui::scroller ( ui, "facts" );

	if ( trace < 0 ) {

		gui::label ( ui, "No widget is picked", gui::tone::TEXT_DIM );
		gui::end ( ui );
		gui::end ( ui );

		return;

	}

	const gui::stage_trace& from = on.traces [ trace ];
	const gui::node& one = on.ui.nodes [ from.node ];
	const char* names [ 4 ] = { "Hovered", "Pressed", "Focused", "Disabled" };
	const bool holds [ 4 ] = { one.hovered, one.pressed, one.focused || one.navigated, one.disabled };
	float fill [ 4 ] = { };
	float ink [ 4 ] = { };
	stock::writer place;
	stock::writer size;
	stock::writer spacing;
	stock::writer letters;
	stock::writer state;

	views_interface_colors ( on, one, fill, ink );
	previewing_pair ( one.x, ", ", one.y, place );
	previewing_pair ( one.width, " \xC3\x97 ", one.height, size );
	previewing_pair ( one.padding, ", gap ", one.gap, spacing.add ( "Padding " ) );
	letters.number ( static_cast < int64_t > ( one.text_size ) ).add ( " px, " ).add ( views_interface_hex ( ink ) );

	for ( int32_t i = 0; i < 4; i++ )
		if ( holds [ i ] )
			state.add ( state.empty ( ) ? "" : ", " ).add ( names [ i ] );

	views_interface_fact ( made, "Widget", naming_label ( gui::stage_kind_class ( from.kind ) ).get ( ), nullptr );
	views_interface_fact ( made, "Path", from.path.get ( ), nullptr );
	views_interface_fact ( made, "Class", one.skin >= 0 ? on.styled.skins [ one.skin ].name.get ( ) : "None", nullptr );
	views_interface_fact ( made, "Place", place.get ( ), nullptr );
	views_interface_fact ( made, "Size", size.get ( ), nullptr );
	views_interface_fact ( made, "Spacing", spacing.get ( ), nullptr );
	views_interface_fact ( made, "Fill", fill [ 3 ] > 0.0f ? views_interface_hex ( fill ).get ( ) : "None", fill [ 3 ] > 0.0f ? fill : nullptr );
	views_interface_fact ( made, "Text", letters.get ( ), ink );
	views_interface_fact ( made, "State", state.empty ( ) ? "At rest" : state.get ( ), nullptr );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_interface_fact ( shell& made, const char* name, const char* value, const float* color ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, name, made.look.space_small );

	gui::size ( ui, row, 0.0f, INTERFACE_VIEW_ROW );
	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t named = gui::label ( ui, name, gui::tone::TEXT_DIM );

	ui.nodes [ named ].want_width = INTERFACE_VIEW_NAME;

	if ( color )
		gui::swatch ( ui, "color", color, INTERFACE_VIEW_SWATCH );

	int32_t said = gui::label ( ui, value, gui::tone::TEXT, 1 );

	ui.nodes [ said ].want_width = 1.0f;
	ui.nodes [ said ].cut_middle = true;
	gui::grow ( ui, said, 1.0f );
	gui::tip ( ui, said, value );
	gui::end ( ui );

}

void workshop::views_interface_colors ( const gui::stage& on, const gui::node& one, float* fill, float* ink ) {

	bool control = one.kind == gui::node_kind::BUTTON || one.kind == gui::node_kind::FIELD;
	const float* under = gui::style_color ( on.scaled, control ? gui::tone::CONTROL : one.fill );
	const float* over = gui::style_color ( on.scaled, one.ink );
	bool filled = control || one.fill != gui::tone::NONE;
	gui::skin_mix mixed;

	if ( one.skin >= 0 ) {

		gui::skin_blend ( on.scaled, on.styled.skins [ one.skin ], one.focused || one.navigated, one.disabled, one.glow, one.press_glow, mixed );
		under = mixed.colors [ SKINS_FILL ];
		over = mixed.colors [ SKINS_INK ];
		filled = true;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		fill [ i ] = filled ? under [ i ] : 0.0f;
		ink [ i ] = over [ i ];

	}

}

stock::text workshop::views_interface_hex ( const float* color ) {

	const double rgba [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], color [ 3 ] };

	return picking_hex ( rgba );

}

void workshop::views_interface_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	previewing_state& kept = made.previewing;
	stock::list < stock::text > pressed;
	const project* game = made.at ? made.at->game : nullptr;

	previewing_place ( kept, game, x, y, width, height );
	playing_dress ( made.play.stage, game );
	playing_dress ( kept.stage, game );
	previewing_match ( kept.stage, made.play.stage );
	kept.stage.face_first = PREVIEWING_FACES;
	graphics::canvas_clip_push ( paint, kept.fit [ 0 ], kept.fit [ 1 ], kept.fit [ 2 ], kept.fit [ 3 ] );

	if ( views_game_show ( { &made, nullptr }, kept.stage, kept.screen, paint, kept.fit, static_cast < float > ( kept.width ), static_cast < float > ( kept.height ), !kept.picking, kept.active ) ) {

		previewing_match ( made.play.stage, kept.stage );
		gui::stage_take ( kept.stage, pressed );

		for ( const stock::text& one : pressed )
			gui::stage_press ( made.play.stage, one.get ( ) );

		views_interface_marks ( made, paint );

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_interface_marks ( const shell& made, graphics::canvas& paint ) {

	const previewing_state& kept = made.previewing;
	const gui::stage& on = kept.stage;
	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float shade [ 4 ] = { 0.0f, 0.0f, 0.0f, INTERFACE_VIEW_SHADE };
	const float tint [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], INTERFACE_VIEW_TINT };
	const float faint [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], INTERFACE_VIEW_FAINT };
	int32_t picked = previewing_find ( on, kept.picked );
	float box [ 4 ] = { };

	if ( kept.safe ) {

		float left = stock::round ( on.safe_box [ 0 ] * kept.scale );
		float top = stock::round ( on.safe_box [ 1 ] * kept.scale );
		float right = stock::round ( ( on.safe_box [ 0 ] + on.safe_box [ 2 ] ) * kept.scale );
		float bottom = stock::round ( ( on.safe_box [ 1 ] + on.safe_box [ 3 ] ) * kept.scale );

		graphics::canvas_rectangle ( paint, kept.fit [ 0 ], kept.fit [ 1 ], kept.fit [ 2 ], top, shade );
		graphics::canvas_rectangle ( paint, kept.fit [ 0 ], kept.fit [ 1 ] + bottom, kept.fit [ 2 ], kept.fit [ 3 ] - bottom, shade );
		graphics::canvas_rectangle ( paint, kept.fit [ 0 ], kept.fit [ 1 ] + top, left, bottom - top, shade );
		graphics::canvas_rectangle ( paint, kept.fit [ 0 ] + right, kept.fit [ 1 ] + top, kept.fit [ 2 ] - right, bottom - top, shade );

	}

	for ( int32_t i = 0; kept.boxes && i < on.traces.count ( ); i++ ) {

		views_interface_box ( kept, i, box );
		graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 0.0f, 1.0f, faint );

	}

	if ( kept.hovered >= 0 && kept.hovered < on.traces.count ( ) ) {

		views_interface_box ( kept, kept.hovered, box );
		graphics::canvas_rectangle ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], tint );
		graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 0.0f, 1.0f, accent );

	}

	if ( picked >= 0 ) {

		views_interface_box ( kept, picked, box );
		graphics::canvas_frame ( paint, box [ 0 ] - 1.0f, box [ 1 ] - 1.0f, box [ 2 ] + 2.0f, box [ 3 ] + 2.0f, 0.0f, 2.0f, accent );

	}

}

void workshop::views_interface_box ( const previewing_state& kept, int32_t trace, float* out ) {

	const gui::node& one = kept.stage.ui.nodes [ kept.stage.traces [ trace ].node ];
	float left = stock::round ( one.x * kept.scale );
	float top = stock::round ( one.y * kept.scale );

	out [ 0 ] = kept.fit [ 0 ] + left;
	out [ 1 ] = kept.fit [ 1 ] + top;
	out [ 2 ] = stock::max ( 1.0f, stock::round ( ( one.x + one.width ) * kept.scale ) - left );
	out [ 3 ] = stock::max ( 1.0f, stock::round ( ( one.y + one.height ) * kept.scale ) - top );

}