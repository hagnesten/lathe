#include "play/probing/probing.h"
#include "play/bodies/bodies.h"
#include "play/flattening/flatten/flatten.h"
#include "play/sharing/sharing.h"
#include "jobs/gang/gang.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int32_t play::probing_run ( world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	world::entity ignore = probing_ignored ( what );

	if ( what.flat && flatten_find ( in ).valid ( ) ) {

		physics::space space;
		stock::list < world::entity > owners;

		return flatten_space ( in, space, owners ) ? probing_in ( in, space, owners, what, probing_owned ( owners, ignore ), hits, passages, most ) : 0;

	}

	shared_reading shared ( in, what.flat );

	return probing_in ( in, shared.of.space, shared.of.owners, what, sharing_find ( shared.of, ignore ), hits, passages, most );

}

void play::probing_many ( world::world& in, const lathe::probe* list, int32_t count, lathe::hit* hits, jobs::pool* workers ) {

	for ( int32_t i = 0; i < count; i++ )
		hits [ i ] = lathe::hit ( );

	for ( int32_t side = 0; side < 2; side++ ) {

		bool flat = side == 1;
		bool any = false;

		for ( int32_t i = 0; i < count && !any; i++ )
			any = list [ i ].flat == flat;

		if ( !any )
			continue;

		physics::space projected;
		stock::list < world::entity > owners;
		bool flattened = flat && flatten_find ( in ).valid ( );

		if ( flattened && !flatten_space ( in, projected, owners ) )
			continue;

		shared_reading shared ( in, flat );
		const physics::space& space = flattened ? projected : shared.of.space;
		const stock::list < world::entity >& held = flattened ? owners : shared.of.owners;
		jobs::gang gang;

		jobs::gang_add ( gang, count, PROBING_GRAIN );
		jobs::gang_run ( gang, workers, [ & ] ( int32_t, int32_t block, int32_t ) {

			int32_t end = stock::min ( ( block + 1 ) * PROBING_GRAIN, count );

			for ( int32_t i = block * PROBING_GRAIN; i < end; i++ ) {

				if ( list [ i ].flat != flat )
					continue;

				world::entity ignore = probing_ignored ( list [ i ] );

				probing_in ( in, space, held, list [ i ], flattened ? probing_owned ( owners, ignore ) : sharing_find ( shared.of, ignore ), &hits [ i ], nullptr, 1 );

			}

		} );

	}

}

int32_t play::probing_in ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, int32_t skip, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	stock::vector3 toward = { what.direction.x, what.direction.y, what.flat ? 0.0f : what.direction.z };
	physics::pose at;
	physics::query_filter filter;
	physics::query_hit found;
	float length = stock::length ( toward );
	bool moves = length > 0.0f && what.distance > 0.0f;
	stock::vector3 reach = moves ? toward * ( what.distance / length ) : stock::vector3 { };

	at.position = { what.from.x, what.from.y, what.flat ? 0.0f : what.from.z };
	at.rotation = stock::normalize ( stock::quaternion { what.turn.x, what.turn.y, what.turn.z, what.turn.w } );
	filter.layers = what.layers;
	filter.sensors = what.sensors;
	filter.skip = skip;

	if ( what.kind == lathe::PROBE_THROUGH )
		return moves && passages ? probing_through ( in, space, owners, what, reach, filter, passages, most ) : 0;

	if ( !hits || most < 1 )
		return 0;

	bool met = false;

	if ( what.kind == lathe::PROBE_RAY ) {

		met = moves && physics::queries_ray ( space, at.position, at.position + reach, filter, found );

	} else if ( what.kind == lathe::PROBE_NEAREST ) {

		met = what.distance > 0.0f && physics::queries_closest ( space, at.position, what.distance, filter, found );

	} else {

		physics::space room;
		physics::shape form;

		if ( !bodies_shape_3d ( reinterpret_cast < const uint8_t* > ( &what.shape ), { 1.0f, 1.0f, 1.0f }, room, form ) )
			return 0;

		if ( what.flat && form.kind == physics::shape_kind::BOX )
			form.half.z = BODIES_FLAT_DEPTH;

		const physics::hull* solid = physics::space_hull_of ( room, form );

		if ( what.kind == lathe::PROBE_TOUCHING )
			return probing_touching ( in, space, owners, what, form, solid, filter, hits, most );

		met = moves && physics::queries_cast ( space, form, solid, at, reach, filter, found );

	}

	if ( !met )
		return 0;

	world::entity one = probing_owner ( owners, found.body, found.source );

	stock::bytes_copy ( &hits->what, &one, 8 );
	hits->point = { found.point.x, found.point.y, what.flat ? 0.0f : found.point.z };
	hits->normal = { found.normal.x, found.normal.y, what.flat ? 0.0f : found.normal.z };
	hits->distance = what.kind == lathe::PROBE_NEAREST ? found.fraction : found.fraction * what.distance;
	hits->surface = probing_surface ( in, one, what.flat );

	return 1;

}

int32_t play::probing_touching ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, const physics::shape& form, const physics::hull* solid, const physics::query_filter& filter, lathe::hit* hits, int32_t most ) {

	stock::list < int32_t > found;
	physics::pose at;
	int32_t count = 0;

	at.position = { what.from.x, what.from.y, what.flat ? 0.0f : what.from.z };
	at.rotation = stock::normalize ( stock::quaternion { what.turn.x, what.turn.y, what.turn.z, what.turn.w } );
	physics::queries_overlap ( space, form, solid, at, filter, found );

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		world::entity one = owners [ found [ i ] ];

		if ( i > 0 && one == owners [ found [ i - 1 ] ] )
			continue;

		if ( count < most ) {

			hits [ count ] = lathe::hit ( );
			stock::bytes_copy ( &hits [ count ].what, &one, 8 );
			hits [ count ].surface = probing_surface ( in, one, what.flat );

		}

		count++;

	}

	return count;

}

int32_t play::probing_through ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, stock::vector3 reach, const physics::query_filter& filter, lathe::passage* passages, int32_t most ) {

	stock::list < physics::query_passage > found;
	stock::vector3 from = { what.from.x, what.from.y, what.flat ? 0.0f : what.from.z };
	int32_t count = physics::queries_through ( space, from, from + reach, filter, found );

	for ( int32_t i = 0; i < count && i < most; i++ ) {

		const physics::query_passage& one = found [ i ];
		world::entity owner = probing_owner ( owners, one.body, one.source );
		lathe::passage& made = passages [ i ];

		made = lathe::passage ( );
		stock::bytes_copy ( &made.what, &owner, 8 );
		made.enter = { one.enter_point.x, one.enter_point.y, one.enter_point.z };
		made.enter_normal = { one.enter_normal.x, one.enter_normal.y, one.enter_normal.z };
		made.leave = { one.leave_point.x, one.leave_point.y, one.leave_point.z };
		made.leave_normal = { one.leave_normal.x, one.leave_normal.y, one.leave_normal.z };
		made.from = one.enter * what.distance;
		made.to = one.leave * what.distance;
		made.starts_inside = !one.enters;
		made.ends_inside = !one.leaves;
		made.surface = probing_surface ( in, owner, what.flat );

	}

	return count;

}

lathe::probe play::probing_line ( const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore ) {

	lathe::probe made;

	made.from = { from [ 0 ], from [ 1 ], from [ 2 ] };
	made.direction = { direction [ 0 ], direction [ 1 ], direction [ 2 ] };
	made.distance = distance;
	made.layers = layers;
	stock::bytes_copy ( &made.ignore, &ignore, 8 );

	return made;

}

lathe::hit play::probing_first ( int32_t found, const lathe::hit* hits, const lathe::passage* passages ) {

	if ( found <= 0 )
		return { };

	if ( hits )
		return hits [ 0 ];

	return { passages [ 0 ].what, passages [ 0 ].enter, passages [ 0 ].enter_normal, passages [ 0 ].from, passages [ 0 ].surface };

}

world::entity play::probing_ignored ( const lathe::probe& what ) {

	world::entity made;

	stock::bytes_copy ( &made, what.ignore.valid ( ) ? &what.ignore : &what.seer, 8 );

	return made;

}

world::entity play::probing_owner ( const stock::list < world::entity >& owners, int32_t body, uint64_t source ) {

	return source == 0 ? owners [ body ] : world::entity { static_cast < uint32_t > ( source >> 32 ), static_cast < uint32_t > ( source ) };

}

int32_t play::probing_owned ( const stock::list < world::entity >& owners, world::entity one ) {

	for ( int32_t i = 0; one.valid ( ) && i < owners.count ( ); i++ )
		if ( owners [ i ] == one )
			return i;

	return SPACE_NONE;

}

uint32_t play::probing_surface ( const world::world& in, world::entity one, bool flat ) {

	int32_t type = flat && world::world_has ( in, one, in.types.collider_2d ) ? in.types.collider_2d : in.types.collider_3d;
	const uint8_t* cell = world::world_read ( in, one, type );
	world::store_handle name;

	if ( !cell )
		return 0;

	stock::bytes_copy ( &name, cell + ( type == in.types.collider_2d ? __builtin_offsetof ( lathe::collider_2d, surface ) : __builtin_offsetof ( lathe::collider_3d, surface ) ), 8 );

	const char* word = name.valid ( ) ? world::store_text ( in.data, name ) : nullptr;

	return word && *word ? lathe::event_key ( word ) : 0;

}