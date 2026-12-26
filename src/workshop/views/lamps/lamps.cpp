#include "workshop/views/lamps/lamps.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/lampwork/lampwork.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/scene/scene.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "sdk/lathe/lathe.h"

bool workshop::views_lamps_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::light_2d lamp;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.light_2d, lamp ) || lamp.kind == lathe::LIGHT_2D_GLOBAL )
		return false;

	world::placed_transform placed = play::drawing_place ( in, one );
	float grow = stock::max ( stock::abs ( placed.scale.x ), stock::abs ( placed.scale.y ) );
	float reach = stock::max ( lamp.radius, 0.0f ) * grow;
	stock::vector2 half = { stock::abs ( lamp.size.x ) * 0.5f * grow, stock::abs ( lamp.size.y ) * 0.5f * grow };
	world::store_handle picture;

	stock::bytes_copy ( &picture, &lamp.picture, 8 );

	switch ( lamp.kind ) {

		case lathe::LIGHT_2D_SPOT: views_lamps_spot ( placed, reach, lamp.cone, lamp.inner, out ); break;
		case lathe::LIGHT_2D_AREA: views_lamps_area ( placed, reach, half, out ); break;
		case lathe::LIGHT_2D_SUN: views_lamps_sun ( placed, reach, out ); break;
		default: views_lamps_arc ( placed, { 0.0f, 0.0f }, reach, 0.0f, stock::pi_float * 2.0f, LAMPS_ROUND, out ); break;

	}

	if ( lamp.kind == lathe::LIGHT_2D_SUN || !world::store_text ( in.data, picture ) [ 0 ] )
		return true;

	if ( lamp.kind != lathe::LIGHT_2D_AREA )
		half = { };

	views_lamps_area ( placed, 0.0f, { half.x + reach, half.y + reach }, out );

	return true;

}

void workshop::views_lamps_line ( const world::placed_transform& placed, stock::vector2 from, stock::vector2 to, stock::list < stock::vector3d >& out ) {

	float turn = play::drawing_turn ( placed.rotation );
	float along = stock::cos ( turn );
	float up = stock::sin ( turn );
	const stock::vector2 ends [ 2 ] = { from, to };

	for ( stock::vector2 end : ends )
		out.push ( { placed.position.x + static_cast < double > ( end.x * along - end.y * up ), placed.position.y + static_cast < double > ( end.x * up + end.y * along ), placed.position.z } );

}

void workshop::views_lamps_arc ( const world::placed_transform& placed, stock::vector2 middle, float radius, float from, float to, int32_t parts, stock::list < stock::vector3d >& out ) {

	stock::vector2 before = { middle.x + stock::cos ( from ) * radius, middle.y + stock::sin ( from ) * radius };

	for ( int32_t i = 1; i <= parts; i++ ) {

		float angle = from + ( to - from ) * static_cast < float > ( i ) / static_cast < float > ( parts );
		stock::vector2 next = { middle.x + stock::cos ( angle ) * radius, middle.y + stock::sin ( angle ) * radius };

		views_lamps_line ( placed, before, next, out );
		before = next;

	}

}

void workshop::views_lamps_spot ( const world::placed_transform& placed, float reach, float cone, float inner, stock::list < stock::vector3d >& out ) {

	float outer = stock::clamp ( cone, 1.0f, 360.0f );
	const float halves [ 2 ] = { outer * stock::pi_float / 360.0f, stock::clamp ( inner, 0.0f, outer - 1.0f ) * stock::pi_float / 360.0f };

	views_lamps_arc ( placed, { 0.0f, 0.0f }, reach, -halves [ 0 ], halves [ 0 ], LAMPS_ROUND, out );

	for ( float half : halves ) {

		stock::vector2 end = { stock::cos ( half ) * reach, stock::sin ( half ) * reach };

		views_lamps_line ( placed, { 0.0f, 0.0f }, end, out );
		views_lamps_line ( placed, { 0.0f, 0.0f }, { end.x, -end.y }, out );

	}

}

void workshop::views_lamps_area ( const world::placed_transform& placed, float reach, stock::vector2 half, stock::list < stock::vector3d >& out ) {

	const stock::vector2 corners [ 4 ] = { { half.x, half.y }, { -half.x, half.y }, { -half.x, -half.y }, { half.x, -half.y } };
	const stock::vector2 sides [ 4 ] = { { 0.0f, reach }, { -reach, 0.0f }, { 0.0f, -reach }, { reach, 0.0f } };

	for ( int32_t c = 0; c < 4; c++ ) {

		stock::vector2 from = corners [ c ];
		stock::vector2 to = corners [ ( c + 1 ) % 4 ];
		float quarter = stock::pi_float * 0.5f * static_cast < float > ( c );

		views_lamps_line ( placed, from, to, out );
		views_lamps_line ( placed, { from.x + sides [ c ].x, from.y + sides [ c ].y }, { to.x + sides [ c ].x, to.y + sides [ c ].y }, out );
		views_lamps_arc ( placed, from, reach, quarter, quarter + stock::pi_float * 0.5f, LAMPS_CORNER, out );

	}

}

void workshop::views_lamps_sun ( const world::placed_transform& placed, float reach, stock::list < stock::vector3d >& out ) {

	float tip = reach * LAMPS_ARROW;

	for ( int32_t r = 0; r < LAMPS_RAYS; r++ ) {

		float side = ( static_cast < float > ( r ) - static_cast < float > ( LAMPS_RAYS - 1 ) * 0.5f ) * LAMPS_RAY_GAP;

		views_lamps_line ( placed, { 0.0f, side }, { reach, side }, out );
		views_lamps_line ( placed, { reach, side }, { reach - tip, side + tip * 0.5f }, out );
		views_lamps_line ( placed, { reach, side }, { reach - tip, side - tip * 0.5f }, out );

	}

}

bool workshop::views_lamps_own ( shell& made, const world::world& in, world::entity one, stock::text& pending ) {

	gui::context& ui = made.ui;
	lathe::light_2d lamp;

	if ( made.chosen.count ( ) > 1 || !world::cells_read ( in, one, in.types.light_2d, lamp ) || lamp.kind == lathe::LIGHT_2D_GLOBAL )
		return false;

	const char* code = world::cells_text ( in, lamp.code );

	if ( code && code [ 0 ] ) {

		const stock::text problem = made.at && made.at->game ? lampwork_problem ( made.lampwork, browsing_root ( *made.at->game ), code ) : stock::text ( );

		if ( !problem.empty ( ) ) {

			int32_t line = gui::label ( ui, problem.get ( ), gui::tone::DANGER );

			gui::keep_start ( ui, line );
			ui.nodes [ line ].inset = PAINT_ARROW + made.look.space_small;
			ui.nodes [ line ].wraps = true;

		}

		return false;

	}

	if ( made.play.playing )
		return true;

	int32_t row = gui::row ( ui, "light code", made.look.space );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, gui::space ( ui, "light code name", 0.0f ), INSPECTOR_NAME_WIDTH, 0.0f );

	if ( shell_button ( made, "Write light code", "light_code" ) )
		pending = action_line ( "light_code" ).entity ( "id", made.selected ).take ( );

	gui::end ( ui );

	return true;

}

void workshop::views_lamps_draw ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height ) {

	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	stock::list < stock::vector3d > outline;

	if ( !views_lamps_lines ( in, one, outline ) )
		return;

	for ( int32_t i = 0; i + 1 < outline.count ( ); i += 2 ) {

		float ax = 0.0f;
		float ay = 0.0f;
		float bx = 0.0f;
		float by = 0.0f;

		views_scene_to_screen ( made.scene.camera, x, y, width, height, outline [ i ].x, outline [ i ].y, ax, ay );
		views_scene_to_screen ( made.scene.camera, x, y, width, height, outline [ i + 1 ].x, outline [ i + 1 ].y, bx, by );
		graphics::canvas_line ( paint, ax, ay, bx, by, 1.0f, accent );

	}

}