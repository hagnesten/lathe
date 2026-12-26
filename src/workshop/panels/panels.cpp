#include "workshop/panels/panels.h"
#include "workshop/viewing/viewing.h"
#include "workshop/views/tabbing/tabbing.h"
#include "tools/profiler/marks/marks.h"
#include "world/assets/assets.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/grip/grip.h"
#include "gui/widgets/icon/icon.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t workshop::shell_dock ( shell& made, int32_t part, int32_t depth ) {

	gui::context& ui = made.ui;
	dock_part here = made.layout.parts [ part ];

	if ( !here.split )
		return shell_group ( made, part );

	stock::writer key;

	key.add ( "part " ).number ( part );

	int32_t box = here.across ? gui::row ( ui, key.get ( ) ) : gui::column ( ui, key.get ( ) );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float room = before ? ( here.across ? before->width : before->height ) - made.look.space_small - DOCK_LEAST : DOCK_MOST;
	float total = room + DOCK_LEAST;
	float wanted = depth <= 1 && total - here.size < DOCK_LEAST * SHELL_MIDDLE_LEAST ? stock::max ( DOCK_LEAST, total - DOCK_LEAST * SHELL_MIDDLE_LEAST ) : here.size;
	float kept = stock::max ( 0.0f, stock::min ( wanted, room ) );
	int32_t first = shell_dock ( made, here.first, depth + 1 );
	int32_t grip = ui.nodes.count ( );
	bool dragged = gui::grip ( ui, "grip", here.across );

	if ( ( ui.nodes [ grip ].hovered && made.dragging.view == DOCK_NONE ) || dragged )
		made.cursor = here.across ? SHELL_CURSOR_ACROSS : SHELL_CURSOR_DOWN;

	int32_t second = shell_dock ( made, here.second, depth + 1 );
	int32_t fixed = here.keep_second ? second : first;

	gui::grow ( ui, here.keep_second ? first : second, 1.0f );
	gui::size ( ui, fixed, here.across ? kept : 0.0f, here.across ? 0.0f : kept );

	if ( dragged && before ) {

		float pointer = here.across ? ui.pointer.x : ui.pointer.y;
		float start = here.across ? before->x : before->y;
		float length = here.across ? before->width : before->height;
		float half = made.look.space_small * 0.5f;

		retracing_size ( made.layout_past, made.layout, ui.frame );
		dock_resize ( made.layout, part, here.keep_second ? start + length - pointer - half : pointer - start - half );

	}

	gui::end ( ui );

	return box;

}

int32_t workshop::shell_group ( shell& made, int32_t group ) {

	gui::context& ui = made.ui;
	stock::writer key;

	key.add ( "part " ).number ( group );

	int32_t box = gui::column ( ui, key.get ( ) );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool started = ui.pointer.down && !ui.was_down;
	stock::list < int32_t > views = made.layout.parts [ group ].views;
	int32_t shown = dock_shown ( made.layout, group );
	dock_place place;

	place.group = group;
	place.node = box;
	made.building.push ( place );

	if ( started && before && gui::nodes_hit ( ui.pointer, *before ) )
		made.marked = group;

	int32_t strip = gui::row ( ui, "tabs", made.look.space_small );
	stock::list < int32_t > tabs;

	for ( int32_t view : views ) {

		stock::writer title;
		bool front = view == shown;
		int32_t holder = front ? gui::row ( ui, "front tab", 0.0f ) : NODES_NONE;
		int32_t at = ui.nodes.count ( );

		tabs.push ( at );

		title.add ( dock_view_title ( view ) );

		if ( view == static_cast < int32_t > ( dock_view::CODE ) && made.errors.problems.errors > 0 )
			title.add ( " (" ).number ( made.errors.problems.errors ).letter ( ')' );

		if ( gui::tab ( ui, dock_view_key ( view ), title.get ( ), view == shown, group == made.marked ) )
			dock_show ( made.layout, view );

		gui::with_icon ( ui, at, shell_view_glyph ( view ) );

		if ( made.tutoring.active && made.tutoring.at < made.tutoring.running.steps.count ( ) && dock_view_find ( made.tutoring.running.steps [ made.tutoring.at ].view.get ( ) ) == view ) {

			ui.nodes [ at ].ink = gui::tone::MARK;
			ui.nodes [ at ].fill = gui::tone::ACCENT_SOFT;

		}

		if ( started && ui.nodes [ at ].hovered ) {

			made.dragging = dock_drag ( );
			made.dragging.view = view;
			made.dragging.from_x = ui.pointer.x;
			made.dragging.from_y = ui.pointer.y;

		}

		views_tabbing_pressed ( made, group, view, at );

		if ( !front )
			continue;

		if ( views_tabbing_close ( made, view ) )
			made.tabbing.closing = view;

		gui::align ( ui, holder, gui::node_align::CENTER );
		ui.nodes [ holder ].fill = gui::tone::PANEL;
		ui.nodes [ holder ].radius = made.look.radius;
		ui.nodes [ holder ].top_rounded = true;
		ui.nodes [ holder ].shrink = 1.0f;
		gui::end ( ui );

	}

	views_tabbing_more ( made, group );
	shell_tabs_fit ( made, group, strip, tabs, views, shown );
	gui::end ( ui );
	shell_view ( made, shown );
	gui::end ( ui );

	return box;

}

void workshop::shell_tabs_fit ( shell& made, int32_t group, int32_t strip, const stock::list < int32_t >& tabs, const stock::list < int32_t >& views, int32_t shown ) {

	gui::context& ui = made.ui;
	int64_t signature = 0;

	while ( made.tab_needs.count ( ) <= group ) {

		made.tab_needs.push ( 0.0f );
		made.tab_views.push ( 0 );
		made.tab_compact.push ( 0 );

	}

	for ( int32_t view : views )
		signature = signature * 31 + view + 1;

	if ( made.tab_views [ group ] != signature ) {

		made.tab_views [ group ] = signature;
		made.tab_needs [ group ] = 0.0f;
		made.tab_compact [ group ] = 0;

	}

	const gui::node* row = gui::nodes_before ( ui, ui.nodes [ strip ].id );

	if ( !made.tab_compact [ group ] && row ) {

		float needed = TABBING_CLOSE + made.look.control_height + ui.nodes [ strip ].gap;
		bool known = true;

		for ( int32_t i = 0; i < tabs.count ( ) && known; i++ ) {

			const gui::node* before = gui::nodes_before ( ui, ui.nodes [ tabs [ i ] ].id );

			known = before != nullptr && !before->icon_only;
			needed += known ? before->measured_width + ( i > 0 ? ui.nodes [ strip ].gap : 0.0f ) : 0.0f;

		}

		if ( known )
			made.tab_needs [ group ] = needed;

	}

	bool compact = row && made.tab_needs [ group ] > row->width + 0.5f;

	made.tab_compact [ group ] = compact ? 1 : 0;

	for ( int32_t i = 0; compact && i < tabs.count ( ); i++ ) {

		if ( views [ i ] == shown )
			continue;

		gui::icon_only ( ui, tabs [ i ] );
		ui.nodes [ tabs [ i ] ].tip = ui.nodes [ tabs [ i ] ].words;

	}

}

void workshop::shell_view ( shell& made, int32_t view ) {

	tools::mark_scope viewing ( dock_view_title ( view ), tools::mark_group::EDITOR );

	const view_row* row = viewing_row ( view );

	if ( row )
		row->draw ( made );

}

void workshop::shell_drag ( shell& made ) {

	gui::context& ui = made.ui;
	dock_drag& drag = made.dragging;

	if ( drag.view == DOCK_NONE )
		return;

	if ( ui.pointer.down ) {

		float across = ui.pointer.x - drag.from_x;
		float down = ui.pointer.y - drag.from_y;

		if ( across * across + down * down >= SHELL_DRAG_START * SHELL_DRAG_START )
			drag.moving = true;

		return;

	}

	dock_place place;
	gui::block room = gui::nodes_area ( ui, ui.pointer.x, ui.pointer.y );
	bool outside = !gui::input_hits ( ui.pointer, room.x, room.y, room.width, room.height );

	if ( drag.moving && outside && made.windows_apart ) {

		shell_detach ( made, drag.view, ui.pointer.x, ui.pointer.y );

	} else if ( drag.moving && shell_place_at ( made, ui.pointer.x, ui.pointer.y, place ) ) {

		dock_side side = dock_side_at ( place.box, made.look.control_height, ui.pointer.x, ui.pointer.y );

		if ( shell_drop_fine ( made, place.group, side ) )
			shell_act ( made, action_line ( "view_move" ).text ( "view", dock_view_key ( drag.view ) ).text ( "to", dock_view_key ( dock_shown ( made.layout, place.group ) ) ).text ( "side", dock_side_key ( side ) ) );

	}

	made.dragging = dock_drag ( );

}

void workshop::shell_detach ( shell& made, int32_t view, float x, float y ) {

	float scale = shell_scale ( made );
	gui::block room = gui::nodes_area ( made.ui, x, y );
	int32_t from [ 2 ] = { made.desktop_x, made.desktop_y };
	int32_t group = DOCK_NONE;
	int32_t index = 0;
	dock_box size { 0.0f, 0.0f, SHELL_WINDOW_WIDTH, SHELL_WINDOW_HEIGHT };

	for ( const shell_window& one : made.windows ) {

		if ( one.x != room.x )
			continue;

		from [ 0 ] = one.desktop_x;
		from [ 1 ] = one.desktop_y;

	}

	if ( dock_where ( made.layout, view, group, index ) )
		for ( const dock_place& one : made.places )
			if ( one.group == group && one.box.width > 0.0f )
				size = one.box;

	action_line line ( "view_detach" );

	line.text ( "view", dock_view_key ( view ) );
	line.number ( "x", from [ 0 ] + static_cast < int64_t > ( stock::round ( ( x - room.x ) * scale ) ) );
	line.number ( "y", from [ 1 ] + static_cast < int64_t > ( stock::round ( ( y - room.y ) * scale ) ) );
	line.number ( "width", static_cast < int64_t > ( stock::round ( size.width * scale ) ) );
	line.number ( "height", static_cast < int64_t > ( stock::round ( size.height * scale ) ) );
	shell_act ( made, line );

}

bool workshop::shell_drop_fine ( const shell& made, int32_t group, dock_side side ) {

	int32_t from = DOCK_NONE;
	int32_t index = 0;

	if ( !dock_where ( made.layout, made.dragging.view, from, index ) || from != group )
		return true;

	return side != dock_side::MIDDLE && made.layout.parts [ from ].views.count ( ) > 1;

}

void workshop::shell_drop_marks ( shell& made ) {

	gui::context& ui = made.ui;
	dock_place place;

	if ( !made.dragging.moving )
		return;

	if ( shell_place_at ( made, ui.pointer.x, ui.pointer.y, place ) ) {

		dock_side side = dock_side_at ( place.box, made.look.control_height, ui.pointer.x, ui.pointer.y );

		if ( shell_drop_fine ( made, place.group, side ) ) {

			dock_box shown = dock_drop_box ( place.box, side );

			gui::overlay ( ui, "drop", shown.x, shown.y, shown.width, shown.height, gui::tone::ACCENT_SOFT );
			gui::end ( ui );

		}

	}

	int32_t ghost = gui::overlay ( ui, "ghost", ui.pointer.x + SHELL_GHOST_OFFSET, ui.pointer.y + SHELL_GHOST_OFFSET, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ ghost ].padding = made.look.space_small;
	ui.nodes [ ghost ].inset = made.look.space_small;
	gui::label ( ui, dock_view_title ( made.dragging.view ) );
	gui::end ( ui );

}

bool workshop::shell_place_at ( const shell& made, float x, float y, dock_place& out ) {

	for ( const dock_place& one : made.places ) {

		if ( dock_box_hit ( one.box, x, y ) ) {

			out = one;

			return true;

		}

	}

	return false;

}

void workshop::shell_places ( shell& made ) {

	made.places.clear ( );

	for ( dock_place place : made.building ) {

		const gui::node& one = made.ui.nodes [ place.node ];

		place.box.x = one.x;
		place.box.y = one.y;
		place.box.width = one.width;
		place.box.height = one.height;
		made.places.push ( place );

	}

	made.building.clear ( );

}