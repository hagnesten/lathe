#include "workshop/views/plugging/plugging.h"
#include "workshop/views/space/space.h"
#include "play/drawing/drawing.h"
#include "stock/math/quaternions/quaternions.h"

void workshop::views_plugging_lines ( const world::world& in, const double* eye, stock::list < graphics::mesh_line >& out ) {

	const float color [ 4 ] = { 0.35f, 0.72f, 0.95f, 0.9f };
	const float half = PLUGGING_VIEW_HALF;
	const float tip = -PLUGGING_VIEW_ARROW;
	const float head = PLUGGING_VIEW_HEAD;
	const stock::vector3 ends [ 7 ] [ 2 ] = {
		{ { -half, -half, 0.0f }, { half, -half, 0.0f } },
		{ { half, -half, 0.0f }, { half, half, 0.0f } },
		{ { half, half, 0.0f }, { -half, half, 0.0f } },
		{ { -half, half, 0.0f }, { -half, -half, 0.0f } },
		{ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, tip } },
		{ { 0.0f, 0.0f, tip }, { -head, 0.0f, tip + head } },
		{ { 0.0f, 0.0f, tip }, { head, 0.0f, tip + head } }
	};

	if ( in.types.snap_3d < 0 )
		return;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !world::world_has ( in, one, in.types.snap_3d ) || !world::world_shown ( in, one ) )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );

		for ( const stock::vector3 ( &line ) [ 2 ] : ends ) {

			double at [ 2 ] [ 3 ] = { };

			for ( int32_t i = 0; i < 2; i++ ) {

				stock::vector3 turned = stock::rotate ( placed.rotation, line [ i ] );

				at [ i ] [ 0 ] = placed.position.x + static_cast < double > ( turned.x );
				at [ i ] [ 1 ] = placed.position.y + static_cast < double > ( turned.y );
				at [ i ] [ 2 ] = placed.position.z + static_cast < double > ( turned.z );

			}

			views_space_line ( out, eye, at [ 0 ], at [ 1 ], color );

		}

	}

}