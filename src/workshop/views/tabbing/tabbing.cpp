#include "workshop/views/tabbing/tabbing.h"
#include "workshop/viewing/viewing.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/menu/menu.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/layout/layout.h"
#include "stock/math/scalar/scalar.h"

bool workshop::views_tabbing_close ( shell& made, int32_t view ) {

	gui::context& ui = made.ui;
	int32_t shut = ui.nodes.count ( );
	bool pressed = gui::button ( ui, "Close view", view );

	gui::with_icon ( ui, shut, gui::glyph::CLOSE_WINDOW );
	gui::icon_only ( ui, shut );
	gui::flat ( ui, shut );
	ui.nodes [ shut ].want_width = TABBING_CLOSE;
	ui.nodes [ shut ].want_height = TABBING_CLOSE;
	ui.nodes [ shut ].icon_size = TABBING_CROSS;

	return pressed;

}

void workshop::views_tabbing_pressed ( shell& made, int32_t group, int32_t view, int32_t tab ) {

	gui::context& ui = made.ui;

	if ( !ui.nodes [ tab ].hovered )
		return;

	if ( ui.pointer.middle && !made.tabbing.was_middle )
		made.tabbing.closing = view;

	if ( !ui.pointer.right || ui.was_right )
		return;

	made.tabbing.open = true;
	made.tabbing.listing = false;
	made.tabbing.view = view;
	made.tabbing.group = group;
	made.tabbing.x = ui.pointer.x;
	made.tabbing.y = ui.pointer.y;

}

void workshop::views_tabbing_more ( shell& made, int32_t group ) {

	gui::context& ui = made.ui;
	int32_t more = ui.nodes.count ( );
	bool pressed = gui::button ( ui, "Open a view", group );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ more ].id );

	gui::with_icon ( ui, more, gui::glyph::ADD );
	gui::icon_only ( ui, more );
	gui::flat ( ui, more );
	ui.nodes [ more ].want_width = made.look.control_height;
	ui.nodes [ more ].want_height = made.look.control_height;

	if ( !pressed || !before )
		return;

	made.tabbing.open = true;
	made.tabbing.listing = true;
	made.tabbing.group = group;
	made.tabbing.view = made.layout.parts [ group ].views.empty ( ) ? DOCK_NONE : made.layout.parts [ group ].views [ 0 ];
	made.tabbing.x = before->x;
	made.tabbing.y = before->y + before->height + made.look.space_small;

}

void workshop::views_tabbing ( shell& made ) {

	gui::context& ui = made.ui;

	if ( made.dragging.moving || made.carrying.moving )
		made.cursor = SHELL_CURSOR_MOVE;

	made.tabbing.was_middle = ui.pointer.middle;

	if ( made.tabbing.closing != DOCK_NONE ) {

		int32_t view = made.tabbing.closing;

		made.tabbing.closing = DOCK_NONE;
		shell_act ( made, action_line ( "view_close" ).text ( "view", dock_view_key ( view ) ) );

	}

	if ( !made.tabbing.open )
		return;

	bool pressed = ( ui.pointer.down && !ui.was_down ) || ( ui.pointer.right && !ui.was_right );

	if ( ui.keys.escape || ( pressed && made.tabbing.shown && !gui::nodes_over_block ( ui ) ) ) {

		made.tabbing.open = false;
		made.tabbing.shown = false;

		return;

	}

	made.tabbing.shown = true;

	if ( made.tabbing.listing ? views_tabbing_list ( made ) : views_tabbing_menu ( made ) ) {

		made.tabbing.open = false;
		made.tabbing.shown = false;

	}

}

bool workshop::views_tabbing_menu ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t view = made.tabbing.view;
	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( !dock_where ( made.layout, view, group, index ) )
		return true;

	const char* words [ 3 ] = { "Close", "Close other tabs", "Open a view" };
	const char* keys [ 3 ] = { "Middle click", "", "" };
	const gui::glyph shapes [ 3 ] = { gui::glyph::CLOSE, gui::glyph::BLANK, gui::glyph::ADD };
	bool ready [ 3 ] = { dock_open_count ( made.layout ) > 1, made.layout.parts [ group ].views.count ( ) > 1, true };
	int32_t picked = -1;
	int32_t drop = gui::overlay ( ui, "tab menu", made.tabbing.x, made.tabbing.y, 0.0f, 0.0f, gui::tone::RAISED );

	ui.nodes [ drop ].padding = made.look.space_small;
	gui::blocking ( ui, drop );
	gui::size ( ui, gui::column ( ui, "least" ), TABBING_WIDTH, 0.0f );
	gui::end ( ui );

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, words [ i ], words [ i ], keys [ i ], ready [ i ], i ) )
			picked = i;

		gui::with_icon ( ui, at, shapes [ i ] );

	}

	gui::end ( ui );

	if ( picked == 0 )
		shell_act ( made, action_line ( "view_close" ).text ( "view", dock_view_key ( view ) ) );
	else if ( picked == 1 )
		views_tabbing_others ( made, view );

	if ( picked != 2 )
		return picked >= 0;

	made.tabbing.listing = true;

	return false;

}

bool workshop::views_tabbing_list ( shell& made ) {

	gui::context& ui = made.ui;
	float edge = made.look.space_small;
	float wanted = static_cast < float > ( DOCK_VIEWS ) * made.look.control_height + edge * 2.0f;
	float below = ui.height - made.tabbing.y - edge;
	float height = stock::min ( wanted, stock::max ( below, ui.height * 0.5f ) );
	float x = stock::max ( edge, stock::min ( made.tabbing.x, ui.width - TABBING_WIDTH - edge ) );
	float y = stock::max ( edge, stock::min ( made.tabbing.y, ui.height - height - edge ) );
	int32_t picked = -1;
	int32_t box = gui::overlay ( ui, "view list", x, y, TABBING_WIDTH, height, gui::tone::RAISED );

	ui.nodes [ box ].padding = edge;
	gui::blocking ( ui, box );

	int32_t list = gui::scroller ( ui, "views" );

	ui.nodes [ list ].grow = 1.0f;

	for ( int32_t i = 0; i < DOCK_VIEWS; i++ ) {

		const view_row& row = viewing_rows [ i ];
		int32_t view = static_cast < int32_t > ( row.view );
		int32_t group = DOCK_NONE;
		int32_t index = 0;
		int32_t at = ui.nodes.count ( );

		if ( gui::menu_item ( ui, row.key, row.title, dock_where ( made.layout, view, group, index ) ? "Open" : "", true, i ) )
			picked = view;

		gui::with_icon ( ui, at, row.shape );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( picked < 0 )
		return false;

	views_tabbing_open ( made, picked );

	return true;

}

void workshop::views_tabbing_open ( shell& made, int32_t view ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;
	bool held = dock_where ( made.layout, view, group, index );
	int32_t beside = made.tabbing.view;

	shell_act ( made, action_line ( "view_show" ).text ( "view", dock_view_key ( view ) ) );

	if ( !held && beside != DOCK_NONE && beside != view && dock_where ( made.layout, beside, group, index ) )
		shell_act ( made, action_line ( "view_move" ).text ( "view", dock_view_key ( view ) ).text ( "to", dock_view_key ( beside ) ) );

}

void workshop::views_tabbing_others ( shell& made, int32_t view ) {

	int32_t group = DOCK_NONE;
	int32_t index = 0;

	if ( !dock_where ( made.layout, view, group, index ) )
		return;

	stock::list < int32_t > views = made.layout.parts [ group ].views;

	for ( int32_t other : views )
		if ( other != view )
			shell_act ( made, action_line ( "view_close" ).text ( "view", dock_view_key ( other ) ) );

}