#include "workshop/latching/latching.h"
#include "models/loading/loading.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "world/cells/cells.h"

void workshop::latching_root ( latch_shelf& shelf, const stock::text& root ) {

	if ( shelf.root == root )
		return;

	shelf.root = root;
	shelf.models.clear ( );

}

void workshop::latching_forget ( latch_shelf& shelf, const stock::text& path ) {

	for ( int32_t i = shelf.models.count ( ) - 1; i >= 0; i-- )
		if ( shelf.models [ i ].path == path || stock::path_join ( shelf.root, shelf.models [ i ].path ) == path )
			shelf.models.remove ( i );

}

const workshop::latch_mesh* workshop::latching_mesh ( latch_shelf& shelf, const world::world& in, world::entity one ) {

	if ( in.types.model_3d >= 0 && world::world_has ( in, one, in.types.model_3d ) ) {

		lathe::model_3d model;

		world::cells_read ( in, one, in.types.model_3d, model );

		return latching_model ( shelf, world::cells_text ( in, model.path ) );

	}

	bool block = in.types.block_3d >= 0 && world::world_has ( in, one, in.types.block_3d );

	if ( !block && ( in.types.mesh_3d < 0 || !world::world_has ( in, one, in.types.mesh_3d ) ) )
		return nullptr;

	if ( shelf.solids.empty ( ) ) {

		graphics::solid_set made;

		graphics::solids_build ( made );

		for ( int32_t s = 0; s < SOLIDS_COUNT; s++ ) {

			const graphics::solid_range& range = made.ranges [ 0 ] [ s ];
			latch_mesh mesh;

			for ( int32_t i = 0; i < range.index_count; i++ ) {

				const graphics::solid_point& point = made.points [ static_cast < int32_t > ( made.indices [ range.first_index + i ] ) ];

				mesh.points.push ( { point.position [ 0 ], point.position [ 1 ], point.position [ 2 ] } );
				mesh.indices.push ( static_cast < uint32_t > ( i ) );

			}

			latching_bounds ( mesh );
			shelf.solids.push ( stock::move ( mesh ) );

		}

	}

	uint32_t shape = 0;

	if ( !block )
		stock::bytes_copy ( &shape, world::world_read ( in, one, in.types.mesh_3d ), 4 );

	return shape < static_cast < uint32_t > ( shelf.solids.count ( ) ) ? &shelf.solids [ static_cast < int32_t > ( shape ) ] : nullptr;

}

const workshop::latch_mesh* workshop::latching_model ( latch_shelf& shelf, const char* path ) {

	for ( const latch_mesh& kept : shelf.models )
		if ( kept.path == path )
			return kept.points.empty ( ) ? nullptr : &kept;

	if ( shelf.models.count ( ) >= LATCHING_MODELS_MOST )
		shelf.models.remove ( 0 );

	latch_mesh mesh;
	models::model read;
	stock::text why;

	mesh.path = stock::text ( path );

	if ( models::model_load ( stock::path_join ( shelf.root, mesh.path ), read, why ) ) {

		for ( const models::model_vertex& vertex : read.vertices )
			mesh.points.push ( { vertex.position [ 0 ], vertex.position [ 1 ], vertex.position [ 2 ] } );

		mesh.indices = stock::move ( read.indices );
		latching_bounds ( mesh );

	}

	shelf.models.push ( stock::move ( mesh ) );

	return shelf.models.back ( ).points.empty ( ) ? nullptr : &shelf.models.back ( );

}

void workshop::latching_bounds ( latch_mesh& made ) {

	if ( made.points.empty ( ) )
		return;

	made.low = made.points [ 0 ];
	made.high = made.points [ 0 ];

	for ( const stock::vector3& point : made.points ) {

		made.low = { stock::min ( made.low.x, point.x ), stock::min ( made.low.y, point.y ), stock::min ( made.low.z, point.z ) };
		made.high = { stock::max ( made.high.x, point.x ), stock::max ( made.high.y, point.y ), stock::max ( made.high.z, point.z ) };

	}

}

void workshop::latching_place ( const world::placed_transform& placed, stock::vector3 local, double* out ) {

	const double center [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };

	handling_offset ( center, stock::rotate ( placed.rotation, { local.x * placed.scale.x, local.y * placed.scale.y, local.z * placed.scale.z } ), 1.0f, out );

}

bool workshop::latching_counts ( const world::world& in, uint32_t scene, world::entity without, world::entity one ) {

	return one.valid ( ) && world::scene_within ( in, one, scene ) && world::world_shown ( in, one ) && one != without && !world::hierarchy_descends ( in, one, without );

}

bool workshop::latching_corner ( latch_shelf& shelf, const world::world& in, world::entity one, const handle_view& view, float px, float py, float& reach, latch_spot& out ) {

	const latch_mesh* mesh = latching_mesh ( shelf, in, one );
	bool found = false;

	if ( !mesh )
		return false;

	world::placed_transform placed = play::drawing_place ( in, one );

	for ( const stock::vector3& point : mesh->points ) {

		double at [ 3 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;

		latching_place ( placed, point, at );

		if ( !handling_screen ( view, at, sx, sy ) )
			continue;

		float gap = stock::sqrt ( ( sx - px ) * ( sx - px ) + ( sy - py ) * ( sy - py ) );
		stock::vector3 away = { static_cast < float > ( at [ 0 ] - view.eye [ 0 ] ), static_cast < float > ( at [ 1 ] - view.eye [ 1 ] ), static_cast < float > ( at [ 2 ] - view.eye [ 2 ] ) };
		float depth = stock::length ( away );
		bool level = found && stock::abs ( gap - reach ) < 0.5f;

		if ( gap > reach + ( level ? 0.5f : 0.0f ) || ( level && depth >= out.distance ) )
			continue;

		reach = stock::min ( reach, gap );
		out.on = one;
		out.distance = depth;
		found = true;

		for ( int32_t a = 0; a < 3; a++ )
			out.at [ a ] = at [ a ];

	}

	return found;

}

bool workshop::latching_corner_near ( latch_shelf& shelf, const world::world& in, uint32_t scene, world::entity without, const handle_view& view, float px, float py, latch_spot& out ) {

	float reach = LATCHING_REACH;
	bool found = false;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		latch_spot spot;

		if ( !latching_counts ( in, scene, without, one ) || !latching_corner ( shelf, in, one, view, px, py, reach, spot ) )
			continue;

		out = spot;
		found = true;

	}

	return found;

}

bool workshop::latching_crosses ( const latch_mesh& mesh, stock::vector3 from, stock::vector3 toward, float most ) {

	const float start [ 3 ] = { from.x, from.y, from.z };
	const float way [ 3 ] = { toward.x, toward.y, toward.z };
	const float low [ 3 ] = { mesh.low.x, mesh.low.y, mesh.low.z };
	const float high [ 3 ] = { mesh.high.x, mesh.high.y, mesh.high.z };
	float nearest = 0.0f;
	float farthest = most;

	for ( int32_t a = 0; a < 3; a++ ) {

		if ( way [ a ] == 0.0f ) {

			if ( start [ a ] < low [ a ] || start [ a ] > high [ a ] )
				return false;

			continue;

		}

		float one = ( low [ a ] - start [ a ] ) / way [ a ];
		float two = ( high [ a ] - start [ a ] ) / way [ a ];

		nearest = stock::max ( nearest, stock::min ( one, two ) );
		farthest = stock::min ( farthest, stock::max ( one, two ) );

	}

	return nearest <= farthest;

}

bool workshop::latching_strike ( const latch_mesh& mesh, stock::vector3 from, stock::vector3 toward, float& distance, stock::vector3& normal ) {

	bool found = false;

	for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 ) {

		stock::vector3 a = mesh.points [ static_cast < int32_t > ( mesh.indices [ i ] ) ];
		stock::vector3 one = mesh.points [ static_cast < int32_t > ( mesh.indices [ i + 1 ] ) ] - a;
		stock::vector3 two = mesh.points [ static_cast < int32_t > ( mesh.indices [ i + 2 ] ) ] - a;
		stock::vector3 across = stock::cross ( toward, two );
		float share = stock::dot ( one, across );

		if ( share == 0.0f )
			continue;

		stock::vector3 reach = from - a;
		float u = stock::dot ( reach, across ) / share;
		stock::vector3 along = stock::cross ( reach, one );
		float v = stock::dot ( toward, along ) / share;
		float far = stock::dot ( two, along ) / share;

		if ( !( u >= 0.0f && v >= 0.0f && u + v <= 1.0f && far > 0.0f && far < distance ) )
			continue;

		distance = far;
		normal = stock::cross ( one, two );
		found = true;

	}

	return found;

}

bool workshop::latching_surface ( latch_shelf& shelf, const world::world& in, uint32_t scene, world::entity without, const double* from, stock::vector3 toward, latch_spot& out ) {

	bool found = false;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		const latch_mesh* mesh = latching_counts ( in, scene, without, one ) ? latching_mesh ( shelf, in, one ) : nullptr;

		if ( !mesh )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );

		if ( placed.scale.x == 0.0f || placed.scale.y == 0.0f || placed.scale.z == 0.0f )
			continue;

		stock::quaternion back = stock::conjugate ( placed.rotation );
		stock::vector3 start = stock::rotate ( back, { static_cast < float > ( from [ 0 ] - placed.position.x ), static_cast < float > ( from [ 1 ] - placed.position.y ), static_cast < float > ( from [ 2 ] - placed.position.z ) } );
		stock::vector3 way = stock::rotate ( back, toward );
		stock::vector3 normal;

		start = { start.x / placed.scale.x, start.y / placed.scale.y, start.z / placed.scale.z };
		way = { way.x / placed.scale.x, way.y / placed.scale.y, way.z / placed.scale.z };

		if ( !latching_crosses ( *mesh, start, way, out.distance ) || !latching_strike ( *mesh, start, way, out.distance, normal ) )
			continue;

		normal = stock::normalize ( stock::rotate ( placed.rotation, { normal.x / placed.scale.x, normal.y / placed.scale.y, normal.z / placed.scale.z } ) );
		out.normal = stock::dot ( normal, toward ) > 0.0f ? -normal : normal;
		out.on = one;
		handling_offset ( from, toward, out.distance, out.at );
		found = true;

	}

	return found;

}

float workshop::latching_foot ( latch_shelf& shelf, const world::world& in, world::entity one, stock::vector3 normal ) {

	world::placed_transform top = play::drawing_place ( in, one );
	float lowest = 0.0f;
	bool found = false;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity each = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !each.valid ( ) || !world::hierarchy_descends ( in, each, one ) || !world::world_shown ( in, each ) )
			continue;

		const latch_mesh* mesh = latching_mesh ( shelf, in, each );

		if ( !mesh )
			continue;

		world::placed_transform placed = play::drawing_place ( in, each );
		stock::vector3 away = { static_cast < float > ( placed.position.x - top.position.x ), static_cast < float > ( placed.position.y - top.position.y ), static_cast < float > ( placed.position.z - top.position.z ) };
		float middle = stock::dot ( away, normal );

		for ( const stock::vector3& point : mesh->points ) {

			float down = middle + stock::dot ( stock::rotate ( placed.rotation, { point.x * placed.scale.x, point.y * placed.scale.y, point.z * placed.scale.z } ), normal );

			lowest = found ? stock::min ( lowest, down ) : down;
			found = true;

		}

	}

	return -lowest;

}