#include "workshop/menus/menus.h"
#include "workshop/viewing/viewing.h"
#include "workshop/menu_marks/menu_marks.h"
#include "world/assets/assets.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"
#include "workshop/making/making.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/paint/paint.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::shell_menu_names ( const shell& made, stock::list < stock::text >& out ) {

	const char* order [ 9 ] = { "File", "Edit", "Entity", "Component", "Play", "Game", "Git", "Profile", "Window" };
	stock::list < stock::text > found;

	out.clear ( );

	if ( !made.registry )
		return;

	for ( const action_definition& one : made.registry->actions ) {

		int32_t slash = one.menu.find ( "/" );
		stock::text top = slash > 0 ? one.menu.part ( 0, slash ) : stock::text ( );

		if ( !top.empty ( ) && found.find ( top ) < 0 )
			found.push ( top );

	}

	for ( const char* name : order )
		if ( found.find ( stock::text ( name ) ) >= 0 )
			out.push ( stock::text ( name ) );

	for ( const stock::text& name : found )
		if ( out.find ( name ) < 0 )
			out.push ( name );

}

gui::glyph workshop::shell_action_glyph ( const action_definition& one, const stock::text& choice ) {

	const action_mark choices [ ] = {
		{ "cube", gui::glyph::BOX }, { "sphere", gui::glyph::SPHERE }, { "plane", gui::glyph::PLANE }, { "cylinder", gui::glyph::CYLINDER }, { "cone", gui::glyph::CONE }, { "capsule", gui::glyph::CAPSULE }, { "torus", gui::glyph::TORUS }, { "card", gui::glyph::BOX },
		{ "camera", gui::glyph::CAMERA }, { "light", gui::glyph::LIGHT }, { "point_light", gui::glyph::LIGHT }, { "spot_light", gui::glyph::LIGHT }, { "area_light", gui::glyph::LIGHT }, { "system", gui::glyph::SETTINGS }, { "dark", gui::glyph::MOON }, { "light", gui::glyph::LIGHT }
	};

	if ( one.name == "view_show" || one.name == "view_close" || one.name == "view_move" || ( !choice.empty ( ) && ( one.name == "view_detach" || one.name == "view_attach" ) ) ) {

		int32_t view = dock_view_find ( choice.get ( ) );

		return view >= 0 ? shell_view_glyph ( view ) : gui::glyph::BLANK;

	}

	if ( !choice.empty ( ) && one.name != "joint_add" )
		for ( const action_mark& mark : choices )
			if ( choice == mark.name )
				return mark.shape;

	return one.shape;

}

void workshop::shell_menu_entries ( const shell& made, const stock::text& top, stock::list < menu_entry >& out ) {

	out.clear ( );

	if ( !made.registry || !made.at )
		return;

	for ( int32_t i = 0; i < DOCK_VIEWS && top == "Window"; i++ ) {

		const view_row& row = viewing_rows [ i ];
		menu_entry entry;
		int32_t group = DOCK_NONE;
		int32_t index = 0;

		entry.words = stock::text ( row.title );
		entry.group = stock::text ( row.menu );
		entry.keys = stock::text ( dock_where ( made.layout, static_cast < int32_t > ( row.view ), group, index ) ? "Open" : "" );
		entry.line = action_line ( "view_show" ).text ( "view", row.key ).take ( );
		entry.ready = true;
		entry.shape = row.shape;
		out.push ( entry );

	}

	for ( const action_definition& one : made.registry->actions ) {

		int32_t slash = one.menu.find ( "/" );
		int32_t last = one.menu.find_last ( '/' );

		if ( slash <= 0 || one.menu.part ( 0, slash ) != top || one.name == "view_show" || one.name == "view_close" )
			continue;

		stock::text group = last > slash ? one.menu.part ( slash + 1, last - slash - 1 ) : stock::text ( );
		action_line line ( one.name.get ( ) );
		stock::text why;
		bool ready = actions_needs_met ( one, *made.at, why );
		const action_argument* choice = nullptr;
		const action_argument* listed = nullptr;
		int32_t open = 0;

		for ( const action_argument& argument : one.arguments ) {

			if ( argument.listed )
				listed = &argument;

			if ( !argument.required )
				continue;

			if ( argument.kind == argument_kind::ENTITY ) {

				if ( made.selected )
					line.entity ( argument.name.get ( ), made.selected );
				else
					ready = false;

				continue;

			}

			open++;

			if ( argument.kind == argument_kind::CHOICE )
				choice = &argument;

		}

		if ( open == 0 && listed )
			choice = listed;

		if ( choice && open < 2 ) {

			int32_t from = out.count ( );
			bool bare = false;

			for ( const stock::text& value : choice->choices ) {

				menu_entry entry;
				stock::writer words;

				for ( int32_t c = 0; c < value.size ( ); c++ ) {

					char letter = value [ c ] == '_' ? ' ' : value [ c ];

					words.letter ( c == 0 && letter >= 'a' && letter <= 'z' ? static_cast < char > ( letter - 32 ) : letter );

				}

				entry.words = stock::text ( words.get ( ) );
				entry.group = one.menu.part ( slash + 1, one.menu.size ( ) - slash - 1 );

				for ( int32_t i = 0; i < DOCK_VIEWS && choice->name == "view"; i++ )
					if ( value == viewing_rows [ i ].key && viewing_rows [ i ].menu [ 0 ] )
						entry.group = shell_menu_inside ( entry.group, stock::text ( viewing_rows [ i ].menu ) );

				if ( one.run == making_object && making_airy ( value.get ( ) ) )
					entry.group = shell_menu_inside ( entry.group, stock::text ( MAKING_AIRY_MENU ) );

				entry.line = action_line ( line ).text ( choice->name.get ( ), value ).take ( );
				entry.tip = one.description;
				entry.ready = ready;
				entry.shape = shell_action_glyph ( one, value );

				if ( entry.shape == gui::glyph::BLANK || entry.shape == one.shape )
					entry.shape = menu_marks_find ( entry.words.get ( ) );

				bare = bare || entry.shape == gui::glyph::BLANK;
				out.push ( entry );

			}

			for ( int32_t i = from; i < out.count ( ) && bare; i++ )
				out [ i ].shape = gui::glyph::BLANK;

			continue;

		}

		menu_entry entry;

		entry.words = open > 0 ? stock::text ( stock::writer ( ).add ( one.title ).add ( PAINT_DOTS ).get ( ) ) : one.title;
		entry.group = group;
		entry.keys = one.shortcut;
		entry.line = open > 0 ? stock::text ( stock::writer ( ).add ( line.take ( ) ).letter ( ' ' ).get ( ) ) : line.take ( );
		entry.asks = open > 0;
		entry.ready = ready;
		entry.tip = one.description;
		entry.shape = shell_action_glyph ( one, stock::text ( ) );

		if ( entry.shape == gui::glyph::BLANK )
			entry.shape = menu_marks_find ( one.menu.part ( last + 1, one.menu.size ( ) - last - 1 ).get ( ) );

		out.push ( entry );

	}

	if ( !( top == "File" ) )
		return;

	int32_t listed = 0;

	for ( const hub_entry& one : made.hub_entries ) {

		if ( listed >= SHELL_RECENT_MENU )
			break;

		if ( made.at->game && one.path == made.at->game->file )
			continue;

		menu_entry entry;

		listed++;
		entry.words = stock::text ( stock::writer ( ).number ( listed ).add ( "  " ).add ( one.name ).get ( ) );
		entry.line = action_line ( "project_open" ).text ( "path", one.path ).take ( );
		entry.tip = one.place.empty ( ) ? one.path : one.place;
		entry.ready = true;
		entry.shape = one.pinned ? gui::glyph::PIN : gui::glyph::GAME;
		out.push ( entry );

	}

}

void workshop::shell_menu_titles ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > names;

	shell_menu_names ( made, names );

	if ( made.menu >= names.count ( ) )
		made.menu = SHELL_MENU_NONE;

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		int32_t at = ui.nodes.count ( );
		stock::text key ( stock::writer ( ).add ( "menu " ).add ( names [ i ] ).get ( ) );

		if ( gui::menu_title ( ui, key.get ( ), names [ i ].get ( ), made.menu == i ) )
			made.menu = made.menu_before == i ? SHELL_MENU_NONE : i;
		else if ( made.menu != SHELL_MENU_NONE && made.menu != i && ui.nodes [ at ].hovered )
			made.menu = i;

		if ( made.menu == i )
			made.menu_title = ui.nodes [ at ].id;

		made.caption_nodes.push ( at );

	}

}

void workshop::shell_menu_drop ( shell& made ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > names;

	if ( made.menu != made.menu_shown && made.menu_shown != SHELL_MENU_NONE )
		made.menu_path = stock::text ( );

	made.menu_shown = made.menu;

	if ( made.menu == SHELL_MENU_NONE )
		return;

	made.menu_toward = ui.pointer.x > made.menu_pointer;
	made.menu_pointer = ui.pointer.x;
	shell_menu_names ( made, names );

	const gui::node* title = gui::nodes_before ( ui, made.menu_title );

	if ( made.menu >= names.count ( ) || !title )
		return;

	stock::list < menu_entry > entries;

	shell_menu_entries ( made, names [ made.menu ], entries );

	int32_t picked = shell_menu_level ( made, entries, stock::text ( ), title->x, title->x, title->y + title->height + made.look.space_small );

	if ( picked < 0 )
		return;

	made.menu = SHELL_MENU_NONE;
	shell_menu_pick ( made, entries [ picked ] );

}

bool workshop::shell_menu_below ( const menu_entry& one, const stock::text& path, stock::text& child ) {

	int32_t from = path.empty ( ) ? 0 : path.size ( ) + 1;

	child = stock::text ( );

	if ( one.group == path )
		return true;

	if ( !path.empty ( ) && !( one.group.starts ( path.get ( ) ) && one.group [ path.size ( ) ] == '/' ) )
		return false;

	int32_t slash = one.group.find ( "/", from );

	child = one.group.part ( from, ( slash > 0 ? slash : one.group.size ( ) ) - from );

	return true;

}

stock::text workshop::shell_menu_inside ( const stock::text& path, const stock::text& child ) {

	if ( path.empty ( ) )
		return child;

	return stock::writer ( ).add ( path ).letter ( '/' ).add ( child ).take ( );

}

int32_t workshop::shell_menu_level ( shell& made, const stock::list < menu_entry >& entries, const stock::text& path, float left, float x, float top ) {

	gui::context& ui = made.ui;
	stock::list < stock::text > groups;
	stock::text child;
	bool marked = false;
	int32_t rows = 0;
	int32_t picked = -1;

	for ( const menu_entry& one : entries ) {

		if ( !shell_menu_below ( one, path, child ) || ( !child.empty ( ) && groups.find ( child ) >= 0 ) )
			continue;

		marked = marked || !child.empty ( ) || one.shape != gui::glyph::BLANK;

		if ( !child.empty ( ) )
			groups.push ( child );

		rows++;

	}

	bool nested = !path.empty ( );
	bool scrolls = false;
	float edge = made.look.space_small;
	float whole = static_cast < float > ( rows ) * made.look.control_height + edge * 2.0f;

	if ( nested )
		top = stock::max ( edge, stock::min ( top, stock::floor ( ui.height - whole - made.look.space ) ) );

	float tall = shell_list_height ( made, top, rows, edge, scrolls );
	int32_t drop = gui::overlay ( ui, nested ? stock::writer ( ).add ( "menu " ).add ( path ).take ( ).get ( ) : "menu", x, top, 0.0f, tall, gui::tone::RAISED );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ drop ].id );
	float wide = before ? before->width : 0.0f;

	if ( nested && x + wide > ui.width )
		ui.nodes [ drop ].place_x = stock::max ( 0.0f, left - wide );

	ui.nodes [ drop ].padding = edge;
	gui::blocking ( ui, drop );

	int32_t list = gui::scroller ( ui, "entries" );
	bool inside = before && gui::nodes_hit ( ui.pointer, *before );
	bool deeper = made.menu_path != path;
	bool changed = false;
	float beside = 0.0f;
	stock::text opened;

	ui.nodes [ list ].bar_room = scrolls;
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );
	groups.clear ( );

	for ( int32_t step = 0; step < entries.count ( ) * 2; step++ ) {

		int32_t i = step % entries.count ( );
		bool plain = step < entries.count ( );
		const menu_entry& one = entries [ i ];

		if ( !shell_menu_below ( one, path, child ) || child.empty ( ) != plain || ( !plain && groups.find ( child ) >= 0 ) )
			continue;

		int32_t at = ui.nodes.count ( );

		if ( child.empty ( ) ) {

			if ( gui::menu_item ( ui, one.words.get ( ), one.words.get ( ), one.keys.get ( ), one.ready, i ) )
				picked = i;

			if ( marked )
				gui::with_icon ( ui, at, one.shape );

			gui::tip ( ui, at, one.tip.get ( ) );

			continue;

		}

		stock::text within = shell_menu_inside ( path, child );
		bool pressed = gui::menu_item ( ui, child.get ( ), child.get ( ), "", true, i );
		bool open = made.menu_path == within || made.menu_path.starts ( shell_menu_inside ( within, stock::text ( ) ).get ( ) );
		const gui::node* row = gui::nodes_before ( ui, ui.nodes [ at ].id );

		groups.push ( child );
		gui::with_icon ( ui, at, menu_marks_find ( child.get ( ) ) );
		ui.nodes [ at ].leads = true;

		if ( ui.nodes [ at ].hovered && ( pressed || !open ) && ( pressed || !deeper || !made.menu_toward ) ) {

			made.menu_path = within;
			changed = true;
			open = true;

		} else if ( ui.nodes [ at ].hovered && open ) {

			changed = true;

		}

		if ( open ) {

			ui.nodes [ at ].fill = gui::tone::CONTROL_HOVER;
			opened = within;
			beside = row ? row->y - edge : top;

		}

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( inside && deeper && !changed && !made.menu_toward && !gui::nodes_blocked ( ui, drop ) ) {

		made.menu_path = path;

		return picked;

	}

	if ( opened.empty ( ) || !( made.menu_path == opened || made.menu_path.starts ( shell_menu_inside ( opened, stock::text ( ) ).get ( ) ) ) )
		return picked;

	float at_x = ui.nodes [ drop ].place_x;
	int32_t below = shell_menu_level ( made, entries, opened, at_x, at_x + wide, beside );

	return below >= 0 ? below : picked;

}

void workshop::shell_context_menu ( shell& made ) {

	gui::context& ui = made.ui;

	if ( !made.context.open )
		return;

	const world::world* in = shell_world ( made );
	world::entity one = in ? world::scenes_find ( *in, made.context.id ) : world::entity ( );

	if ( !one.valid ( ) || made.play.playing ) {

		made.context.open = false;

		return;

	}

	bool off = world::world_has ( *in, one, in->types.switched_off );
	const char* words [ 6 ] = { "Create child", "Rename", "Move to top", off ? "Turn on" : "Turn off", "Destroy", "Copy link" };
	const char* keys [ 6 ] = { "", "", "", "Alt+Shift+A", "Delete", "" };
	bool ready [ 6 ] = { true, true, world::hierarchy_parent ( *in, one ).valid ( ), true, true, made.at && made.at->game };
	int32_t picked = -1;
	int32_t drop = gui::overlay ( ui, "context", made.context.x, made.context.y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ drop ].padding = made.look.space_small;
	gui::blocking ( ui, drop );
	gui::size ( ui, gui::column ( ui, "least" ), MENU_LEAST_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < 6; i++ )
		if ( gui::menu_item ( ui, words [ i ], words [ i ], keys [ i ], ready [ i ], i ) )
			picked = i;

	gui::end ( ui );

	if ( picked < 0 )
		return;

	uint64_t id = made.context.id;

	made.context.open = false;

	if ( picked == 1 ) {

		made.hierarchy.renaming = id;
		made.hierarchy.rename_focus = true;

		return;

	}

	if ( picked == 0 )
		shell_act ( made, action_line ( "entity_create" ).entity ( "parent", id ) );
	else if ( picked == 2 )
		shell_act ( made, action_line ( "entity_move" ).entity ( "id", id ) );
	else if ( picked == 3 )
		shell_act ( made, action_line ( "entity_turn" ).entity ( "ids", id ) );
	else if ( picked == 5 )
		shell_act ( made, action_line ( "link_copy" ).entity ( "id", id ) );
	else
		shell_act ( made, action_line ( "entity_destroy" ).entity ( "id", id ) );

}

void workshop::shell_menu_pick ( shell& made, const menu_entry& entry ) {

	if ( entry.asks ) {

		made.console_wants = entry.line;
		shell_show ( made, dock_view::CONSOLE );

		return;

	}

	shell_act ( made, entry.line.get ( ) );

}