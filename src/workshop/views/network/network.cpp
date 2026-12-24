#include "workshop/views/network/network.h"
#include "workshop/shooting/shooting.h"
#include "workshop/views/connections/connections.h"
#include "workshop/views/events/events.h"
#include "workshop/views/guesses/guesses.h"
#include "workshop/views/hidden/hidden.h"
#include "gui/layout/layout.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/tab/tab.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_network ( shell& made ) {

	gui::context& ui = made.ui;
	network_play& network = made.network;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < NETWORK_NARROW;
	int32_t box = gui::panel ( ui, "network", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, box, 1.0f );

	if ( !network.running ) {

		gui::keep_start ( ui, gui::label ( ui, "Pick two or more players beside Play, then play, to see the shots the server judges and what each player guessed wrong", gui::tone::TEXT_DIM ) );
		gui::end ( ui );

		return;

	}

	stock::writer report;
	report.add ( "Server " );
	networking_server ( network, report );

	int32_t told = gui::label ( ui, report.get ( ), gui::tone::TEXT_DIM );

	gui::keep_start ( ui, told );
	gui::tip ( ui, told, report.get ( ) );

	int32_t pages = gui::row ( ui, "network pages", 2.0f );

	gui::align ( ui, pages, gui::node_align::CENTER );

	if ( gui::tab ( ui, "shots page", "Shots", network.page == network_page::SHOTS, false ) )
		network.page = network_page::SHOTS;

	if ( gui::tab ( ui, "guesses page", "Guesses", network.page == network_page::GUESSES, false ) )
		network.page = network_page::GUESSES;

	if ( gui::tab ( ui, "events page", "Events", network.page == network_page::EVENTS, false ) )
		network.page = network_page::EVENTS;

	if ( gui::tab ( ui, "hidden page", "Hidden", network.page == network_page::HIDDEN, false ) )
		network.page = network_page::HIDDEN;

	if ( gui::tab ( ui, "connections page", "Connections", network.page == network_page::CONNECTIONS, false ) )
		network.page = network_page::CONNECTIONS;

	if ( network.page == network_page::GUESSES ) {

		if ( narrow ) {

			gui::end ( ui );
			gui::align ( ui, gui::row ( ui, "guesses line", made.look.space_small, made.look.space ), gui::node_align::CENTER );

		} else {

			gui::space ( ui, "guesses space", 1.0f );

		}

		gui::label ( ui, "Right ones too", gui::tone::TEXT_DIM );

		if ( gui::check ( ui, "guesses all", network.guesses_all ) )
			network.guesses_all = !network.guesses_all;

	}

	gui::end ( ui );

	if ( network.page == network_page::GUESSES )
		views_guesses ( made, narrow );
	else if ( network.page == network_page::EVENTS )
		views_events ( made );
	else if ( network.page == network_page::HIDDEN )
		views_hidden ( made, narrow );
	else if ( network.page == network_page::CONNECTIONS )
		views_connections ( made );
	else
		views_network_shots ( made, narrow );

	gui::end ( ui );

}

void workshop::views_network_shots ( shell& made, bool narrow ) {

	gui::context& ui = made.ui;
	const network_play& network = made.network;
	stock::list < shot_row > rows;
	stock::text picking;

	shooting_rows ( network, rows );

	int32_t picked = shooting_picked ( network, rows );
	bool started = ui.pointer.down && !ui.was_down;

	int32_t parts = gui::row ( ui, "network parts", made.look.space );

	gui::grow ( ui, parts, 1.0f );
	ui.nodes [ parts ].axis = narrow ? gui::node_axis::COLUMN : gui::node_axis::ROW;

	int32_t list = gui::column ( ui, "network shots" );

	gui::size ( ui, list, narrow ? 0.0f : 1.0f, narrow ? 1.0f : 0.0f );
	gui::grow ( ui, list, NETWORK_LIST_SHARE );

	views_network_head ( made, "network head", "network rows" );
	views_network_cell ( made, "Tick", NETWORK_TICK_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Player", NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Saw", NETWORK_HIT_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Server hit", NETWORK_HIT_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Rewound", NETWORK_REWOUND_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Result", NETWORK_RESULT_WIDTH, 2.0f, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "network rows" ), 1.0f );

	for ( int32_t i = 0; i < rows.count ( ); i++ ) {

		const net::shot& one = shooting_shot ( rows [ i ] );
		stock::writer key;
		stock::writer cells [ 6 ];

		key.add ( "shot " ).number ( one.tick ).letter ( ' ' ).number ( one.slot ).letter ( ' ' ).number ( one.order );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = picked == i ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		shooting_when ( rows [ i ], cells [ 0 ] );
		cells [ 1 ].number ( networking_player ( network, one.slot ) + 1 );
		shooting_saw ( network, rows [ i ], cells [ 2 ] );
		shooting_hit ( network, rows [ i ].ruled, cells [ 3 ] );
		shooting_rewound ( network, rows [ i ], cells [ 4 ] );
		shooting_result ( network, rows [ i ], cells [ 5 ] );
		views_network_cell ( made, cells [ 0 ].get ( ), NETWORK_TICK_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 1 ].get ( ), NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 2 ].get ( ), NETWORK_HIT_WIDTH, 1.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 3 ].get ( ), NETWORK_HIT_WIDTH, 1.0f, gui::tone::TEXT );
		views_network_cell ( made, cells [ 4 ].get ( ), NETWORK_REWOUND_WIDTH, 0.0f, gui::tone::TEXT_DIM );
		views_network_result ( made, cells [ 5 ].get ( ), NETWORK_RESULT_WIDTH, 2.0f, rows [ i ].verdict.ruling == net::shot_ruling::WAITING, rows [ i ].verdict.ruling == net::shot_ruling::AGREED );
		gui::end ( ui );

		if ( started && hovered && !gui::nodes_over_block ( ui ) )
			picking = action_line ( "network_shot" ).number ( "tick", one.tick ).number ( "player", networking_player ( network, one.slot ) + 1 ).number ( "order", one.order + 1 ).take ( );

	}

	if ( rows.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, "No shots yet; casts with cast_3d_seen_by are listed here", gui::tone::TEXT_DIM ) );

	gui::end ( ui );
	gui::end ( ui );

	int32_t shown = gui::column ( ui, "network picked", made.look.space_small );

	gui::size ( ui, shown, narrow ? 0.0f : 1.0f, narrow ? 1.0f : 0.0f );
	gui::grow ( ui, shown, NETWORK_PICTURE_SHARE );
	gui::grow ( ui, gui::viewport ( ui, "network picture", views_network_picture, &made ), 1.0f );

	int32_t legend = gui::row ( ui, "network legend", made.look.space );

	gui::align ( ui, legend, gui::node_align::CENTER );
	gui::swatch ( ui, "saw", gui::style_color ( made.look, gui::tone::TEXT ), NETWORK_MARK * 2.0f );
	gui::label ( ui, "Player saw", gui::tone::TEXT_DIM );
	gui::swatch ( ui, "ruled", gui::style_color ( made.look, gui::tone::WARNING ), NETWORK_MARK * 2.0f );
	gui::label ( ui, "Server", gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

	if ( !picking.empty ( ) )
		shell_act ( made, picking.get ( ) );

}

void workshop::views_network_head ( shell& made, const char* key, const char* rows ) {

	gui::context& ui = made.ui;
	const gui::node* before = gui::nodes_before ( ui, gui::nodes_id ( ui, rows, 0 ) );
	int32_t head = gui::row ( ui, key, made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].radius = made.look.radius;
	ui.nodes [ head ].want_height = made.look.control_height;

	if ( before && gui::scroller_hidden ( *before ) > 0.0f ) {

		ui.nodes [ head ].want_width = before->width - LAYOUT_SCROLL_ROOM;
		gui::keep_start ( ui, head );

	}

}

int32_t workshop::views_network_cell ( shell& made, const char* words, float width, float share, gui::tone ink ) {

	gui::context& ui = made.ui;
	int32_t at = gui::label ( ui, words, ink );

	gui::size ( ui, at, width, 0.0f );
	gui::grow ( ui, at, share );
	gui::keep_start ( ui, at );
	gui::tip ( ui, at, words );

	return at;

}

void workshop::views_network_result ( shell& made, const char* words, float width, float share, bool waiting, bool good ) {

	gui::tone ink = waiting || good ? gui::tone::TEXT_DIM : gui::tone::WARNING;
	int32_t at = views_network_cell ( made, words, width, share, ink );

	gui::with_icon ( made.ui, at, waiting ? gui::glyph::BLANK : good ? gui::glyph::CHECK : gui::glyph::WARNING, ink );

}

void workshop::views_network_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const shell& made = *static_cast < const shell* > ( given );
	stock::list < shot_row > rows;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	shooting_rows ( made.network, rows );

	int32_t picked = shooting_picked ( made.network, rows );

	if ( picked < 0 )
		return;

	const shot_row& row = rows [ picked ];
	const net::shot& base = shooting_shot ( row );
	const net::shot* sides [ 2 ] = { row.seen, row.ruled };
	const gui::tone inks [ 2 ] = { gui::tone::TEXT, gui::tone::WARNING };
	uint32_t target = row.seen && row.seen->net != 0 ? row.seen->net : base.net != 0 ? base.net : base.bodies > 0 ? base.near [ 0 ].net : 0;
	const net::shot_body* middle = net::shots_body ( base, target );
	double center_along = static_cast < double > ( base.distance ) * 0.5;
	double center_across = 0.0;
	double reach = NETWORK_REACH;

	if ( middle )
		views_network_place ( base, middle->place, center_along, center_across );

	center_across *= 0.5;
	reach = stock::max ( reach, stock::abs ( center_across ) );

	for ( const net::shot* side : sides ) {

		const net::shot_body* body = side ? net::shots_body ( *side, target ) : nullptr;
		double along = center_along;
		double across = center_across;

		if ( body )
			views_network_place ( base, body->place, along, across );

		reach = stock::max ( reach, stock::max ( stock::abs ( along - center_along ), stock::abs ( across - center_across ) ) );

	}

	double scale = static_cast < double > ( stock::min ( width, height ) ) * 0.5 / ( reach * NETWORK_ROOM );
	double left = static_cast < double > ( x ) + static_cast < double > ( width ) * 0.5 - center_along * scale;
	double top = static_cast < double > ( y ) + static_cast < double > ( height ) * 0.5 + center_across * scale;

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t i = 0; i < 2; i++ ) {

		const net::shot* side = sides [ i ];
		const float* color = gui::style_color ( made.look, inks [ i ] );

		if ( !side )
			continue;

		double from [ 3 ] = { };
		double to [ 3 ] = { };
		double ends [ 4 ] = { };

		for ( int32_t k = 0; k < 3; k++ ) {

			from [ k ] = static_cast < double > ( side->from [ k ] );
			to [ k ] = side->hit ? static_cast < double > ( side->point [ k ] ) : from [ k ] + static_cast < double > ( side->direction [ k ] ) * static_cast < double > ( side->distance );

		}

		views_network_place ( base, from, ends [ 0 ], ends [ 1 ] );
		views_network_place ( base, to, ends [ 2 ], ends [ 3 ] );
		graphics::canvas_line ( paint, static_cast < float > ( left + ends [ 0 ] * scale ), static_cast < float > ( top - ends [ 1 ] * scale ), static_cast < float > ( left + ends [ 2 ] * scale ), static_cast < float > ( top - ends [ 3 ] * scale ), 1.0f, color );

		if ( side->hit )
			graphics::canvas_rectangle ( paint, static_cast < float > ( left + ends [ 2 ] * scale ) - 2.0f, static_cast < float > ( top - ends [ 3 ] * scale ) - NETWORK_MARK, 4.0f, NETWORK_MARK * 2.0f, color );

		for ( int32_t n = 0; n < side->bodies; n++ ) {

			double along = 0.0;
			double across = 0.0;

			views_network_place ( base, side->near [ n ].place, along, across );
			graphics::canvas_circle ( paint, static_cast < float > ( left + along * scale ), static_cast < float > ( top - across * scale ), side->near [ n ].net == target ? NETWORK_MARK : NETWORK_MARK * 0.5f, color );

		}

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_network_place ( const net::shot& one, const double* place, double& along, double& across ) {

	double way [ 3 ] = { static_cast < double > ( one.direction [ 0 ] ), static_cast < double > ( one.direction [ 1 ] ), static_cast < double > ( one.direction [ 2 ] ) };
	double flat = stock::sqrt ( way [ 0 ] * way [ 0 ] + way [ 2 ] * way [ 2 ] );
	double side_x = flat > 1.0e-6 ? way [ 2 ] / flat : 1.0;
	double side_z = flat > 1.0e-6 ? -way [ 0 ] / flat : 0.0;
	double offset [ 3 ] = { };

	along = 0.0;

	for ( int32_t i = 0; i < 3; i++ ) {

		offset [ i ] = place [ i ] - static_cast < double > ( one.from [ i ] );
		along += offset [ i ] * way [ i ];

	}

	across = offset [ 0 ] * side_x + offset [ 2 ] * side_z;

}