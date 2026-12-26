#include "play/region_lines/region_lines.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "world/cells/cells.h"

void play::region_lines_box ( stock::vector3d middle, stock::vector3d half, bool flat, stock::list < stock::vector3d >& out ) {

	for ( int32_t axis = 0; axis < ( flat ? 2 : 3 ); axis++ ) {

		for ( int32_t corner = 0; corner < ( flat ? 2 : 4 ); corner++ ) {

			double side [ 3 ] = { };
			int32_t next = ( axis + 1 ) % ( flat ? 2 : 3 );
			int32_t last = flat ? 2 : ( axis + 2 ) % 3;

			side [ next ] = corner & 1 ? 1.0 : -1.0;
			side [ last ] = flat ? 0.0 : corner & 2 ? 1.0 : -1.0;

			for ( int32_t end = -1; end <= 1; end += 2 ) {

				side [ axis ] = end;
				out.push ( { middle.x + side [ 0 ] * half.x, middle.y + side [ 1 ] * half.y, middle.z + side [ 2 ] * half.z } );

			}

		}

	}

}

bool play::overhead_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::overhead_3d what;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.overhead_3d, what ) )
		return false;

	world::placed_transform placed = drawing_place ( in, one );

	region_lines_box ( { 0.0, what.height * -0.5, 0.0 }, { what.size.x * 0.5, what.height * 0.5, what.size.y * 0.5 }, false, out );

	for ( stock::vector3d& point : out ) {

		stock::vector3 turned = stock::rotate ( placed.rotation, stock::rough ( point ) );

		point = { placed.position.x + turned.x, placed.position.y + turned.y, placed.position.z + turned.z };

	}

	return true;

}

bool play::push_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::push_3d what;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.push_3d, what ) || what.shape == lathe::PUSH_ALL )
		return false;

	world::placed_transform placed = drawing_place ( in, one );
	stock::vector3 half = { what.size.x * 0.5f, what.size.y * 0.5f, what.size.z * 0.5f };

	if ( what.shape == lathe::PUSH_BOX ) {

		region_lines_box ( { 0.0, 0.0, 0.0 }, { half.x, half.y, half.z }, false, out );

	} else {

		for ( int32_t ring = 0; ring < 3; ring++ ) {

			for ( int32_t i = 0; i < PUSH_LINES_RING * 2; i++ ) {

				float angle = static_cast < float > ( ( i + 1 ) / 2 ) * 6.2831853f / static_cast < float > ( PUSH_LINES_RING );
				float side = stock::cos ( angle );
				float other = stock::sin ( angle );

				out.push ( { ( ring == 0 ? 0.0f : side ) * half.x, ( ring == 0 ? side : ring == 1 ? 0.0f : other ) * half.y, ( ring == 2 ? 0.0f : other ) * half.z } );

			}

		}

	}

	for ( stock::vector3d& point : out ) {

		stock::vector3 turned = stock::rotate ( placed.rotation, stock::rough ( point ) * placed.scale );

		point = { placed.position.x + turned.x, placed.position.y + turned.y, placed.position.z + turned.z };

	}

	return true;

}

bool play::region_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	lathe::scene_region what;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.scene_region, what ) || flat != world::world_has ( in, one, in.types.position_2d ) )
		return false;

	stock::vector3d middle = drawing_place ( in, one ).position;
	stock::vector3d half = { what.size.x * 0.5, what.size.y * 0.5, what.size.z * 0.5 };
	double ahead = stock::max ( 0.0f, what.ahead );

	if ( flat )
		middle.z = 0.0;

	region_lines_box ( middle, half, flat, out );

	if ( ahead > 0.0 )
		region_lines_box ( middle, { half.x + ahead, half.y + ahead, half.z + ahead }, flat, out );

	return true;

}