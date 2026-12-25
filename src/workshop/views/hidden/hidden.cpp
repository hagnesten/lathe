#include "workshop/views/hidden/hidden.h"
#include "workshop/unseen/unseen.h"
#include "workshop/views/network/network.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_hidden ( shell& made, bool narrow ) {

	gui::context& ui = made.ui;
	stock::list < unseen_row > rows;
	int32_t parts = gui::row ( ui, "hidden parts", made.look.space );

	unseen_rows ( made.network, rows );
	gui::grow ( ui, parts, 1.0f );
	ui.nodes [ parts ].axis = narrow ? gui::node_axis::COLUMN : gui::node_axis::ROW;

	int32_t list = gui::column ( ui, "hidden pairs" );

	gui::size ( ui, list, narrow ? 0.0f : 1.0f, narrow ? 1.0f : 0.0f );
	gui::grow ( ui, list, NETWORK_LIST_SHARE );

	views_network_head ( made, "hidden head", "hidden rows" );
	views_network_cell ( made, "Player", NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Is not sent", HIDDEN_NAME_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	views_network_cell ( made, "Behind", HIDDEN_NAME_WIDTH, 1.0f, gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::grow ( ui, gui::scroller ( ui, "hidden rows" ), 1.0f );

	for ( int32_t i = 0; i < rows.count ( ); i++ ) {

		int32_t row = gui::row ( ui, stock::writer ( ).add ( "hidden " ).number ( i ).get ( ), made.look.space_large, made.look.space_small );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].ruled = true;
		ui.nodes [ row ].want_height = made.look.control_height;
		views_network_cell ( made, stock::writer ( ).number ( rows [ i ].player + 1 ).get ( ), NETWORK_PLAYER_WIDTH, 0.0f, gui::tone::TEXT );
		views_network_cell ( made, unseen_name ( made.network, rows [ i ].entity ).get ( ), HIDDEN_NAME_WIDTH, 1.0f, gui::tone::TEXT );
		views_network_cell ( made, unseen_wall ( made.network, rows [ i ].wall ).get ( ), HIDDEN_NAME_WIDTH, 1.0f, gui::tone::TEXT );
		gui::end ( ui );

	}

	if ( rows.empty ( ) )
		gui::keep_start ( ui, gui::label ( ui, "Every player is sent everyone", gui::tone::TEXT_DIM ) );

	gui::end ( ui );
	gui::end ( ui );

	int32_t shown = gui::column ( ui, "hidden map", made.look.space_small );

	gui::size ( ui, shown, narrow ? 0.0f : 1.0f, narrow ? 1.0f : 0.0f );
	gui::grow ( ui, shown, NETWORK_PICTURE_SHARE );
	gui::grow ( ui, gui::viewport ( ui, "hidden picture", views_hidden_picture, &made ), 1.0f );

	int32_t legend = gui::row ( ui, "hidden legend", made.look.space );

	gui::align ( ui, legend, gui::node_align::CENTER );
	gui::swatch ( ui, "players", gui::style_color ( made.look, gui::tone::TEXT ), NETWORK_MARK * 2.0f );
	gui::label ( ui, "Players and walls", gui::tone::TEXT_DIM );
	gui::swatch ( ui, "between", gui::style_color ( made.look, gui::tone::WARNING ), NETWORK_MARK * 2.0f );
	gui::label ( ui, "Who is hidden, by which wall", gui::tone::TEXT_DIM );
	gui::end ( ui );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_hidden_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	const shell& made = *static_cast < const shell* > ( given );
	const net::sight_book& book = made.network.served->server.replicas.sight;
	const float* plain = gui::style_color ( made.look, gui::tone::TEXT );
	const float* marked = gui::style_color ( made.look, gui::tone::WARNING );
	const float mark = stock::min ( NETWORK_MARK, stock::min ( width, height ) * HIDDEN_MARK_SHARE );
	stock::list < unseen_row > rows;
	double least [ 2 ] = { 1.0e9, 1.0e9 };
	double most [ 2 ] = { -1.0e9, -1.0e9 };

	unseen_rows ( made.network, rows );
	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	for ( int32_t i = 0; i < book.walls.count ( ) + book.bodies.count ( ); i++ ) {

		double corners [ 8 ] = { };
		int32_t body = i - book.walls.count ( );

		if ( body >= 0 && !book.bodies [ body ].used )
			continue;

		if ( body < 0 )
			views_hidden_corners ( book.walls [ i ], corners );

		for ( int32_t k = 0; k < 8; k++ ) {

			double at = body < 0 ? corners [ k ] : book.bodies [ body ].center [ k % 2 * 2 ];

			least [ k % 2 ] = stock::min ( least [ k % 2 ], at );
			most [ k % 2 ] = stock::max ( most [ k % 2 ], at );

		}

	}

	double scale = stock::min ( static_cast < double > ( width ) / stock::max ( most [ 0 ] - least [ 0 ], HIDDEN_REACH ), static_cast < double > ( height ) / stock::max ( most [ 1 ] - least [ 1 ], HIDDEN_REACH ) ) / HIDDEN_ROOM;
	double left = static_cast < double > ( x + width * 0.5f ) - ( least [ 0 ] + most [ 0 ] ) * 0.5 * scale;
	double top = static_cast < double > ( y + height * 0.5f ) - ( least [ 1 ] + most [ 1 ] ) * 0.5 * scale;

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t i = 0; i < book.walls.count ( ); i++ ) {

		double corners [ 8 ] = { };
		bool hides = false;

		views_hidden_corners ( book.walls [ i ], corners );

		for ( const unseen_row& one : rows )
			hides = hides || one.wall == i;

		for ( int32_t k = 0; k < 4; k++ ) {

			const double* from = corners + k * 2;
			const double* to = corners + ( k + 1 ) % 4 * 2;

			graphics::canvas_line ( paint, static_cast < float > ( left + from [ 0 ] * scale ), static_cast < float > ( top + from [ 1 ] * scale ), static_cast < float > ( left + to [ 0 ] * scale ), static_cast < float > ( top + to [ 1 ] * scale ), 1.0f, hides ? marked : plain );

		}

	}

	for ( const unseen_row& one : rows ) {

		const double* from = book.bodies [ one.eye ].center;
		const double* to = book.bodies [ one.entity ].center;

		graphics::canvas_line ( paint, static_cast < float > ( left + from [ 0 ] * scale ), static_cast < float > ( top + from [ 2 ] * scale ), static_cast < float > ( left + to [ 0 ] * scale ), static_cast < float > ( top + to [ 2 ] * scale ), 1.0f, marked );

	}

	for ( const net::sight_body& one : book.bodies )
		if ( one.used )
			graphics::canvas_circle ( paint, static_cast < float > ( left + one.center [ 0 ] * scale ), static_cast < float > ( top + one.center [ 2 ] * scale ), mark, plain );

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_hidden_corners ( const net::sight_wall& wall, double* out ) {

	const float signs [ 8 ] = { -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f };

	for ( int32_t k = 0; k < 4; k++ ) {

		stock::vector3 corner = stock::rotate ( wall.turn, stock::vector3 { wall.half [ 0 ] * signs [ k * 2 ], 0.0f, wall.half [ 2 ] * signs [ k * 2 + 1 ] } );

		out [ k * 2 ] = wall.center [ 0 ] + static_cast < double > ( corner.x );
		out [ k * 2 + 1 ] = wall.center [ 2 ] + static_cast < double > ( corner.z );

	}

}