#include "play/pour_looks/pour_looks.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "play/bodies/bodies.h"
#include "play/draping/draping.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "play/pouring/pouring.h"
#include "play/forming/forming.h"
#include "play/zone_lines/zone_lines.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

void play::pour_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	stock::list < world::entity > found;
	stock::list < pour > all;

	moving_gather ( in, in.types.drops_3d, found );

	if ( !found.empty ( ) )
		pouring_read ( in, all );

	for ( world::entity one : found ) {

		stock::list < stock::vector3 > points;
		stock::vector3 from;
		graphics::mesh_item item;
		pour_liquid how;

		if ( !framing_shown ( in, one, sees ) || !pouring_shown ( in, one, all, points, from ) || points.empty ( ) )
			continue;

		pouring_look_up ( in, one, how );
		item.sheet = forming_find_pool ( points, how.what.spacing );
		item.metal = how.what.metal;
		item.rough = how.what.rough;
		item.blend = how.what.color.w < 1.0f ? MESH_BLEND_ALPHA : MESH_BLEND_OPAQUE;
		gpu::format_srgb_light ( &how.what.color.x, item.color );

		stock::matrix4 model = stock::transform_matrix ( enclosing_drawn ( in, enclosing_of ( in, one ), stock::precise ( from ), origin ) );

		stock::bytes_copy ( item.model, &model, 64 );
		out.push ( item );

	}

}

bool play::pour_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	pour_liquid how;

	out.clear ( );

	if ( pouring_look_up ( in, one, how ) )
		pour_looks_cage ( in, one, how.size, out );

	if ( in.types.liquid_meter_3d >= 0 && world::world_has ( in, one, in.types.liquid_meter_3d ) ) {

		lathe::liquid_meter_3d what;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.liquid_meter_3d ), sizeof ( what ) );
		pour_looks_cage ( in, one, { what.size.x, what.size.y, what.size.z }, out );

	}

	if ( in.types.liquid_spout_3d >= 0 && world::world_has ( in, one, in.types.liquid_spout_3d ) ) {

		lathe::liquid_spout_3d what;
		physics::far_pose place = draping_place ( in, { }, one );
		stock::vector3d origin = physics::frames_whole ( place.at.position, place.block );

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.liquid_spout_3d ), sizeof ( what ) );
		place.at.position = { };

		for ( int32_t axis = what.flow < 0.0f ? 0 : 1; axis < ( what.flow < 0.0f ? 3 : 2 ); axis++ )
			bodies_ring ( place.at, { }, what.radius, axis, origin, out );

		if ( what.flow > 0.0f )
			zone_lines_arrow ( place.at, { }, { 0.0f, -1.0f, 0.0f }, false, origin, out );

	}

	return !out.empty ( );

}

void play::pour_looks_cage ( const world::world& in, world::entity one, stock::vector3 size, stock::list < stock::vector3d >& out ) {

	physics::space scratch;
	physics::shape form;
	physics::far_pose place = draping_place ( in, { }, one );
	stock::vector3d origin = physics::frames_whole ( place.at.position, place.block );

	form.half = size * 0.5f;
	place.at.position = { };

	if ( size.x > 0.0f && size.y > 0.0f && size.z > 0.0f )
		bodies_form_lines ( scratch, form, place.at, origin, out );

}

bool play::pour_looks_box ( const world::world& in, world::entity one, physics::bounds& out ) {

	stock::list < pour > all;
	stock::list < stock::vector3 > points;
	stock::vector3 from;

	out = physics::bounds ( );
	pouring_read ( in, all );

	if ( !pouring_shown ( in, one, all, points, from ) )
		return false;

	for ( stock::vector3 point : points )
		out = physics::bounds_add ( out, stock::rough ( enclosing_point ( in, enclosing_of ( in, one ), physics::frames_whole ( point, from ) ) ) );

	return !points.empty ( );

}