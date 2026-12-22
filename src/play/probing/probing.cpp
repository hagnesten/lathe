#include "play/probing/probing.h"
#include "play/bodies/bodies.h"
#include "play/flattening/flatten/flatten.h"
#include "play/enclosing/enclosing.h"
#include "jobs/gang/gang.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int32_t play::probing_run ( world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	world::entity ignore = probing_ignored ( what );

	if ( what.flat && flatten_find ( in ).valid ( ) ) {

		physics::space space;
		stock::list < world::entity > owners;

		return flatten_space ( in, space, owners ) ? probing_in ( in, space, owners, what, 0, probing_owned ( owners, ignore ), hits, passages, most ) : 0;

	}

	shared_reading shared ( in, what.flat );
	stock::list < probing_room > rooms;

	probing_rooms ( in, shared.of, rooms );

	return probing_everywhere ( in, shared.of.space, shared.of.owners, rooms, what, sharing_find ( shared.of, ignore ), hits, passages, most );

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
		stock::list < probing_room > rooms;
		jobs::gang gang;

		if ( flattened )
			rooms.emplace ( );
		else
			probing_rooms ( in, shared.of, rooms );

		jobs::gang_add ( gang, count, PROBING_GRAIN );
		jobs::gang_run ( gang, workers, [ & ] ( int32_t, int32_t block, int32_t ) {

			int32_t end = stock::min ( ( block + 1 ) * PROBING_GRAIN, count );

			for ( int32_t i = block * PROBING_GRAIN; i < end; i++ ) {

				if ( list [ i ].flat != flat )
					continue;

				world::entity ignore = probing_ignored ( list [ i ] );

				probing_everywhere ( in, space, held, rooms, list [ i ], flattened ? probing_owned ( owners, ignore ) : sharing_find ( shared.of, ignore ), &hits [ i ], nullptr, 1 );

			}

		} );

	}

}

void play::probing_rooms ( const world::world& in, const shared_space& of, stock::list < probing_room >& out ) {

	out.clear ( );
	out.emplace ( );

	for ( int32_t i = 0; i < of.frames.count ( ); i++ ) {

		world::entity one = of.frames [ i ].one;
		lathe::enclosure what;

		if ( !world::entities_alive ( in.entities, one ) || !world::cells_read ( in, one, in.types.enclosure, what ) )
			continue;

		world::placed_transform placed = enclosing_seen ( in, { }, one );
		probing_room& made = out.emplace ( );

		made.one = one;
		made.place = { placed.position.x, placed.position.y, of.flat ? 0.0 : placed.position.z };
		made.turn = stock::normalize ( placed.rotation );
		made.frame = i + 1;

		for ( world::entity at = one; at.valid ( ) && !made.apart; at = enclosing_of ( in, at ) )
			made.apart = world::cells_read ( in, at, in.types.enclosure, what ) && what.apart;

	}

	stock::sort_stable ( out, [ ] ( const probing_room& a, const probing_room& b ) {

		return bodies_key ( a.one ) < bodies_key ( b.one );

	} );

}

int32_t play::probing_everywhere ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const stock::list < probing_room >& rooms, const lathe::probe& what, int32_t skip, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	world::entity within;
	stock::list < lathe::passage > found;
	stock::list < lathe::passage > all;
	bool many = what.kind == lathe::PROBE_TOUCHING;
	int32_t count = 0;

	stock::bytes_copy ( &within, &what.within, 8 );

	if ( rooms.count ( ) == 1 && !within.valid ( ) )
		return probing_in ( in, space, owners, what, 0, skip, hits, passages, most );

	if ( most < 1 )
		return 0;

	for ( const probing_room& room : rooms ) {

		if ( within.valid ( ) ? room.one != within : room.apart )
			continue;

		lathe::probe asked = probing_asked ( room, what );

		if ( what.kind == lathe::PROBE_THROUGH ) {

			found.resize ( most );

			int32_t passed = probing_in ( in, space, owners, asked, room.frame, skip, nullptr, passages ? found.data ( ) : nullptr, most );

			count += passed;

			for ( int32_t i = 0; i < stock::min ( passed, most ); i++ ) {

				lathe::passage& made = all.emplace ( );
				lathe::hit enter = probing_told ( room, { found [ i ].what, found [ i ].enter, found [ i ].enter_normal } );
				lathe::hit leave = probing_told ( room, { found [ i ].what, found [ i ].leave, found [ i ].leave_normal } );

				made = found [ i ];
				made.enter = enter.point;
				made.enter_normal = enter.normal;
				made.leave = leave.point;
				made.leave_normal = leave.normal;

			}

			continue;

		}

		stock::list < lathe::hit > met;
		int32_t room_left = many ? stock::max ( most - count, 1 ) : 1;

		met.resize ( room_left );

		int32_t passed = probing_in ( in, space, owners, asked, room.frame, skip, hits ? met.data ( ) : nullptr, nullptr, room_left );

		for ( int32_t i = 0; many && i < passed && count + i < most; i++ )
			hits [ count + i ] = met [ i ];

		if ( !many && passed > 0 && ( count == 0 || met [ 0 ].distance < hits->distance ) )
			*hits = probing_told ( room, met [ 0 ] );

		count = many ? count + passed : stock::max ( count, passed );

	}

	stock::sort_stable ( all, [ ] ( const lathe::passage& a, const lathe::passage& b ) {

		return a.from < b.from;

	} );

	for ( int32_t i = 0; i < stock::min ( all.count ( ), most ); i++ )
		passages [ i ] = all [ i ];

	return count;

}

lathe::probe play::probing_asked ( const probing_room& in, const lathe::probe& what ) {

	lathe::probe made = what;

	if ( !in.one.valid ( ) )
		return made;

	stock::quaternion back = stock::conjugate ( in.turn );
	stock::vector3 from = stock::rotate ( back, stock::relative ( stock::precise ( stock::vector3 { what.from.x, what.from.y, what.flat ? 0.0f : what.from.z } ), in.place ) );
	stock::vector3 direction = stock::rotate ( back, { what.direction.x, what.direction.y, what.flat ? 0.0f : what.direction.z } );
	stock::quaternion turn = back * stock::quaternion { what.turn.x, what.turn.y, what.turn.z, what.turn.w };

	made.from = { from.x, from.y, from.z };
	made.direction = { direction.x, direction.y, direction.z };
	made.turn = { turn.x, turn.y, turn.z, turn.w };

	return made;

}

lathe::hit play::probing_told ( const probing_room& in, const lathe::hit& met ) {

	lathe::hit made = met;

	if ( !in.one.valid ( ) )
		return made;

	stock::vector3 point = stock::rough ( stock::offset ( in.place, stock::rotate ( in.turn, { met.point.x, met.point.y, met.point.z } ) ) );
	stock::vector3 normal = stock::rotate ( in.turn, { met.normal.x, met.normal.y, met.normal.z } );

	made.point = { point.x, point.y, point.z };
	made.normal = { normal.x, normal.y, normal.z };

	return made;

}

int32_t play::probing_in ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, int32_t frame, int32_t skip, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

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
	filter.frame = frame;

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