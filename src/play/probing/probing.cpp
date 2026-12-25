#include "play/probing/probing.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/attaching/attaching.h"
#include "play/flattening/flatten/flatten.h"
#include "play/moving/moving.h"
#include "play/zoning/zoning.h"
#include "jobs/gang/gang.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int32_t play::probing_run ( world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	return probing_seen ( in, what, hits, passages, most, nullptr );

}

int32_t play::probing_seen ( world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most, const stock::list < world::moved_transform >* moved ) {

	world::entity ignore = probing_ignored ( what );
	stock::list < probing_room > rooms;
	stock::list < physics::moved_body > bodies;

	if ( what.kind == lathe::PROBE_WATER )
		moved = nullptr;

	if ( moved && what.flat && flatten_find ( in ).valid ( ) ) {

		physics::space space;
		stock::list < world::entity > owners;

		if ( !flatten_space ( in, space, owners, moved ) )
			return 0;

		rooms.emplace ( );

		return probing_everywhere ( in, { space, owners, rooms, probing_owned ( owners, ignore ) }, what, hits, passages, most );

	}

	shared_reading shared ( in, what.flat, true );

	probing_rooms ( in, shared.of, rooms, moved );

	if ( moved )
		probing_moved ( in, shared.of, *moved, bodies );

	return probing_everywhere ( in, { shared.of.space, shared.of.owners, rooms, probing_skipped ( shared.of, ignore ), &bodies, &shared.of }, what, hits, passages, most );

}

void play::probing_moved ( const world::world& in, const shared_space& of, const stock::list < world::moved_transform >& moved, stock::list < physics::moved_body >& out ) {

	stock::list < world::entity > open;

	out.clear ( );

	for ( const world::moved_transform& one : moved )
		open.push ( one.one );

	for ( int32_t i = 0; i < open.count ( ); i++ ) {

		world::entity one = open [ i ];
		bool known = false;

		for ( int32_t k = 0; k < i && !known; k++ )
			known = open [ k ] == one;

		if ( known )
			continue;

		const world::entity* below = nullptr;
		int32_t count = world::hierarchy_children ( in, one, below );

		for ( int32_t c = 0; c < count; c++ )
			if ( world::entities_alive ( in.entities, below [ c ] ) )
				open.push ( below [ c ] );

		int32_t body = sharing_find ( of, one );
		world::entity holder = attaching_holder ( in, one, of.flat );

		if ( body != SPACE_NONE ) {

			physics::moved_body& made = out.emplace ( );
			world::placed_transform placed = enclosing_seen ( in, enclosing_of ( in, one ), one, &moved );
			physics::body stood;

			made.body = body;
			stood.place = { physics::frames_split ( { placed.position.x, placed.position.y, of.flat ? 0.0 : placed.position.z }, stood.block ), stock::normalize ( placed.rotation ) };
			physics::bodies_place ( stood, stood.place, stood.block );
			made.block = stood.block;
			made.place = stood.place;

		} else if ( holder.valid ( ) && sharing_find ( of, holder ) != SPACE_NONE ) {

			probing_moved_piece ( in, of, moved, holder, one, out );

		}

	}

}

void play::probing_moved_piece ( const world::world& in, const shared_space& of, const stock::list < world::moved_transform >& moved, world::entity holder, world::entity one, stock::list < physics::moved_body >& out ) {

	stock::list < attached_part > now;
	stock::list < attached_part > then;
	stock::vector3 scale = enclosing_place ( in, holder ).scale;

	attaching_find ( in, holder, scale, of.flat, now );
	attaching_find ( in, holder, scale, of.flat, then, &moved );

	for ( int32_t i = 0; i < now.count ( ); i++ ) {

		if ( now [ i ].one != one || stock::bytes_equal ( &now [ i ].place, &then [ i ].place, sizeof ( world::placed_transform ) ) )
			continue;

		physics::pose stands = { stock::rough ( now [ i ].place.position ), stock::normalize ( now [ i ].place.rotation ) };
		physics::pose stood = { stock::rough ( then [ i ].place.position ), stock::normalize ( then [ i ].place.rotation ) };

		out.push ( { sharing_find ( of, holder ), bodies_key ( one ), { }, physics::pose_multiply ( stood, physics::pose_inverse ( stands ) ) } );

	}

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

		shared_reading shared ( in, flat, true );
		stock::list < probing_room > rooms;
		jobs::gang gang;

		probing_rooms ( in, shared.of, rooms );

		jobs::gang_add ( gang, count, PROBING_GRAIN );
		jobs::gang_run ( gang, workers, [ & ] ( int32_t, int32_t block, int32_t ) {

			int32_t end = stock::min ( ( block + 1 ) * PROBING_GRAIN, count );

			for ( int32_t i = block * PROBING_GRAIN; i < end; i++ ) {

				if ( list [ i ].flat != flat )
					continue;

				probing_everywhere ( in, { shared.of.space, shared.of.owners, rooms, probing_skipped ( shared.of, probing_ignored ( list [ i ] ) ), nullptr, &shared.of }, list [ i ], &hits [ i ], nullptr, 1 );

			}

		} );

	}

}

void play::probing_rooms ( const world::world& in, const shared_space& of, stock::list < probing_room >& out, const stock::list < world::moved_transform >* moved ) {

	out.clear ( );
	out.emplace ( );

	for ( int32_t i = 0; i < of.frames.count ( ); i++ ) {

		world::entity one = of.frames [ i ].one;
		lathe::enclosure what;

		if ( !world::entities_alive ( in.entities, one ) || !world::cells_read ( in, one, in.types.enclosure, what ) )
			continue;

		world::placed_transform placed = enclosing_seen ( in, { }, one, moved );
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

int32_t play::probing_everywhere ( const world::world& in, const probing_sight& sight, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	world::entity within;
	stock::list < lathe::passage > found;
	stock::list < lathe::passage > all;
	bool many = what.kind == lathe::PROBE_TOUCHING;
	int32_t count = 0;

	stock::bytes_copy ( &within, &what.within, 8 );

	if ( sight.rooms.count ( ) == 1 && !within.valid ( ) )
		return probing_in ( in, sight, what, 0, hits, passages, most );

	if ( most < 1 )
		return 0;

	for ( const probing_room& room : sight.rooms ) {

		if ( within.valid ( ) ? room.one != within : room.apart )
			continue;

		lathe::probe asked = probing_asked ( room, what );

		if ( what.kind == lathe::PROBE_THROUGH ) {

			found.resize ( most );

			int32_t passed = probing_in ( in, sight, asked, room.frame, nullptr, passages ? found.data ( ) : nullptr, most );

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

		int32_t passed = probing_in ( in, sight, asked, room.frame, hits ? met.data ( ) : nullptr, nullptr, room_left );

		for ( int32_t i = 0; many && i < passed && count + i < most; i++ )
			hits [ count + i ] = met [ i ];

		if ( !many && passed > 0 && ( count == 0 || probing_closer ( what, met [ 0 ], *hits ) ) )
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

physics::pose play::probing_start ( const lathe::probe& what, stock::vector3& block ) {

	physics::pose made;

	made.position = physics::frames_split ( stock::precise ( stock::vector3 { what.from.x, what.from.y, what.flat ? 0.0f : what.from.z } ), block );
	made.rotation = stock::normalize ( stock::quaternion { what.turn.x, what.turn.y, what.turn.z, what.turn.w } );

	return made;

}

lathe::vector3 play::probing_point ( stock::vector3 point, stock::vector3 block ) {

	point = point + block;

	return { point.x, point.y, point.z };

}

int32_t play::probing_in ( const world::world& in, const probing_sight& sight, const lathe::probe& what, int32_t frame, lathe::hit* hits, lathe::passage* passages, int32_t most ) {

	stock::vector3 toward = { what.direction.x, what.direction.y, what.flat ? 0.0f : what.direction.z };
	physics::pose at;
	physics::query_filter filter;
	physics::query_hit found;
	float length = stock::length ( toward );
	bool moves = length > 0.0f && what.distance > 0.0f;
	stock::vector3 reach = moves ? toward * ( what.distance / length ) : stock::vector3 { };

	at = probing_start ( what, filter.block );
	filter.layers = what.layers;
	filter.sensors = what.sensors;
	filter.skip = sight.skip;
	filter.frame = frame;
	filter.moved = sight.moved;

	if ( what.kind == lathe::PROBE_THROUGH )
		return moves && passages ? probing_through ( in, sight.space, sight.owners, what, reach, filter, passages, most ) : 0;

	if ( !hits || most < 1 )
		return 0;

	if ( what.kind == lathe::PROBE_WATER )
		return probing_water ( in, sight, what, frame, *hits );

	bool met = false;

	if ( what.kind == lathe::PROBE_RAY ) {

		met = moves && physics::queries_ray ( sight.space, at.position, at.position + reach, filter, found );

	} else if ( what.kind == lathe::PROBE_NEAREST ) {

		met = what.distance > 0.0f && physics::queries_closest ( sight.space, at.position, what.distance, filter, found );

	} else {

		physics::space room;
		physics::shape form;

		if ( !bodies_shape_3d ( reinterpret_cast < const uint8_t* > ( &what.shape ), { 1.0f, 1.0f, 1.0f }, room, form ) )
			return 0;

		if ( what.flat && form.kind == physics::shape_kind::BOX )
			form.half.z = BODIES_FLAT_DEPTH;

		const physics::hull* solid = physics::space_hull_of ( room, form );

		if ( what.kind == lathe::PROBE_TOUCHING )
			return probing_touching ( in, sight.space, sight.owners, what, form, solid, filter, hits, most );

		met = moves && physics::queries_cast ( sight.space, form, solid, at, reach, filter, found );

	}

	if ( !met )
		return 0;

	world::entity one = probing_owner ( sight.owners, found.body, found.source );

	stock::bytes_copy ( &hits->what, &one, 8 );
	hits->point = probing_point ( found.point, filter.block );

	if ( what.flat )
		hits->point.z = 0.0f;

	hits->normal = { found.normal.x, found.normal.y, what.flat ? 0.0f : found.normal.z };
	hits->distance = what.kind == lathe::PROBE_NEAREST ? found.fraction : found.fraction * what.distance;
	hits->surface = probing_surface ( in, one, what.flat );

	return 1;

}

int32_t play::probing_water ( const world::world& in, const probing_sight& sight, const lathe::probe& what, int32_t frame, lathe::hit& out ) {

	stock::list < world::entity > zones;
	stock::list < int32_t > found;
	physics::query_filter filter;
	physics::shape drop;
	int32_t count = 0;

	if ( !sight.shared )
		return 0;

	physics::pose at = probing_start ( what, filter.block );

	at.rotation = stock::quaternion ( );
	drop.kind = physics::shape_kind::SPHERE;
	drop.radius = PROBING_DIP;
	filter.layers = what.layers;
	filter.sensors = true;
	filter.frame = frame;
	moving_gather ( in, what.flat ? in.types.force_zone_2d : in.types.force_zone_3d, zones );

	for ( world::entity one : zones ) {

		physics::zone made;
		physics::pose dipped = at;

		if ( !zoning_read ( in, *sight.shared, one, made ) || made.kind != physics::zone_kind::WATER || made.frame != frame )
			continue;

		physics::water_line line = physics::zones_surface ( sight.space, made );
		float depth = line.height - stock::dot ( line.up, at.position + ( filter.block - made.block ) );

		if ( depth < -stock::max ( what.distance, 0.0f ) || ( count > 0 && depth <= out.distance ) )
			continue;

		dipped.position = dipped.position + line.up * stock::min ( depth - 2.0f * PROBING_DIP, 0.0f );

		if ( made.body != SPACE_NONE ) {

			physics::queries_overlap ( sight.space, drop, nullptr, dipped, filter, found );

			if ( !found.has ( made.body ) )
				continue;

		}

		out = lathe::hit ( );
		stock::bytes_copy ( &out.what, &one, 8 );
		out.point = probing_point ( at.position + line.up * depth, filter.block );
		out.normal = { line.up.x, line.up.y, line.up.z };
		out.distance = depth;
		out.surface = probing_surface ( in, one, what.flat );
		count = 1;

	}

	return count;

}

bool play::probing_closer ( const lathe::probe& what, const lathe::hit& one, const lathe::hit& than ) {

	return what.kind == lathe::PROBE_WATER ? one.distance > than.distance : one.distance < than.distance;

}

int32_t play::probing_touching ( const world::world& in, const physics::space& space, const stock::list < world::entity >& owners, const lathe::probe& what, const physics::shape& form, const physics::hull* solid, const physics::query_filter& filter, lathe::hit* hits, int32_t most ) {

	stock::list < int32_t > found;
	stock::vector3 block;
	physics::pose at;
	int32_t count = 0;

	at = probing_start ( what, block );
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
	stock::vector3 block;
	stock::vector3 from = probing_start ( what, block ).position;
	int32_t count = physics::queries_through ( space, from, from + reach, filter, found );

	for ( int32_t i = 0; i < count && i < most; i++ ) {

		const physics::query_passage& one = found [ i ];
		world::entity owner = probing_owner ( owners, one.body, one.source );
		lathe::passage& made = passages [ i ];

		made = lathe::passage ( );
		stock::bytes_copy ( &made.what, &owner, 8 );
		made.enter = probing_point ( one.enter_point, block );
		made.enter_normal = { one.enter_normal.x, one.enter_normal.y, one.enter_normal.z };
		made.leave = probing_point ( one.leave_point, block );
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

int32_t play::probing_skipped ( const shared_space& of, world::entity one ) {

	return of.projected ? probing_owned ( of.owners, one ) : sharing_find ( of, one );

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