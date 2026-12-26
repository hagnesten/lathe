#include "workshop/views/paging/paging.h"
#include "workshop/calling/calling.h"
#include "workshop/playing/playing.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/deciding/deciding.h"
#include "workshop/views/game/game.h"
#include "play/interface/interface.h"
#include "play/presenting/presenting.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/tree/tree.h"
#include "gui/widgets/viewport/viewport.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_paging ( shell& made ) {

	gui::context& ui = made.ui;

	views_paging_follow ( made );

	paging_sheet& sheet = made.paging;
	const play::page_file* file = play::pages_find ( sheet.path.get ( ) );
	int32_t box = gui::panel ( ui, "page", gui::tone::PANEL, made.look.space_small, made.look.space_small );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !file || !file->problem.empty ( ) ) {

		int32_t said = gui::label_name ( ui, file ? file->problem.get ( ) : "Select an entity with an interface page, or give one a page with Component, Logic, Interface page", file ? gui::tone::DANGER : gui::tone::TEXT_DIM );

		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].tip = file ? file->problem : stock::text ( );
		sheet.grip = paging_grip::NONE;
		gui::end ( ui );

		return;

	}

	const play::page_sheet& of = file->made;
	bool editing = !made.play.playing;

	if ( sheet.node >= of.nodes.count ( ) )
		sheet.node = PAGING_NONE;

	int32_t picked = sheet.node;

	views_paging_bar ( made );

	if ( editing )
		views_paging_tools ( made, of, wanted );

	int32_t body = gui::nodes_add ( ui, gui::node_kind::BOX, "page body", 0 );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ body ].id );
	bool narrow = room && room->width < PAGING_NARROW;
	float tall = room ? room->height : 0.0f;

	ui.nodes [ body ].axis = narrow ? gui::node_axis::COLUMN : gui::node_axis::ROW;
	ui.nodes [ body ].gap = made.look.space_small;
	gui::nodes_push ( ui, body );
	gui::grow ( ui, body, 1.0f );

	int32_t view = gui::viewport ( ui, "page screens", views_paging_draw, &made );

	views_paging_screen ( made, of, view, editing, picked, wanted );

	int32_t side = gui::nodes_add ( ui, gui::node_kind::BOX, "page side", 0 );

	ui.nodes [ side ].axis = narrow ? gui::node_axis::ROW : gui::node_axis::COLUMN;
	ui.nodes [ side ].gap = made.look.space_small;
	gui::nodes_push ( ui, side );
	gui::size ( ui, side, narrow ? 0.0f : PAGING_SIDE, narrow ? stock::round ( tall * PAGING_BELOW ) : 0.0f );
	views_paging_tree ( made, of, picked );

	if ( editing )
		views_paging_fields ( made, of, wanted );

	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

	int32_t before = sheet.node;

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

	if ( picked != before )
		sheet.node = picked;

}

void workshop::views_paging_follow ( shell& made ) {

	paging_sheet& sheet = made.paging;
	const world::world* in = shell_world ( made );
	stock::text path = in ? views_paging_path ( *in, made.selected ) : stock::text ( );

	if ( made.selected != sheet.followed ) {

		sheet.followed = made.selected;

		if ( !path.empty ( ) ) {

			sheet.holder = made.selected;
			sheet.node = path == sheet.path ? sheet.node : PAGING_NONE;
			sheet.grip = path == sheet.path ? sheet.grip : paging_grip::NONE;
			sheet.path = path;

		}

	}

	if ( in && !sheet.path.empty ( ) && !( views_paging_path ( *in, sheet.holder ) == sheet.path ) )
		sheet.holder = !path.empty ( ) && path == sheet.path ? made.selected : 0;

}

stock::text workshop::views_paging_path ( const world::world& in, uint64_t id ) {

	world::entity one = id ? world::scenes_find ( in, id ) : world::entity ( );
	lathe::interface_page page;

	if ( !one.valid ( ) || !world::cells_read ( in, one, in.types.interface_page, page ) )
		return stock::text ( );

	return stock::text ( world::cells_text ( in, page.file ) );

}

gui::glyph workshop::views_paging_glyph ( play::page_kind kind ) {

	switch ( kind ) {

		case play::page_kind::PANEL: return gui::glyph::BOX;
		case play::page_kind::ROW: return gui::glyph::COLUMNS;
		case play::page_kind::LIST: return gui::glyph::LIST;
		case play::page_kind::SCREEN: return gui::glyph::GAME;
		case play::page_kind::MARKER: return gui::glyph::PIN;
		case play::page_kind::TIP: return gui::glyph::SPEECH;
		case play::page_kind::LABEL: return gui::glyph::TEXT_FILE;
		case play::page_kind::BUTTON: return gui::glyph::PLAY;
		case play::page_kind::CHECK: return gui::glyph::CHECK;
		case play::page_kind::SLIDER: return gui::glyph::SETTINGS;
		case play::page_kind::PICTURE: return gui::glyph::PICTURE;
		case play::page_kind::PROGRESS: return gui::glyph::CHART;
		case play::page_kind::PROMPT: return gui::glyph::KEYS;
		case play::page_kind::SPACE: return gui::glyph::BLANK;
		case play::page_kind::PART: return gui::glyph::COPIES;
		case play::page_kind::RICH: return gui::glyph::LETTERS;
		case play::page_kind::FLOW: return gui::glyph::TILES;
		case play::page_kind::MENU: return gui::glyph::POPOUT;
		default: return gui::glyph::LAYERS;

	}

}

stock::text workshop::views_paging_title ( const play::page_node& of ) {

	const stock::text& more = !of.name.empty ( ) ? of.name : !of.words.empty ( ) ? of.words : !of.file.empty ( ) ? of.file : of.value;
	stock::writer out;

	out.add ( play::pages_kind_name ( of.kind ) );

	if ( !more.empty ( ) )
		out.add ( "  \xC2\xB7  " ).add ( more );

	return out.take ( );

}

stock::writer workshop::views_paging_line ( const shell& made, const char* action, bool widget ) {

	stock::writer line;

	line.add ( action_line ( action ).text ( "path", made.paging.path ).take ( ) );

	if ( widget )
		line.add ( " widget=" ).number ( made.paging.node );

	return line;

}

void workshop::views_paging_bar ( shell& made ) {

	gui::context& ui = made.ui;
	paging_sheet& sheet = made.paging;
	int32_t bar = gui::row ( ui, "page bar", made.look.space_small );
	stock::list < stock::text > sizes;
	int32_t sized = -1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	int32_t name = gui::label_name ( ui, stock::path_name ( sheet.path ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ name ].tip = sheet.path;
	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );

	for ( const preview_size& one : previewing_sizes )
		sizes.push ( stock::text ( one.title ) );

	int32_t size = ui.nodes.count ( );

	if ( gui::choice ( ui, "page screen", previewing_sizes [ sheet.shown [ 0 ].size ].title, sizes, sized ) && sized >= 0 && sized < PREVIEWING_SIZES )
		sheet.shown [ 0 ].size = sized;

	gui::tip ( ui, size, "The screen size the page is laid out for" );

	const char* names [ 2 ] = { "More screens", "Boxes" };
	const char* tips [ 2 ] = { "Shows the page on an upright phone and on a tablet as well", "Outlines every widget" };
	const gui::glyph shapes [ 2 ] = { gui::glyph::COPIES, gui::glyph::LAYERS };
	bool* marks [ 2 ] = { &sheet.beside, &sheet.boxes };

	for ( int32_t i = 0; i < 2; i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::selectable ( ui, names [ i ], *marks [ i ] ) )
			*marks [ i ] = !*marks [ i ];

		gui::with_icon ( ui, at, shapes [ i ] );
		gui::icon_only ( ui, at );
		gui::tip ( ui, at, tips [ i ] );

	}

	gui::end ( ui );

}

void workshop::views_paging_tools ( shell& made, const play::page_sheet& of, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t node = made.paging.node;
	bool any = node >= 0;
	int32_t parent = any ? paging_parent ( of, node ) : PAGING_NONE;
	int32_t rank = any ? paging_rank ( of, node ) : 0;
	int32_t count = any ? paging_count ( of, parent ) : 0;
	int32_t before = PAGING_NONE;
	bool holds = any && play::pages_holds ( of.nodes [ node ].kind );
	stock::list < stock::text > kinds;
	stock::list < stock::text > holders;
	int32_t picked = -1;

	for ( int32_t i = 0; i < static_cast < int32_t > ( play::page_kind::COUNT ); i++ ) {

		play::page_kind kind = static_cast < play::page_kind > ( i );

		kinds.push ( stock::text ( play::pages_kind_name ( kind ) ) );

		if ( play::pages_holds ( kind ) && kind != play::page_kind::LIST )
			holders.push ( kinds.back ( ) );

	}

	for ( int32_t i = parent + 1; any && i < node; i = of.nodes [ i ].end )
		before = i;

	gui::align ( ui, gui::row ( ui, "page tools", made.look.space_small ), gui::node_align::CENTER );

	if ( gui::choice ( ui, "page add", "Add widget", kinds, picked ) && picked >= 0 && picked < kinds.count ( ) ) {

		stock::writer line = views_paging_line ( made, "page_add", false );

		line.add ( " kind=" ).add ( kinds [ picked ] ).add ( " into=" ).number ( holds ? node : parent );

		if ( any && !holds )
			line.add ( " at=" ).number ( rank + 1 );

		wanted = line.take ( );

	}

	if ( any && gui::choice ( ui, "page wrap", "Put in", holders, picked ) && picked >= 0 && picked < holders.count ( ) )
		wanted = views_paging_line ( made, "page_wrap", true ).add ( " kind=" ).add ( holders [ picked ] ).take ( );

	gui::space ( ui, "page middle", 1.0f );

	if ( shell_icon_tool ( made, "Move up", "page_move", gui::glyph::FRONT, gui::tone::NONE, any && rank > 0 ) )
		wanted = views_paging_line ( made, "page_move", true ).add ( " into=" ).number ( parent ).add ( " at=" ).number ( rank - 1 ).take ( );

	if ( shell_icon_tool ( made, "Move down", "page_move", gui::glyph::BACK, gui::tone::NONE, any && rank < count - 1 ) )
		wanted = views_paging_line ( made, "page_move", true ).add ( " into=" ).number ( parent ).add ( " at=" ).number ( rank + 1 ).take ( );

	if ( shell_icon_tool ( made, "Move out", "page_move", gui::glyph::LEAVE, gui::tone::NONE, parent >= 0 ) )
		wanted = views_paging_line ( made, "page_move", true ).add ( " into=" ).number ( paging_parent ( of, parent ) ).add ( " at=" ).number ( paging_rank ( of, parent ) + 1 ).take ( );

	if ( shell_icon_tool ( made, "Move into the one before", "page_move", gui::glyph::RIGHT, gui::tone::NONE, before >= 0 && play::pages_holds ( of.nodes [ before ].kind ) ) )
		wanted = views_paging_line ( made, "page_move", true ).add ( " into=" ).number ( before ).take ( );

	if ( shell_icon_tool ( made, "Copy", "page_copy", gui::glyph::COPIES, gui::tone::NONE, any ) )
		wanted = views_paging_line ( made, "page_copy", true ).take ( );

	if ( shell_icon_tool ( made, "Remove", "page_remove", gui::glyph::REMOVE, gui::tone::NONE, any ) )
		wanted = views_paging_line ( made, "page_remove", true ).take ( );

	gui::end ( ui );

}

void workshop::views_paging_tree ( shell& made, const play::page_sheet& of, int32_t& picked ) {

	gui::context& ui = made.ui;
	paging_sheet& sheet = made.paging;
	int32_t list = gui::scroller ( ui, "page tree", 0.0f );

	gui::grow ( ui, list, made.play.playing ? 1.0f : PAGING_TREE_SHARE );

	int32_t whole = ui.nodes.count ( );

	if ( gui::tree_row ( ui, stock::path_name ( sheet.path ).get ( ), gui::glyph::FILE, 0, TREE_LEAF, sheet.node == PAGING_NONE, 0 ) == TREE_PICKED )
		picked = PAGING_NONE;

	ui.nodes [ whole ].tip = sheet.path;

	for ( int32_t i = 0; i < of.nodes.count ( ); i++ ) {

		int32_t row = ui.nodes.count ( );

		if ( gui::tree_row ( ui, views_paging_title ( of.nodes [ i ] ).get ( ), views_paging_glyph ( of.nodes [ i ].kind ), of.nodes [ i ].depth + 1, TREE_LEAF, i == sheet.node, i + 1 ) == TREE_PICKED )
			picked = i;

		if ( ui.nodes [ row ].hovered && sheet.grip == paging_grip::NONE )
			sheet.hovered = i;

	}

	gui::end ( ui );

}

void workshop::views_paging_fields ( shell& made, const play::page_sheet& of, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const paging_sheet& sheet = made.paging;
	int32_t box = gui::scroller ( ui, "page fields", made.look.space_small, made.look.space_small );
	stock::text typed;

	gui::grow ( ui, box, 1.0f - PAGING_TREE_SHARE );

	if ( sheet.node < 0 ) {

		if ( views_deciding_field ( made, "Usual values", of.given, PAGING_FIELD_INDEX - 1, typed ) )
			wanted = views_paging_line ( made, "page_given", false ).add ( " given=" ).add ( actions_quoted ( typed ) ).take ( );

		gui::end ( ui );

		return;

	}

	const play::page_node& one = of.nodes [ sheet.node ];

	if ( one.kind == play::page_kind::PART && !one.file.empty ( ) && one.file.find ( "{" ) < 0 && gui::button ( ui, "Open part" ) )
		wanted = action_line ( "page_edit" ).text ( "path", one.file ).words.take ( );

	gui::label ( ui, "Content", gui::tone::TEXT );

	for ( int32_t f = 0; f < play::pages_field_count ( ); f++ ) {

		const play::page_field& field = play::pages_field ( f );
		stock::text name ( field.name );

		if ( name == "about" )
			gui::label ( ui, "Values", gui::tone::TEXT );

		if ( name == "style" && one.kind != play::page_kind::SPACE )
			gui::label ( ui, "Look and place", gui::tone::TEXT );

		if ( !play::pages_field_fits ( field, one.kind ) )
			continue;

		if ( !one.pinned && ( name == "at_x" || name == "at_y" || name == "move_x" || name == "move_y" ) )
			continue;

		views_paging_field ( made, one, f, wanted );

	}

	gui::end ( ui );

}

void workshop::views_paging_field ( shell& made, const play::page_node& one, int32_t field, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const play::page_field& of = play::pages_field ( field );
	stock::text shown = play::pages_said ( one, of );
	stock::text typed;
	int32_t index = PAGING_FIELD_INDEX + field;
	int32_t row = ui.nodes.count ( );
	bool changed = false;

	if ( of.on ) {

		gui::align ( ui, gui::row ( ui, "page switch", made.look.space_small, 0.0f, index ), gui::node_align::CENTER );
		gui::size ( ui, gui::label ( ui, of.title, gui::tone::TEXT_DIM, index ), MINDS_LABEL_WIDTH, 0.0f );
		changed = gui::check ( ui, "page check", one.*of.on, index );
		typed = stock::text ( one.*of.on ? "false" : "true" );
		gui::end ( ui );

	} else if ( of.choice ) {

		stock::list < stock::text > names;
		int32_t picked = -1;

		for ( int32_t i = 0; of.names [ i ]; i++ )
			names.push ( stock::text ( of.names [ i ] ) );

		changed = views_deciding_choice ( made, of.title, shown.get ( ), names, index, picked );
		typed = changed ? names [ picked ] : typed;

	} else {

		float value = 0.0f;

		changed = views_deciding_field ( made, of.title, shown, index, typed );
		changed = changed && ( of.words || ( stock::scan_real ( typed.get ( ), typed.size ( ), value ).fine && stock::is_finite ( value ) ) );

		if ( changed && of.number )
			typed = stock::writer ( ).real ( value ).take ( );

	}

	ui.nodes [ row ].tip = stock::text ( of.tip );

	if ( changed )
		wanted = views_paging_line ( made, "page_set", true ).add ( " field=" ).add ( of.name ).add ( " value=" ).add ( actions_quoted ( typed ) ).take ( );

}

int32_t workshop::views_paging_over ( const shell& made ) {

	const paging_sheet& sheet = made.paging;

	for ( int32_t i = 0; i < ( sheet.beside ? PAGING_SCREENS : 1 ); i++ )
		if ( gui::input_hits ( made.ui.pointer, sheet.shown [ i ].fit [ 0 ], sheet.shown [ i ].fit [ 1 ], sheet.shown [ i ].fit [ 2 ], sheet.shown [ i ].fit [ 3 ] ) )
			return i;

	return PAGING_NONE;

}

int32_t workshop::views_paging_under ( const paging_sheet& sheet, int32_t screen, float x, float y ) {

	const previewing_state& kept = sheet.shown [ screen ];
	gui::pointer_state pointer;
	int32_t found = PAGING_NONE;

	if ( kept.scale <= 0.0f )
		return PAGING_NONE;

	pointer.inside = true;
	pointer.x = ( x - kept.fit [ 0 ] ) / kept.scale;
	pointer.y = ( y - kept.fit [ 1 ] ) / kept.scale;

	for ( const play::page_place& one : sheet.places [ screen ] )
		if ( one.at >= 0 && one.at < kept.stage.ui.nodes.count ( ) && gui::nodes_hit ( pointer, kept.stage.ui.nodes [ one.at ] ) )
			found = one.node;

	return found;

}

bool workshop::views_paging_box ( const paging_sheet& sheet, int32_t screen, int32_t node, float* out ) {

	const previewing_state& kept = sheet.shown [ screen ];

	for ( const play::page_place& place : sheet.places [ screen ] ) {

		if ( place.node != node || place.at < 0 || place.at >= kept.stage.ui.nodes.count ( ) )
			continue;

		const gui::node& one = kept.stage.ui.nodes [ place.at ];
		float left = stock::round ( one.x * kept.scale );
		float top = stock::round ( one.y * kept.scale );

		out [ 0 ] = kept.fit [ 0 ] + left;
		out [ 1 ] = kept.fit [ 1 ] + top;
		out [ 2 ] = stock::max ( 1.0f, stock::round ( ( one.x + one.width ) * kept.scale ) - left );
		out [ 3 ] = stock::max ( 1.0f, stock::round ( ( one.y + one.height ) * kept.scale ) - top );

		return true;

	}

	return false;

}

bool workshop::views_paging_handle ( const paging_sheet& sheet, int32_t screen, int32_t node, float x, float y ) {

	float box [ 4 ] = { };

	if ( node < 0 || !views_paging_box ( sheet, screen, node, box ) )
		return false;

	return stock::abs ( x - box [ 0 ] - box [ 2 ] ) <= PAGING_HANDLE && stock::abs ( y - box [ 1 ] - box [ 3 ] ) <= PAGING_HANDLE;

}

void workshop::views_paging_screen ( shell& made, const play::page_sheet& of, int32_t at, bool editing, int32_t& picked, stock::text& wanted ) {

	gui::context& ui = made.ui;
	paging_sheet& sheet = made.paging;
	bool started = ui.pointer.down && !ui.was_down;
	bool over = ui.nodes [ at ].hovered;
	int32_t screen = over ? views_paging_over ( made ) : PAGING_NONE;

	sheet.hovered = screen >= 0 && sheet.grip == paging_grip::NONE ? views_paging_under ( sheet, screen, ui.pointer.x, ui.pointer.y ) : PAGING_NONE;

	if ( started && over && screen < 0 )
		picked = PAGING_NONE;

	if ( started && screen >= 0 )
		views_paging_begin ( made, of, screen, editing, picked );

	if ( over && ui.pointer.twice && sheet.hovered >= 0 && of.nodes [ sheet.hovered ].kind == play::page_kind::PART && of.nodes [ sheet.hovered ].file.find ( "{" ) < 0 ) {

		wanted = action_line ( "page_edit" ).text ( "path", of.nodes [ sheet.hovered ].file ).words.take ( );
		sheet.grip = paging_grip::NONE;

		return;

	}

	if ( sheet.grip == paging_grip::NONE )
		return;

	if ( sheet.node < 0 || !editing ) {

		sheet.grip = started ? sheet.grip : paging_grip::NONE;

		return;

	}

	sheet.now_x = ui.pointer.x;
	sheet.now_y = ui.pointer.y;

	if ( ui.pointer.down ) {

		views_paging_drag ( made, of );

		return;

	}

	views_paging_drop ( made, wanted );
	sheet.grip = paging_grip::NONE;

}

void workshop::views_paging_begin ( shell& made, const play::page_sheet& of, int32_t screen, bool editing, int32_t& picked ) {

	const gui::context& ui = made.ui;
	paging_sheet& sheet = made.paging;

	sheet.screen = screen;
	sheet.from_x = ui.pointer.x;
	sheet.from_y = ui.pointer.y;
	sheet.drops = false;

	if ( editing && sheet.node >= 0 && views_paging_handle ( sheet, screen, sheet.node, ui.pointer.x, ui.pointer.y ) && play::pages_field_fits ( play::pages_field ( play::pages_field_find ( "width" ) ), of.nodes [ sheet.node ].kind ) ) {

		sheet.grip = paging_grip::SIZE;
		sheet.draft = of;

		return;

	}

	picked = sheet.hovered;
	sheet.grip = editing && picked >= 0 ? paging_grip::HOLD : paging_grip::NONE;

}

void workshop::views_paging_drag ( shell& made, const play::page_sheet& of ) {

	paging_sheet& sheet = made.paging;
	const previewing_state& kept = sheet.shown [ sheet.screen ];
	float unit = stock::max ( kept.scale * kept.stage.scale, 0.0001f );
	float across = sheet.now_x - sheet.from_x;
	float down = sheet.now_y - sheet.from_y;

	if ( sheet.node >= of.nodes.count ( ) ) {

		sheet.grip = paging_grip::NONE;

		return;

	}

	const play::page_node& one = of.nodes [ sheet.node ];

	if ( sheet.grip == paging_grip::HOLD && stock::abs ( across ) + stock::abs ( down ) > PAGING_STARTS ) {

		sheet.grip = one.pinned ? paging_grip::MOVE : paging_grip::CARRY;
		sheet.draft = of;

	}

	if ( sheet.grip == paging_grip::CARRY )
		views_paging_target ( sheet, of );

	if ( sheet.grip != paging_grip::MOVE && sheet.grip != paging_grip::SIZE )
		return;

	play::page_node& now = sheet.draft.nodes [ sheet.node ];

	if ( sheet.grip == paging_grip::MOVE ) {

		now.move_x = stock::round ( one.move_x + across / unit );
		now.move_y = stock::round ( one.move_y + down / unit );
		sheet.drops = now.move_x != one.move_x || now.move_y != one.move_y;

		return;

	}

	if ( !sheet.drops && stock::abs ( across ) + stock::abs ( down ) <= PAGING_STARTS )
		return;

	if ( !sheet.drops ) {

		float box [ 4 ] = { };

		views_paging_box ( sheet, sheet.screen, sheet.node, box );
		sheet.from_x -= ( one.width > 0.0f ? one.width : box [ 2 ] / unit ) * unit;
		sheet.from_y -= ( one.height > 0.0f ? one.height : box [ 3 ] / unit ) * unit;
		sheet.drops = true;

	}

	now.width = stock::max ( stock::round ( ( sheet.now_x - sheet.from_x ) / unit ), 1.0f );
	now.height = stock::max ( stock::round ( ( sheet.now_y - sheet.from_y ) / unit ), 1.0f );

}

void workshop::views_paging_target ( paging_sheet& sheet, const play::page_sheet& of ) {

	const previewing_state& kept = sheet.shown [ sheet.screen ];
	float x = ( sheet.now_x - kept.fit [ 0 ] ) / stock::max ( kept.scale, 0.0001f );
	float y = ( sheet.now_y - kept.fit [ 1 ] ) / stock::max ( kept.scale, 0.0001f );
	gui::pointer_state pointer;
	int32_t end = of.nodes [ sheet.node ].end;
	bool across = false;
	bool cells = false;

	pointer.inside = true;
	pointer.x = x;
	pointer.y = y;
	sheet.into = PAGING_NONE;
	sheet.place = 0;
	sheet.drops = x >= 0.0f && y >= 0.0f && x < static_cast < float > ( kept.width ) && y < static_cast < float > ( kept.height );

	for ( const play::page_place& one : sheet.places [ sheet.screen ] ) {

		bool own = one.node >= sheet.node && one.node < end;

		if ( own || one.node >= of.nodes.count ( ) || one.at < 0 || one.at >= kept.stage.ui.nodes.count ( ) || !play::pages_holds ( of.nodes [ one.node ].kind ) || !gui::nodes_hit ( pointer, kept.stage.ui.nodes [ one.at ] ) )
			continue;

		sheet.into = one.node;
		across = of.nodes [ one.node ].kind == play::page_kind::ROW || of.nodes [ one.node ].kind == play::page_kind::FLOW;
		cells = of.nodes [ one.node ].kind == play::page_kind::GRID || of.nodes [ one.node ].kind == play::page_kind::LIST;

	}

	int32_t last = sheet.into >= 0 ? of.nodes [ sheet.into ].end : of.nodes.count ( );

	for ( int32_t child = sheet.into + 1; child < last; child = of.nodes [ child ].end ) {

		bool before = true;

		if ( child == sheet.node )
			continue;

		for ( const play::page_place& place : sheet.places [ sheet.screen ] ) {

			if ( place.node != child || place.at < 0 || place.at >= kept.stage.ui.nodes.count ( ) )
				continue;

			const gui::node& one = kept.stage.ui.nodes [ place.at ];

			if ( cells )
				before = y > one.y + one.height || ( y >= one.y && x > one.x + one.width * 0.5f );
			else
				before = across ? x > one.x + one.width * 0.5f : y > one.y + one.height * 0.5f;

			break;

		}

		if ( !before )
			break;

		sheet.place++;

	}

}

void workshop::views_paging_drop ( shell& made, stock::text& wanted ) {

	const paging_sheet& sheet = made.paging;

	if ( !sheet.drops || sheet.grip == paging_grip::HOLD )
		return;

	if ( sheet.grip == paging_grip::CARRY ) {

		wanted = views_paging_line ( made, "page_move", true ).add ( " into=" ).number ( sheet.into ).add ( " at=" ).number ( sheet.place ).take ( );

		return;

	}

	const play::page_node& now = sheet.draft.nodes [ sheet.node ];
	stock::writer line = views_paging_line ( made, "page_place", true );

	if ( sheet.grip == paging_grip::MOVE )
		line.add ( " x=" ).real ( now.move_x ).add ( " y=" ).real ( now.move_y );
	else
		line.add ( " width=" ).real ( now.width ).add ( " height=" ).real ( now.height );

	wanted = line.take ( );

}

void workshop::views_paging_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	paging_sheet& sheet = made.paging;
	const project* game = made.at ? made.at->game : nullptr;
	play::page_file* file = play::pages_find ( sheet.path.get ( ) );
	const int32_t sizes [ PAGING_SCREENS ] = { sheet.shown [ 0 ].size, 8, 6 };
	int32_t count = sheet.beside ? PAGING_SCREENS : 1;
	float shares [ PAGING_SCREENS ] = { };
	float whole = 0.0f;
	float left = x;

	if ( !file || !file->problem.empty ( ) )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		sheet.shown [ i ].size = sizes [ i ];
		previewing_place ( sheet.shown [ i ], game, x, y, width, height );
		shares [ i ] = static_cast < float > ( sheet.shown [ i ].width ) / static_cast < float > ( stock::max ( sheet.shown [ i ].height, 1 ) );
		whole += shares [ i ];

	}

	float room = width - PAGING_GAP * static_cast < float > ( count - 1 );

	if ( room <= 1.0f || height <= 1.0f )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		float part = room * shares [ i ] / whole;

		previewing_place ( sheet.shown [ i ], game, left, y, part, height );
		left += part + PAGING_GAP;
		views_paging_show ( made, *file, i, paint );

	}

}

void workshop::views_paging_show ( shell& made, play::page_file& file, int32_t screen, graphics::canvas& paint ) {

	const float behind [ 4 ] = { 0.10f, 0.11f, 0.13f, 1.0f };
	paging_sheet& sheet = made.paging;
	previewing_state& kept = sheet.shown [ screen ];
	gui::stage& stage = kept.stage;
	world::world* in = shell_world ( made );
	bool drags = sheet.grip == paging_grip::MOVE || sheet.grip == paging_grip::SIZE;
	const play::page_sheet& of = drags && sheet.draft.nodes.count ( ) == file.made.nodes.count ( ) ? sheet.draft : file.made;
	const float shift [ 6 ] = { kept.scale, 0.0f, 0.0f, kept.scale, kept.fit [ 0 ], kept.fit [ 1 ] };
	bool own = made.game_font && made.game_font != made.font;
	play::page_run run;

	if ( !in )
		return;

	stage.face_first = PAGING_FACES + static_cast < uint32_t > ( screen ) * PREVIEWING_FACES;
	playing_dress ( stage, made.at ? made.at->game : nullptr );
	play::interface_style_poll ( stage, os::clock_now ( ) );
	play::interface_strings_poll ( stage, os::clock_now ( ) );
	previewing_match ( stage, made.play.stage );
	views_paging_open ( stage, of, sheet.node );
	stage.desk = made.play.playing ? made.play.stage.desk : nullptr;
	stage.pointer = made.ui.pointer;
	stage.pointer.x = ( made.ui.pointer.x - kept.fit [ 0 ] ) / kept.scale;
	stage.pointer.y = ( made.ui.pointer.y - kept.fit [ 1 ] ) / kept.scale;
	stage.pointer.down = false;
	stage.pointer.inside = sheet.grip == paging_grip::NONE && gui::input_hits ( made.ui.pointer, kept.fit [ 0 ], kept.fit [ 1 ], kept.fit [ 2 ], kept.fit [ 3 ] ) && made.ui.popup_id == 0 && !gui::nodes_over_block ( made.ui );
	sheet.places [ screen ].clear ( );
	run.in = in;
	run.stage = &stage;
	run.file = &file;
	run.sheet = &of;
	run.about = sheet.holder ? world::scenes_find ( *in, sheet.holder ) : world::entity ( );
	run.drafts = true;
	run.open = sheet.node;
	run.places = &sheet.places [ screen ];
	graphics::canvas_clip_push ( paint, kept.fit [ 0 ], kept.fit [ 1 ], kept.fit [ 2 ], kept.fit [ 3 ] );
	graphics::canvas_rectangle ( paint, kept.fit [ 0 ], kept.fit [ 1 ], kept.fit [ 2 ], kept.fit [ 3 ], behind );
	graphics::canvas_transform_push ( paint, shift );
	gui::stage_begin ( stage, own ? made.game_font : made.font, own ? GAME_FACE : SCREEN_FACE, static_cast < float > ( kept.width ), static_cast < float > ( kept.height ) );
	play::presenting_sheet ( run );
	gui::stage_end ( stage );
	gui::stage_paint ( stage, paint );
	graphics::canvas_transform_pop ( paint );
	stage.pressed.clear ( );
	stage.screens.clear ( );
	views_paging_marks ( made, of, screen, paint );
	graphics::canvas_clip_pop ( paint );

}

void workshop::views_paging_open ( gui::stage& stage, const play::page_sheet& of, int32_t node ) {

	int32_t found = PAGING_NONE;

	for ( int32_t i = 0; i < of.nodes.count ( ); i++ )
		if ( of.nodes [ i ].kind == play::page_kind::SCREEN && ( found < 0 || ( node >= i && node < of.nodes [ i ].end ) ) )
			found = i;

	stage.screens.clear ( );

	if ( found >= 0 )
		stage.screens.push ( of.nodes [ found ].name.empty ( ) ? stock::writer ( ).add ( play::pages_kind_name ( play::page_kind::SCREEN ) ).letter ( ' ' ).number ( found ).take ( ) : of.nodes [ found ].name );

}

void workshop::views_paging_marks ( const shell& made, const play::page_sheet& of, int32_t screen, graphics::canvas& paint ) {

	const paging_sheet& sheet = made.paging;
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float tint [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], PAGING_TINT };
	const float faint [ 4 ] = { accent [ 0 ], accent [ 1 ], accent [ 2 ], PAGING_FAINT };
	float box [ 4 ] = { };

	for ( int32_t i = 0; sheet.boxes && i < of.nodes.count ( ); i++ )
		if ( views_paging_box ( sheet, screen, i, box ) )
			graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 0.0f, 1.0f, faint );

	if ( sheet.grip == paging_grip::CARRY && screen == sheet.screen && sheet.drops ) {

		if ( sheet.into < 0 || !views_paging_box ( sheet, screen, sheet.into, box ) )
			for ( int32_t i = 0; i < 4; i++ )
				box [ i ] = sheet.shown [ screen ].fit [ i ];

		graphics::canvas_rectangle ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], tint );
		graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 0.0f, 1.0f, accent );

		bool across = sheet.into >= 0 && of.nodes [ sheet.into ].kind != play::page_kind::COLUMN && of.nodes [ sheet.into ].kind != play::page_kind::PANEL && of.nodes [ sheet.into ].kind != play::page_kind::SCROLLER;
		int32_t last = sheet.into >= 0 ? of.nodes [ sheet.into ].end : of.nodes.count ( );
		int32_t rank = 0;
		int32_t before = PAGING_NONE;
		int32_t after = PAGING_NONE;

		for ( int32_t child = sheet.into + 1; child < last; child = of.nodes [ child ].end ) {

			if ( child == sheet.node )
				continue;

			if ( rank < sheet.place )
				before = child;
			else if ( after < 0 )
				after = child;

			rank++;

		}

		if ( after >= 0 && views_paging_box ( sheet, screen, after, box ) )
			graphics::canvas_rectangle ( paint, box [ 0 ] - ( across ? 2.0f : 0.0f ), box [ 1 ] - ( across ? 0.0f : 2.0f ), across ? 2.0f : box [ 2 ], across ? box [ 3 ] : 2.0f, accent );
		else if ( before >= 0 && views_paging_box ( sheet, screen, before, box ) )
			graphics::canvas_rectangle ( paint, box [ 0 ] + ( across ? box [ 2 ] : 0.0f ), box [ 1 ] + ( across ? 0.0f : box [ 3 ] ), across ? 2.0f : box [ 2 ], across ? box [ 3 ] : 2.0f, accent );

	}

	if ( sheet.hovered >= 0 && views_paging_box ( sheet, screen, sheet.hovered, box ) ) {

		graphics::canvas_rectangle ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], tint );
		graphics::canvas_frame ( paint, box [ 0 ], box [ 1 ], box [ 2 ], box [ 3 ], 0.0f, 1.0f, accent );

	}

	if ( sheet.node >= 0 && views_paging_box ( sheet, screen, sheet.node, box ) ) {

		graphics::canvas_frame ( paint, box [ 0 ] - 1.0f, box [ 1 ] - 1.0f, box [ 2 ] + 2.0f, box [ 3 ] + 2.0f, 0.0f, 2.0f, accent );

		if ( !made.play.playing )
			graphics::canvas_rectangle ( paint, box [ 0 ] + box [ 2 ] - PAGING_HANDLE * 0.5f, box [ 1 ] + box [ 3 ] - PAGING_HANDLE * 0.5f, PAGING_HANDLE, PAGING_HANDLE, accent );

	}

}