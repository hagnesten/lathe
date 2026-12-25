#include "workshop/docking/docking.h"
#include "workshop/viewing/viewing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const char* workshop::dock_view_title ( int32_t view ) {

	const view_row* row = viewing_row ( view );

	return row ? row->title : "";

}

const char* workshop::dock_view_key ( int32_t view ) {

	const view_row* row = viewing_row ( view );

	return row ? row->key : "";

}

int32_t workshop::dock_view_find ( const char* key ) {

	if ( !key )
		return DOCK_NONE;

	for ( int32_t view = 0; view < DOCK_VIEWS; view++ )
		if ( stock::equal ( key, dock_view_key ( view ) ) )
			return view;

	return DOCK_NONE;

}

const char* workshop::dock_side_key ( dock_side side ) {

	const char* keys [ 5 ] = { "middle", "left", "right", "top", "bottom" };
	int32_t at = static_cast < int32_t > ( side );

	return at >= 0 && at < 5 ? keys [ at ] : "";

}

bool workshop::dock_side_find ( const char* key, dock_side& out ) {

	for ( int32_t at = 0; at < 5; at++ ) {

		if ( key && stock::equal ( key, dock_side_key ( static_cast < dock_side > ( at ) ) ) ) {

			out = static_cast < dock_side > ( at );

			return true;

		}

	}

	return false;

}

int32_t workshop::dock_add ( dock_layout& layout, const dock_part& part ) {

	for ( int32_t at = 0; at < layout.parts.count ( ); at++ ) {

		if ( !layout.parts [ at ].used ) {

			layout.parts [ at ] = part;
			layout.parts [ at ].used = true;

			return at;

		}

	}

	layout.parts.push ( part );
	layout.parts.back ( ).used = true;

	return layout.parts.count ( ) - 1;

}

int32_t workshop::dock_group ( dock_layout& layout, const int32_t* views, int32_t count, int32_t shown ) {

	dock_part made;

	for ( int32_t i = 0; i < count; i++ )
		made.views.push ( views [ i ] );

	made.shown = shown;

	return dock_add ( layout, made );

}

int32_t workshop::dock_split ( dock_layout& layout, bool across, bool keep_second, float size, int32_t first, int32_t second ) {

	dock_part made;

	made.split = true;
	made.across = across;
	made.keep_second = keep_second;
	made.size = size;
	made.first = first;
	made.second = second;

	int32_t at = dock_add ( layout, made );

	layout.parts [ first ].parent = at;
	layout.parts [ second ].parent = at;

	return at;

}

void workshop::dock_workspace_2d ( dock_layout& layout ) {

	int32_t side [ 1 ] = { static_cast < int32_t > ( dock_view::HIERARCHY ) };
	int32_t middle [ 4 ] = { static_cast < int32_t > ( dock_view::SCENE ), static_cast < int32_t > ( dock_view::GAME ), static_cast < int32_t > ( dock_view::CODE ), static_cast < int32_t > ( dock_view::SHIP ) };
	int32_t below [ 6 ] = { static_cast < int32_t > ( dock_view::CONTENT ), static_cast < int32_t > ( dock_view::CONSOLE ), static_cast < int32_t > ( dock_view::LOG ), static_cast < int32_t > ( dock_view::ANIMATION ), static_cast < int32_t > ( dock_view::ERRORS ), static_cast < int32_t > ( dock_view::OUTPUT ) };
	int32_t inspector [ 1 ] = { static_cast < int32_t > ( dock_view::INSPECTOR ) };

	layout = dock_layout ( );
	layout.name = stock::text ( "2D" );

	int32_t left = dock_group ( layout, side, 1, 0 );
	int32_t views = dock_group ( layout, middle, 4, 0 );
	int32_t bottom = dock_group ( layout, below, 6, 0 );
	int32_t right = dock_group ( layout, inspector, 1, 0 );
	int32_t stacked = dock_split ( layout, false, true, 260.0f, views, bottom );
	int32_t rest = dock_split ( layout, true, true, 420.0f, stacked, right );

	layout.root = dock_split ( layout, true, false, 280.0f, left, rest );

}

void workshop::dock_workspace_code ( dock_layout& layout ) {

	int32_t side [ 1 ] = { static_cast < int32_t > ( dock_view::HIERARCHY ) };
	int32_t middle [ 3 ] = { static_cast < int32_t > ( dock_view::CODE ), static_cast < int32_t > ( dock_view::SCENE ), static_cast < int32_t > ( dock_view::GAME ) };
	int32_t below [ 6 ] = { static_cast < int32_t > ( dock_view::ERRORS ), static_cast < int32_t > ( dock_view::OUTPUT ), static_cast < int32_t > ( dock_view::CONSOLE ), static_cast < int32_t > ( dock_view::LOG ), static_cast < int32_t > ( dock_view::SHIP ), static_cast < int32_t > ( dock_view::CONTENT ) };
	int32_t inspector [ 2 ] = { static_cast < int32_t > ( dock_view::INSPECTOR ), static_cast < int32_t > ( dock_view::CHANGES ) };

	layout = dock_layout ( );
	layout.name = stock::text ( "Code" );

	int32_t left = dock_group ( layout, side, 1, 0 );
	int32_t views = dock_group ( layout, middle, 3, 0 );
	int32_t console = dock_group ( layout, below, 6, 0 );
	int32_t right = dock_group ( layout, inspector, 2, 0 );
	int32_t stacked = dock_split ( layout, false, true, 300.0f, views, console );
	int32_t rest = dock_split ( layout, true, true, 360.0f, stacked, right );

	layout.root = dock_split ( layout, true, false, 240.0f, left, rest );

}

void workshop::dock_workspace_profile ( dock_layout& layout ) {

	int32_t side [ 1 ] = { static_cast < int32_t > ( dock_view::HIERARCHY ) };
	int32_t middle [ 2 ] = { static_cast < int32_t > ( dock_view::GAME ), static_cast < int32_t > ( dock_view::SCENE ) };
	int32_t below [ 2 ] = { static_cast < int32_t > ( dock_view::PROFILER ), static_cast < int32_t > ( dock_view::CONSOLE ) };
	int32_t inspector [ 1 ] = { static_cast < int32_t > ( dock_view::INSPECTOR ) };

	layout = dock_layout ( );
	layout.name = stock::text ( "Profile" );

	int32_t left = dock_group ( layout, side, 1, 0 );
	int32_t views = dock_group ( layout, middle, 2, 0 );
	int32_t bottom = dock_group ( layout, below, 2, 0 );
	int32_t right = dock_group ( layout, inspector, 1, 0 );
	int32_t stacked = dock_split ( layout, false, true, 600.0f, views, bottom );
	int32_t rest = dock_split ( layout, true, true, 340.0f, stacked, right );

	layout.root = dock_split ( layout, true, false, 240.0f, left, rest );

}

void workshop::dock_workspace_3d ( dock_layout& layout ) {

	int32_t side [ 1 ] = { static_cast < int32_t > ( dock_view::HIERARCHY ) };
	int32_t middle [ 4 ] = { static_cast < int32_t > ( dock_view::SCENE ), static_cast < int32_t > ( dock_view::GAME ), static_cast < int32_t > ( dock_view::MATERIAL ), static_cast < int32_t > ( dock_view::CODE ) };
	int32_t below [ 4 ] = { static_cast < int32_t > ( dock_view::CONTENT ), static_cast < int32_t > ( dock_view::CONSOLE ), static_cast < int32_t > ( dock_view::LOG ), static_cast < int32_t > ( dock_view::ERRORS ) };
	int32_t inspector [ 1 ] = { static_cast < int32_t > ( dock_view::INSPECTOR ) };

	layout = dock_layout ( );
	layout.name = stock::text ( "3D" );

	int32_t left = dock_group ( layout, side, 1, 0 );
	int32_t views = dock_group ( layout, middle, 4, 0 );
	int32_t bottom = dock_group ( layout, below, 4, 0 );
	int32_t right = dock_group ( layout, inspector, 1, 0 );
	int32_t under = dock_split ( layout, false, true, 220.0f, views, bottom );
	int32_t rest = dock_split ( layout, true, true, 380.0f, under, right );

	layout.root = dock_split ( layout, true, false, 260.0f, left, rest );

}

void workshop::dock_workspace_animate ( dock_layout& layout ) {

	int32_t side [ 1 ] = { static_cast < int32_t > ( dock_view::HIERARCHY ) };
	int32_t middle [ 3 ] = { static_cast < int32_t > ( dock_view::SCENE ), static_cast < int32_t > ( dock_view::GAME ), static_cast < int32_t > ( dock_view::MACHINE ) };
	int32_t below [ 3 ] = { static_cast < int32_t > ( dock_view::ANIMATION ), static_cast < int32_t > ( dock_view::CONTENT ), static_cast < int32_t > ( dock_view::CONSOLE ) };
	int32_t inspector [ 1 ] = { static_cast < int32_t > ( dock_view::INSPECTOR ) };

	layout = dock_layout ( );
	layout.name = stock::text ( "Animate" );

	int32_t left = dock_group ( layout, side, 1, 0 );
	int32_t views = dock_group ( layout, middle, 3, 0 );
	int32_t bottom = dock_group ( layout, below, 3, 0 );
	int32_t right = dock_group ( layout, inspector, 1, 0 );
	int32_t under = dock_split ( layout, false, true, 400.0f, views, bottom );
	int32_t rest = dock_split ( layout, true, true, 340.0f, under, right );

	layout.root = dock_split ( layout, true, false, 240.0f, left, rest );

}

void workshop::dock_workspace_interface ( dock_layout& layout ) {

	int32_t middle [ 3 ] = { static_cast < int32_t > ( dock_view::INTERFACE ), static_cast < int32_t > ( dock_view::GAME ), static_cast < int32_t > ( dock_view::SCENE ) };
	int32_t below [ 4 ] = { static_cast < int32_t > ( dock_view::CONTENT ), static_cast < int32_t > ( dock_view::HIERARCHY ), static_cast < int32_t > ( dock_view::CONSOLE ), static_cast < int32_t > ( dock_view::ERRORS ) };
	int32_t inspector [ 1 ] = { static_cast < int32_t > ( dock_view::INSPECTOR ) };

	layout = dock_layout ( );
	layout.name = stock::text ( "Interface" );

	int32_t views = dock_group ( layout, middle, 3, 0 );
	int32_t bottom = dock_group ( layout, below, 4, 0 );
	int32_t right = dock_group ( layout, inspector, 1, 0 );
	int32_t under = dock_split ( layout, false, true, 220.0f, views, bottom );

	layout.root = dock_split ( layout, true, true, 360.0f, under, right );

}

const workshop::dock_workspace workshop::dock_workspaces [ DOCK_WORKSPACES ] = {
	{ "2D", dock_workspace_2d },
	{ "3D", dock_workspace_3d },
	{ "Animate", dock_workspace_animate },
	{ "Interface", dock_workspace_interface },
	{ "Code", dock_workspace_code },
	{ "Profile", dock_workspace_profile }
};

bool workshop::dock_workspace_builtin ( const char* name, dock_layout& layout ) {

	for ( const dock_workspace& one : dock_workspaces ) {

		if ( name && stock::equal ( name, one.name ) ) {

			one.build ( layout );

			return true;

		}

	}

	return false;

}

stock::text workshop::dock_workspace_names ( const char* last ) {

	stock::writer out;

	for ( int32_t i = 0; i < DOCK_WORKSPACES; i++ )
		out.add ( i == 0 ? "" : i + 1 < DOCK_WORKSPACES ? ", " : last ).add ( dock_workspaces [ i ].name );

	return out.take ( );

}

bool workshop::dock_where ( const dock_layout& layout, int32_t view, int32_t& group, int32_t& index ) {

	for ( int32_t at = 0; at < layout.parts.count ( ); at++ ) {

		const dock_part& part = layout.parts [ at ];

		if ( !part.used || part.split )
			continue;

		int32_t found = part.views.find ( view );

		if ( found >= 0 ) {

			group = at;
			index = found;

			return true;

		}

	}

	return false;

}

bool workshop::dock_is_shown ( const dock_layout& layout, int32_t view ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	return dock_where ( layout, view, group, index ) && layout.parts [ group ].shown == index;

}

int32_t workshop::dock_shown ( const dock_layout& layout, int32_t group ) {

	if ( group < 0 || group >= layout.parts.count ( ) )
		return DOCK_NONE;

	const dock_part& part = layout.parts [ group ];

	if ( !part.used || part.split || part.views.empty ( ) )
		return DOCK_NONE;

	return part.views [ stock::clamp ( part.shown, 0, part.views.count ( ) - 1 ) ];

}

int32_t workshop::dock_open_count ( const dock_layout& layout ) {

	int32_t count = 0;

	for ( const dock_part& part : layout.parts )
		if ( part.used && !part.split )
			count += part.views.count ( );

	return count;

}

bool workshop::dock_where_main ( const dock_layout& layout, dock_view view, int32_t& group ) {

	int32_t index = 0;

	return dock_where ( layout, static_cast < int32_t > ( view ), group, index ) && dock_window_of ( layout, group ) == DOCK_NONE;

}

void workshop::dock_show ( dock_layout& layout, int32_t view ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( view < 0 || view >= DOCK_VIEWS )
		return;

	if ( dock_where ( layout, view, group, index ) ) {

		layout.parts [ group ].shown = index;

		return;

	}

	view_home home = viewing_rows [ view ].home;
	bool beside = false;

	if ( home == view_home::BELOW )
		beside = dock_where_main ( layout, dock_view::ERRORS, group ) || dock_where_main ( layout, dock_view::CONSOLE, group ) || dock_where_main ( layout, dock_view::CONTENT, group );
	else if ( home == view_home::LEFT )
		beside = dock_where_main ( layout, dock_view::HIERARCHY, group );
	else if ( home == view_home::RIGHT )
		beside = dock_where_main ( layout, dock_view::INSPECTOR, group );

	if ( !beside && !dock_where_main ( layout, dock_view::SCENE, group ) ) {

		group = DOCK_NONE;

		for ( int32_t at = 0; at < layout.parts.count ( ) && group == DOCK_NONE; at++ )
			if ( layout.parts [ at ].used && !layout.parts [ at ].split && dock_window_of ( layout, at ) == DOCK_NONE )
				group = at;

	}

	if ( group == DOCK_NONE ) {

		layout.root = dock_group ( layout, &view, 1, 0 );

		return;

	}

	layout.parts [ group ].views.push ( view );
	layout.parts [ group ].shown = layout.parts [ group ].views.count ( ) - 1;

}

bool workshop::dock_move ( dock_layout& layout, int32_t view, int32_t target, dock_side side, stock::text& why ) {

	if ( view < 0 || view >= DOCK_VIEWS ) {

		why = stock::text ( "there is no such view" );

		return false;

	}

	if ( target < 0 || target >= layout.parts.count ( ) || !layout.parts [ target ].used || layout.parts [ target ].split ) {

		why = stock::text ( "there is no such group of views to dock into" );

		return false;

	}

	int32_t from = DOCK_NONE;
	int32_t index = 0;
	bool open = dock_where ( layout, view, from, index );

	if ( open && from == target && side == dock_side::MIDDLE ) {

		layout.parts [ target ].shown = index;

		return true;

	}

	if ( open && from == target && layout.parts [ from ].views.count ( ) == 1 ) {

		why = stock::text ( "a view alone in its group cannot be docked beside itself" );

		return false;

	}

	if ( open )
		dock_take ( layout, view );

	if ( side == dock_side::MIDDLE ) {

		layout.parts [ target ].views.push ( view );
		layout.parts [ target ].shown = layout.parts [ target ].views.count ( ) - 1;

		return true;

	}

	bool before = side == dock_side::LEFT || side == dock_side::TOP;
	int32_t parent = layout.parts [ target ].parent;
	int32_t fresh = dock_group ( layout, &view, 1, 0 );
	int32_t made = dock_split ( layout, side == dock_side::LEFT || side == dock_side::RIGHT, !before, DOCK_NEW_SIZE, before ? fresh : target, before ? target : fresh );

	layout.parts [ made ].parent = parent;

	if ( parent == DOCK_NONE )
		dock_root_change ( layout, target, made );
	else if ( layout.parts [ parent ].first == target )
		layout.parts [ parent ].first = made;
	else
		layout.parts [ parent ].second = made;

	return true;

}

bool workshop::dock_detach ( dock_layout& layout, int32_t view, const dock_box& place, stock::text& why ) {

	int32_t from = DOCK_NONE;
	int32_t index = 0;

	if ( view < 0 || view >= DOCK_VIEWS ) {

		why = stock::text ( "there is no such view" );

		return false;

	}

	bool open = dock_where ( layout, view, from, index );
	int32_t window = open ? dock_window_of ( layout, from ) : DOCK_NONE;
	bool alone = open && layout.parts [ from ].parent == DOCK_NONE && layout.parts [ from ].views.count ( ) == 1;

	if ( alone && window != DOCK_NONE ) {

		dock_place_window ( layout, window, place );

		return true;

	}

	if ( alone ) {

		why = stock::text ( "the main window keeps its last view" );

		return false;

	}

	if ( layout.windows.count ( ) >= DOCK_WINDOWS_MOST ) {

		why = stock::text ( "eight windows are open already; dock one of them first" );

		return false;

	}

	uint32_t key = 1;

	for ( const dock_window& one : layout.windows )
		key = stock::max ( key, one.key + 1 );

	if ( open )
		dock_take ( layout, view );

	dock_window made;

	made.root = dock_group ( layout, &view, 1, 0 );
	made.key = key;
	layout.windows.push ( made );
	dock_place_window ( layout, layout.windows.count ( ) - 1, place );

	return true;

}

bool workshop::dock_attach ( dock_layout& layout, int32_t window, stock::text& why ) {

	if ( window < 0 || window >= layout.windows.count ( ) ) {

		why = stock::text ( "there is no such window" );

		return false;

	}

	stock::list < int32_t > views;
	int32_t shown = DOCK_NONE;

	for ( int32_t at = 0; at < layout.parts.count ( ); at++ ) {

		if ( !layout.parts [ at ].used || layout.parts [ at ].split || dock_window_of ( layout, at ) != window )
			continue;

		shown = shown == DOCK_NONE ? dock_shown ( layout, at ) : shown;

		for ( int32_t view : layout.parts [ at ].views )
			views.push ( view );

	}

	for ( int32_t view : views )
		dock_take ( layout, view );

	for ( int32_t view : views )
		dock_show ( layout, view );

	dock_show ( layout, shown );

	return true;

}

void workshop::dock_place_window ( dock_layout& layout, int32_t window, const dock_box& place ) {

	if ( window < 0 || window >= layout.windows.count ( ) )
		return;

	dock_box& kept = layout.windows [ window ].place;

	kept.x = stock::round ( stock::clamp ( place.x, -DOCK_PLACE_MOST, DOCK_PLACE_MOST ) );
	kept.y = stock::round ( stock::clamp ( place.y, -DOCK_PLACE_MOST, DOCK_PLACE_MOST ) );
	kept.width = stock::round ( stock::clamp ( place.width, DOCK_WINDOW_LEAST, DOCK_MOST ) );
	kept.height = stock::round ( stock::clamp ( place.height, DOCK_WINDOW_LEAST, DOCK_MOST ) );

}

void workshop::dock_root_change ( dock_layout& layout, int32_t from, int32_t to ) {

	if ( layout.root == from ) {

		layout.root = to;

		if ( to == DOCK_NONE && !layout.windows.empty ( ) ) {

			layout.root = layout.windows [ 0 ].root;
			layout.windows.remove ( 0 );

		}

		return;

	}

	for ( int32_t i = 0; i < layout.windows.count ( ); i++ ) {

		if ( layout.windows [ i ].root != from )
			continue;

		layout.windows [ i ].root = to;

		if ( to == DOCK_NONE )
			layout.windows.remove ( i );

		return;

	}

}

int32_t workshop::dock_window_of ( const dock_layout& layout, int32_t part ) {

	int32_t top = part;

	while ( top >= 0 && top < layout.parts.count ( ) && layout.parts [ top ].parent != DOCK_NONE )
		top = layout.parts [ top ].parent;

	for ( int32_t i = 0; i < layout.windows.count ( ); i++ )
		if ( layout.windows [ i ].root == top )
			return i;

	return DOCK_NONE;

}

bool workshop::dock_close ( dock_layout& layout, int32_t view, stock::text& why ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( !dock_where ( layout, view, group, index ) )
		return true;

	if ( dock_open_count ( layout ) <= 1 ) {

		why = stock::text ( "the last open view stays open" );

		return false;

	}

	dock_take ( layout, view );

	return true;

}

void workshop::dock_take ( dock_layout& layout, int32_t view ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( !dock_where ( layout, view, group, index ) )
		return;

	dock_part& part = layout.parts [ group ];

	part.views.remove ( index );

	if ( index < part.shown || part.shown >= part.views.count ( ) )
		part.shown = stock::max ( 0, part.shown - 1 );

	if ( part.views.empty ( ) )
		dock_drop ( layout, group );

}

void workshop::dock_drop ( dock_layout& layout, int32_t group ) {

	int32_t parent = layout.parts [ group ].parent;

	layout.parts [ group ] = dock_part ( );
	layout.parts [ group ].used = false;

	if ( parent == DOCK_NONE ) {

		dock_root_change ( layout, group, DOCK_NONE );

		return;

	}

	int32_t other = layout.parts [ parent ].first == group ? layout.parts [ parent ].second : layout.parts [ parent ].first;
	int32_t grand = layout.parts [ parent ].parent;

	layout.parts [ other ].parent = grand;
	layout.parts [ parent ] = dock_part ( );
	layout.parts [ parent ].used = false;

	if ( grand == DOCK_NONE )
		dock_root_change ( layout, parent, other );
	else if ( layout.parts [ grand ].first == parent )
		layout.parts [ grand ].first = other;
	else
		layout.parts [ grand ].second = other;

}

void workshop::dock_resize ( dock_layout& layout, int32_t split, float size ) {

	if ( split < 0 || split >= layout.parts.count ( ) || !layout.parts [ split ].used || !layout.parts [ split ].split )
		return;

	layout.parts [ split ].size = stock::round ( stock::clamp ( size, DOCK_LEAST, DOCK_MOST ) );

}

void workshop::dock_write ( const dock_layout& layout, stock::lines_writer& out ) {

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "workspace" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );
	stock::lines_word ( out, "name" );
	stock::lines_text ( out, layout.name.get ( ), layout.name.size ( ) );
	stock::lines_end ( out );

	if ( layout.root != DOCK_NONE )
		dock_write_part ( layout, layout.root, out );

	for ( const dock_window& one : layout.windows ) {

		const float numbers [ 4 ] = { one.place.x, one.place.y, one.place.width, one.place.height };

		stock::lines_word ( out, "window" );

		for ( float number : numbers )
			stock::lines_integer ( out, stock::round_to_int64 ( static_cast < double > ( number ) ) );

		stock::lines_end ( out );
		dock_write_part ( layout, one.root, out );

	}

}

void workshop::dock_write_part ( const dock_layout& layout, int32_t at, stock::lines_writer& out ) {

	const dock_part& part = layout.parts [ at ];

	if ( part.split ) {

		stock::lines_word ( out, "split" );
		stock::lines_word ( out, part.across ? "across" : "stacked" );
		stock::lines_word ( out, part.keep_second ? "second" : "first" );
		stock::lines_integer ( out, stock::round_to_int64 ( static_cast < double > ( part.size ) ) );
		stock::lines_end ( out );
		dock_write_part ( layout, part.first, out );
		dock_write_part ( layout, part.second, out );

		return;

	}

	stock::lines_word ( out, "group" );
	stock::lines_integer ( out, part.shown );

	for ( int32_t view : part.views )
		stock::lines_word ( out, dock_view_key ( view ) );

	stock::lines_end ( out );

}

bool workshop::dock_read ( const char* letters, int32_t size, dock_layout& out, stock::text& why ) {

	stock::lines_document document;
	bool seen [ DOCK_VIEWS ] = { };

	out = dock_layout ( );

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = document.problem;

		return false;

	}

	if ( stock::lines_count ( document ) < 3 || !stock::lines_heads ( document, "workspace" ) || stock::lines_version ( document ) != 1 ) {

		why = stock::text ( "not a lathe workspace 1 file" );

		return false;

	}

	const stock::lines_token* name = stock::lines_token_at ( document, 1, 1 );

	if ( !stock::lines_word_is ( document, 1, 0, "name" ) || !name || name->kind != stock::lines_kind::TEXT || name->text_size == 0 ) {

		why = stock::text ( "line 2 must name the workspace" );

		return false;

	}

	out.name = stock::text ( stock::lines_letters ( document, name ), name->text_size );

	int32_t line = 2;

	out.root = dock_read_part ( document, line, out, DOCK_NONE, 0, seen, why );

	if ( out.root == DOCK_NONE )
		return false;

	while ( line < stock::lines_count ( document ) )
		if ( !dock_read_window ( document, line, out, seen, why ) )
			return false;

	return true;

}

bool workshop::dock_read_window ( const stock::lines_document& document, int32_t& line, dock_layout& out, bool* seen, stock::text& why ) {

	float numbers [ 4 ] = { };

	if ( !stock::lines_word_is ( document, line, 0, "window" ) ) {

		why = stock::text ( "lines after the last group" );

		return false;

	}

	bool fine = stock::lines_tokens ( document, line ) == 5 && out.windows.count ( ) < DOCK_WINDOWS_MOST;

	for ( int32_t i = 0; i < 4 && fine; i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( document, line, i + 1 );

		fine = one && one->kind == stock::lines_kind::NUMBER && one->number >= -DOCK_PLACE_MOST && one->number <= DOCK_PLACE_MOST;
		numbers [ i ] = fine ? static_cast < float > ( one->number ) : 0.0f;

	}

	if ( !fine ) {

		why = stock::text ( "a window is written window x y width height, eight at most" );

		return false;

	}

	line++;

	dock_window made;

	made.root = dock_read_part ( document, line, out, DOCK_NONE, 0, seen, why );
	made.key = static_cast < uint32_t > ( out.windows.count ( ) + 1 );

	if ( made.root == DOCK_NONE )
		return false;

	out.windows.push ( made );
	dock_place_window ( out, out.windows.count ( ) - 1, { numbers [ 0 ], numbers [ 1 ], numbers [ 2 ], numbers [ 3 ] } );

	return true;

}

int32_t workshop::dock_read_part ( const stock::lines_document& document, int32_t& line, dock_layout& out, int32_t parent, int32_t depth, bool* seen, stock::text& why ) {

	if ( depth > DOCK_DEPTH_MOST || line >= stock::lines_count ( document ) ) {

		why = stock::text ( depth > DOCK_DEPTH_MOST ? "the splits are nested too deep" : "a split is missing a side" );

		return DOCK_NONE;

	}

	int32_t here = line++;

	if ( stock::lines_word_is ( document, here, 0, "split" ) ) {

		const stock::lines_token* size = stock::lines_token_at ( document, here, 3 );
		bool across = stock::lines_word_is ( document, here, 1, "across" );
		bool keep_second = stock::lines_word_is ( document, here, 2, "second" );

		if ( stock::lines_tokens ( document, here ) != 4 || ( !across && !stock::lines_word_is ( document, here, 1, "stacked" ) ) || ( !keep_second && !stock::lines_word_is ( document, here, 2, "first" ) ) || !size || size->kind != stock::lines_kind::NUMBER || size->number < DOCK_LEAST || size->number > DOCK_MOST ) {

			why = stock::text ( "a split is written split across|stacked first|second size" );

			return DOCK_NONE;

		}

		dock_part made;

		made.split = true;
		made.across = across;
		made.keep_second = keep_second;
		made.size = static_cast < float > ( size->number );
		made.parent = parent;

		int32_t at = dock_add ( out, made );
		int32_t first = dock_read_part ( document, line, out, at, depth + 1, seen, why );

		if ( first == DOCK_NONE )
			return DOCK_NONE;

		int32_t second = dock_read_part ( document, line, out, at, depth + 1, seen, why );

		if ( second == DOCK_NONE )
			return DOCK_NONE;

		out.parts [ at ].first = first;
		out.parts [ at ].second = second;

		return at;

	}

	const stock::lines_token* shown = stock::lines_token_at ( document, here, 1 );
	int32_t count = stock::lines_tokens ( document, here ) - 2;

	if ( !stock::lines_word_is ( document, here, 0, "group" ) || !shown || !shown->whole || count < 1 || shown->integer < 0 || shown->integer >= count ) {

		why = stock::text ( "a group is written group shown view..." );

		return DOCK_NONE;

	}

	dock_part made;

	made.parent = parent;
	made.shown = static_cast < int32_t > ( shown->integer );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t view = DOCK_NONE;

		for ( int32_t known = 0; known < DOCK_VIEWS && view == DOCK_NONE; known++ )
			if ( stock::lines_word_is ( document, here, i + 2, dock_view_key ( known ) ) )
				view = known;

		if ( view == DOCK_NONE || seen [ view ] ) {

			why = stock::text ( view == DOCK_NONE ? "a group names a view that does not exist" : "a view is in two groups" );

			return DOCK_NONE;

		}

		seen [ view ] = true;
		made.views.push ( view );

	}

	return dock_add ( out, made );

}

workshop::dock_side workshop::dock_side_at ( const dock_box& box, float head, float x, float y ) {

	if ( box.width <= 0.0f || box.height <= 0.0f || y < box.y + head )
		return dock_side::MIDDLE;

	float across = ( x - box.x ) / box.width;
	float down = ( y - box.y - head ) / stock::max ( 1.0f, box.height - head );
	float edges [ 4 ] = { across, 1.0f - across, down, 1.0f - down };
	dock_side sides [ 4 ] = { dock_side::LEFT, dock_side::RIGHT, dock_side::TOP, dock_side::BOTTOM };
	int32_t nearest = 0;

	for ( int32_t i = 1; i < 4; i++ )
		if ( edges [ i ] < edges [ nearest ] )
			nearest = i;

	return edges [ nearest ] < DOCK_EDGE ? sides [ nearest ] : dock_side::MIDDLE;

}

workshop::dock_box workshop::dock_drop_box ( const dock_box& box, dock_side side ) {

	dock_box made = box;
	float half_width = stock::round ( box.width * 0.5f );
	float half_height = stock::round ( box.height * 0.5f );

	if ( side == dock_side::LEFT || side == dock_side::RIGHT )
		made.width = half_width;

	if ( side == dock_side::RIGHT )
		made.x = box.x + box.width - half_width;

	if ( side == dock_side::TOP || side == dock_side::BOTTOM )
		made.height = half_height;

	if ( side == dock_side::BOTTOM )
		made.y = box.y + box.height - half_height;

	return made;

}

bool workshop::dock_box_hit ( const dock_box& box, float x, float y ) {

	return x >= box.x && y >= box.y && x < box.x + box.width && y < box.y + box.height;

}

bool workshop::dock_same ( const dock_layout& one, const dock_layout& other ) {

	if ( one.name != other.name || ( one.root == DOCK_NONE ) != ( other.root == DOCK_NONE ) )
		return false;

	if ( one.windows.count ( ) != other.windows.count ( ) )
		return false;

	for ( int32_t i = 0; i < one.windows.count ( ); i++ ) {

		const dock_box& a = one.windows [ i ].place;
		const dock_box& b = other.windows [ i ].place;

		if ( a.x != b.x || a.y != b.y || a.width != b.width || a.height != b.height || !dock_same_part ( one, one.windows [ i ].root, other, other.windows [ i ].root ) )
			return false;

	}

	return one.root == DOCK_NONE || dock_same_part ( one, one.root, other, other.root );

}

bool workshop::dock_same_part ( const dock_layout& one, int32_t at, const dock_layout& other, int32_t other_at ) {

	const dock_part& a = one.parts [ at ];
	const dock_part& b = other.parts [ other_at ];

	if ( a.split != b.split )
		return false;

	if ( a.split )
		return a.across == b.across && a.keep_second == b.keep_second && a.size == b.size && dock_same_part ( one, a.first, other, b.first ) && dock_same_part ( one, a.second, other, b.second );

	if ( a.shown != b.shown || a.views.count ( ) != b.views.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.views.count ( ); i++ )
		if ( a.views [ i ] != b.views [ i ] )
			return false;

	return true;

}