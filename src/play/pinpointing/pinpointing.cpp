#include "play/pinpointing/pinpointing.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool play::pinpointing_spot ( world::world& in, const lathe::ui_spot_ask& ask, lathe::ui_spot& out ) {

	const uint8_t* seen = in.types.view >= 0 ? world::resource_read ( in, in.types.view ) : nullptr;
	world::entity of = world::cells_link ( in, ask.of );
	world::entity camera = world::cells_link ( in, ask.camera );
	double place [ 3 ] = { ask.place.x, ask.place.y, ask.place.z };
	lathe::view facts;

	out = lathe::ui_spot ( );

	if ( !seen || ( ask.of.valid ( ) && !of.valid ( ) ) || ( ask.camera.valid ( ) && !camera.valid ( ) ) )
		return false;

	stock::bytes_copy ( &facts, seen, sizeof ( facts ) );

	if ( facts.width <= 0 || facts.height <= 0 )
		return false;

	if ( of.valid ( ) ) {

		world::placed_transform placed = drawing_place ( in, of );

		place [ 0 ] += placed.position.x;
		place [ 1 ] += placed.position.y;
		place [ 2 ] += placed.position.z;

	}

	float width = static_cast < float > ( facts.width );
	float height = static_cast < float > ( facts.height );

	return pinpointing_solid ( in, camera, place, width, height, out ) || pinpointing_flat ( in, camera, place [ 0 ], place [ 1 ], width, height, out );

}

bool play::pinpointing_flat ( world::world& in, world::entity camera, double x, double y, float width, float height, lathe::ui_spot& out ) {

	drawing_box box = { 0.0f, 0.0f, width, height };
	drawing_camera found;

	if ( camera.valid ( ) ) {

		lathe::camera_2d lens;

		if ( !world::cells_read ( in, camera, in.types.camera_2d, lens ) || !drawing_part ( lens.view, width, height, box ) )
			return false;

		found = drawing_camera_read ( in, camera, box.width, box.height );

	} else {

		found = drawing_find_camera ( in, width, height );

	}

	drawing_frame frame = drawing_frame_of ( found, box.width, box.height );
	float right = box.width * 0.5f + static_cast < float > ( ( x - frame.x ) * static_cast < double > ( frame.scale ) );
	float down = box.height * 0.5f - static_cast < float > ( ( y - frame.y ) * static_cast < double > ( frame.scale ) );

	out.at = { ( box.left + right ) / width, ( box.top + down ) / height };
	out.seen = right >= 0.0f && down >= 0.0f && right <= box.width && down <= box.height;

	return true;

}

bool play::pinpointing_solid ( world::world& in, world::entity camera, const double* place, float width, float height, lathe::ui_spot& out ) {

	drawing_eye eye;
	drawing_box box = { 0.0f, 0.0f, width, height };
	stock::matrix4 both;

	if ( in.types.camera_3d < 0 || ( camera.valid ( ) && !world::world_has ( in, camera, in.types.camera_3d ) ) )
		return false;

	if ( camera.valid ( ) )
		drawing_eye_read ( in, { camera, world::scene_key ( in, camera ) }, eye );
	else if ( !drawing_find_eye ( in, eye ) )
		return false;

	if ( camera.valid ( ) && !drawing_part ( { eye.part [ 0 ], eye.part [ 1 ], eye.part [ 2 ], eye.part [ 3 ] }, width, height, box ) )
		return false;

	drawing_eye_matrix ( eye, box.width / box.height, &both.columns [ 0 ].x );

	stock::vector4 from = { static_cast < float > ( place [ 0 ] - eye.place.x ), static_cast < float > ( place [ 1 ] - eye.place.y ), static_cast < float > ( place [ 2 ] - eye.place.z ), 1.0f };
	stock::vector4 to = both * from;
	bool behind = to.w <= PINPOINTING_LEAST;
	float deep = stock::max ( stock::abs ( to.w ), PINPOINTING_LEAST );
	float right = to.x / deep;
	float down = -to.y / deep;

	if ( behind ) {

		float size = stock::max ( stock::max ( stock::abs ( right ), stock::abs ( down ) ), PINPOINTING_LEAST );

		right = right / size * 2.0f;
		down = size > PINPOINTING_LEAST ? down / size * 2.0f : 2.0f;

	}

	out.at = { ( box.left + ( right + 1.0f ) * 0.5f * box.width ) / width, ( box.top + ( down + 1.0f ) * 0.5f * box.height ) / height };
	out.distance = stock::length ( stock::vector3 { from.x, from.y, from.z } );
	out.seen = !behind && stock::abs ( right ) <= 1.0f && stock::abs ( down ) <= 1.0f;

	return true;

}