#include "tests/shared_space_tests/shared_space_tests.h"
#include "tests/flatten_tests/flatten_tests.h"
#include "physics/dynamics/pieces/pieces.h"
#include "physics/dynamics/queries/queries.h"
#include "play/bodies/bodies.h"
#include "play/probing/probing.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "play/flattening/flatten/flatten.h"
#include "play/tiling/tiling.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "world/snapshots/snapshots.h"
#include "sdk/lathe/lathe.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint32_t tests::sharing_dice::roll ( uint32_t sides ) {

	state = state * 1664525u + 1013904223u;

	return ( state >> 8 ) % sides;

}

double tests::sharing_dice::spread ( double reach ) {

	return ( roll ( 2001 ) * 0.001 - 1.0 ) * reach;

}

bool tests::sharing_same_body ( const play::shared_space& a, int32_t i, const play::shared_space& b, int32_t j ) {

	const physics::body& one = a.space.bodies [ i ];
	const physics::body& two = b.space.bodies [ j ];
	int32_t pieces = physics::pieces_count ( a.space, one );
	bool solid = pieces == physics::pieces_count ( b.space, two );

	auto same = [ ] ( const auto& x, const auto& y ) {

		return stock::bytes_equal ( &x, &y, sizeof ( x ) );

	};

	for ( int32_t p = 0; p < pieces && solid; p++ ) {

		const physics::shape& mine = physics::pieces_at ( a.space, one, p );
		const physics::shape& other = physics::pieces_at ( b.space, two, p );
		const physics::hull* first = physics::space_hull_of ( a.space, mine );
		const physics::hull* second = physics::space_hull_of ( b.space, other );

		solid = ( first != nullptr ) == ( second != nullptr ) && mine.kind == other.kind && mine.source == other.source && same ( mine.offset, other.offset ) && same ( mine.half, other.half ) && same ( mine.radius, other.radius );

		if ( solid && first && second )
			solid = first->points.count ( ) == second->points.count ( ) && stock::bytes_equal ( first->points.data ( ), second->points.data ( ), first->points.count ( ) * static_cast < int64_t > ( sizeof ( stock::vector3 ) ) );

	}

	return solid && one.key == two.key && one.kind == two.kind && one.sleeping == two.sleeping && one.has_shape == two.has_shape && one.locks == two.locks
		&& same ( one.place, two.place ) && same ( one.center, two.center ) && same ( one.velocity, two.velocity ) && same ( one.angular_velocity, two.angular_velocity )
		&& same ( one.mass, two.mass ) && same ( one.inverse_inertia, two.inverse_inertia ) && same ( one.sleep_time, two.sleep_time ) && same ( one.reach, two.reach )
		&& same ( one.box, two.box ) && one.collider.kind == two.collider.kind && same ( one.collider.half, two.collider.half ) && same ( one.collider.radius, two.collider.radius )
		&& one.collider.layer == two.collider.layer && one.collider.sensor == two.collider.sensor;

}

bool tests::sharing_same ( world::world& game, bool flat, stock::text& why ) {

	play::shared_reading kept ( game, flat );
	play::shared_space fresh;
	stock::writer line;

	fresh.flat = flat;
	play::sharing_refresh ( game, fresh );

	physics::space_put_in_order ( kept.of.space );
	physics::space_put_in_order ( fresh.space );

	const stock::list < int32_t >& first = kept.of.space.order;
	const stock::list < int32_t >& second = fresh.space.order;

	if ( first.count ( ) != second.count ( ) ) {

		line.number ( first.count ( ) ).add ( " bodies were kept where the world has " ).number ( second.count ( ) );
		why = line.take ( );

		return false;

	}

	for ( int32_t i = 0; i < first.count ( ); i++ ) {

		if ( sharing_same_body ( kept.of, first [ i ], fresh, second [ i ] ) )
			continue;

		line.add ( "the kept body of entity " ).number ( fresh.owners [ second [ i ] ].index ).add ( " differs from a fresh one" );
		why = line.take ( );

		return false;

	}

	if ( !physics::tree_valid ( kept.of.space.broad ) || kept.of.space.broad.leaves != fresh.space.broad.leaves ) {

		why = stock::text ( "the kept tree does not hold every body once" );

		return false;

	}

	return true;

}

void tests::sharing_edit ( bodies_bench& bench, stock::list < world::entity >& things, sharing_dice& dice ) {

	world::world& game = bench.game;
	int32_t at = static_cast < int32_t > ( dice.roll ( static_cast < uint32_t > ( things.count ( ) ) ) );
	world::entity one = things [ at ];
	bool flat = world::world_has ( game, one, game.types.position_2d );

	switch ( dice.roll ( 12 ) ) {

		case 10:
		case 11: {

			uint8_t* cell = world::world_write ( game, one, flat ? game.types.collider_2d : game.types.collider_3d );

			if ( cell )
				cell [ flat ? __builtin_offsetof ( lathe::collider_2d, part ) : __builtin_offsetof ( lathe::collider_3d, part ) ] ^= 1;

			break;

		}

		case 0: {

			const double place [ 3 ] = { dice.spread ( 9.0 ), dice.spread ( 9.0 ), dice.spread ( 9.0 ) };

			stock::bytes_copy ( world::world_write ( game, one, flat ? game.types.position_2d : game.types.position ), place, flat ? 16 : 24 );

			break;

		}

		case 1: {

			const float size [ 3 ] = { static_cast < float > ( 1.0 + dice.spread ( 0.5 ) ), static_cast < float > ( 1.0 + dice.spread ( 0.5 ) ), 1.0f };

			stock::bytes_copy ( world::world_add ( game, one, flat ? game.types.scale_2d : game.types.scale ), size, flat ? 8 : 12 );

			break;

		}

		case 2: {

			uint32_t shape = dice.roll ( flat ? 3 : 5 );
			uint8_t* cell = world::world_write ( game, one, flat ? game.types.collider_2d : game.types.collider_3d );

			if ( cell )
				stock::bytes_copy ( cell, &shape, 4 );

			break;

		}

		case 3:

			world::hierarchy_destroy_tree ( game, one );

			for ( int32_t i = things.count ( ) - 1; i >= 0; i-- )
				if ( !world::entities_alive ( game.entities, things [ i ] ) )
					things.remove ( i );

			break;

		case 4:
		case 5:

			things.push ( dice.roll ( 2 ) ? bodies_solid ( game, dice.spread ( 9.0 ), dice.spread ( 9.0 ), dice.spread ( 9.0 ), dice.roll ( 5 ), dice.roll ( 2 ) == 0 ) : bodies_flat ( game, dice.spread ( 9.0 ), dice.spread ( 9.0 ), dice.roll ( 3 ), dice.roll ( 2 ) == 0 ) );

			break;

		case 6: {

			int32_t type = flat ? game.types.rigid_body_2d : game.types.rigid_body_3d;

			if ( world::world_has ( game, one, type ) )
				world::world_remove ( game, one, type );
			else
				world::world_add ( game, one, type );

			break;

		}

		case 7: {

			world::entity above = things [ static_cast < int32_t > ( dice.roll ( static_cast < uint32_t > ( things.count ( ) ) ) ) ];

			if ( !world::hierarchy_descends ( game, above, one ) )
				world::hierarchy_set_parent ( game, one, above, 0 );

			break;

		}

		case 8: {

			lathe::handover_2d state;

			state.free = dice.roll ( 2 ) == 0;
			stock::bytes_copy ( world::world_add ( game, one, game.types.handover_2d ), &state, sizeof ( state ) );

			break;

		}

		default:

			bodies_run ( bench, 1 );

			break;

	}

	if ( things.count ( ) < 4 )
		things.push ( bodies_solid ( game, dice.spread ( 9.0 ), 2.0, 0.0, TYPES_COLLIDER_CYLINDER, true ) );

}

void tests::sharing_keeps_up_with_any_edit ( check& report ) {

	bodies_bench bench;
	stock::list < world::entity > things;
	sharing_dice dice;
	stock::text why;
	int32_t round = 0;
	bool same = true;

	bodies_bench_start ( bench );

	for ( int32_t i = 0; i < 24; i++ )
		things.push ( i % 2 ? bodies_solid ( bench.game, i * 1.5 - 9.0, 1.0, 0.0, static_cast < uint32_t > ( i % 5 ), i % 3 != 0 ) : bodies_flat ( bench.game, i * 1.5 - 9.0, 1.0, static_cast < uint32_t > ( i % 3 ), i % 3 != 0 ) );

	for ( ; round < SHARING_ROUNDS && same; round++ ) {

		for ( uint32_t edits = 1 + dice.roll ( 4 ); edits > 0; edits-- )
			sharing_edit ( bench, things, dice );

		same = sharing_same ( bench.game, false, why ) && sharing_same ( bench.game, true, why );

	}

	stock::writer line;

	line.add ( "after each of 400 rounds of moving, resizing, reshaping, adding, removing, parenting and stepping, the shared space holds what a fresh one would" );

	if ( !same )
		line.add ( ": in round " ).number ( round ).add ( " " ).add ( why );

	report.expect ( same, line.get ( ) );

}

bool tests::sharing_same_answers ( world::world& game, bool flat, sharing_dice& dice, int32_t& met, stock::text& why ) {

	play::shared_reading kept ( game, flat, true );
	play::shared_space fresh;
	physics::query_filter filter;
	physics::shape probe;

	fresh.flat = flat;
	fresh.projected = kept.of.projected;
	play::sharing_refresh ( game, fresh );
	probe.kind = physics::shape_kind::SPHERE;
	probe.radius = 0.5f;

	auto coarse = [ & ] ( ) {

		return static_cast < float > ( dice.roll ( 41 ) ) * 0.5f - 10.0f;

	};

	auto same = [ ] ( const physics::query_hit& a, const physics::query_hit& b ) {

		return a.hit == b.hit && a.key == b.key && a.source == b.source && stock::bytes_equal ( &a.fraction, &b.fraction, sizeof ( float ) ) && stock::bytes_equal ( &a.point, &b.point, sizeof ( stock::vector3 ) ) && stock::bytes_equal ( &a.normal, &b.normal, sizeof ( stock::vector3 ) );

	};

	for ( int32_t i = 0; i < SHARING_QUESTIONS; i++ ) {

		stock::vector3 from = { coarse ( ), coarse ( ), flat ? 0.0f : static_cast < float > ( dice.roll ( 5 ) ) - 2.0f };
		stock::vector3 to = from;
		uint32_t along = dice.roll ( flat ? 2 : 3 );
		physics::query_hit first;
		physics::query_hit second;
		stock::list < int32_t > near_first;
		stock::list < int32_t > near_second;
		physics::pose at;

		( along == 0 ? to.x : along == 1 ? to.y : to.z ) += dice.roll ( 2 ) ? 20.0f : -20.0f;
		at.position = from;
		physics::queries_ray ( kept.of.space, from, to, filter, first );
		physics::queries_ray ( fresh.space, from, to, filter, second );
		met += first.hit ? 1 : 0;

		bool alike = same ( first, second );

		physics::queries_cast ( kept.of.space, probe, nullptr, at, to - from, filter, first );
		physics::queries_cast ( fresh.space, probe, nullptr, at, to - from, filter, second );
		alike = alike && same ( first, second );
		physics::queries_overlap ( kept.of.space, probe, nullptr, at, filter, near_first );
		physics::queries_overlap ( fresh.space, probe, nullptr, at, filter, near_second );
		alike = alike && near_first.count ( ) == near_second.count ( );

		for ( int32_t n = 0; n < near_first.count ( ) && alike; n++ )
			alike = kept.of.space.bodies [ near_first [ n ] ].key == fresh.space.bodies [ near_second [ n ] ].key;

		if ( alike )
			continue;

		stock::writer line;

		line.add ( flat ? "2D" : "3D" ).add ( " question " ).number ( i ).add ( " is answered otherwise by a fresh space" );
		why = line.take ( );

		return false;

	}

	return true;

}

void tests::sharing_crowd ( world::world& game, stock::list < world::entity >& things, sharing_dice& dice ) {

	things.clear ( );

	for ( int32_t i = 0; i < SHARING_CROWD; i++ ) {

		double x = static_cast < double > ( dice.roll ( 9 ) ) * 2.0 - 8.0;
		double y = static_cast < double > ( dice.roll ( 9 ) ) * 2.0 - 8.0;

		things.push ( i % 2 ? bodies_solid ( game, x, y, static_cast < double > ( dice.roll ( 3 ) ) * 2.0 - 2.0, TYPES_COLLIDER_BOX, false ) : bodies_flat ( game, x, y, dice.roll ( 2 ), false ) );

	}

	lathe::tile_map_2d tiles;
	world::entity map = world::world_create ( game );
	const double corner [ 2 ] = { -8.0, -8.0 };

	tiles.width = 16;
	tiles.height = 16;
	tiles.cell = { 1.0f, 1.0f };
	tiles.solid = true;
	stock::bytes_copy ( world::world_add ( game, map, game.types.position_2d ), corner, 16 );
	stock::bytes_copy ( world::world_add ( game, map, game.types.tile_map_2d ), &tiles, sizeof ( tiles ) );

	for ( int32_t i = 0; i < 60; i++ )
		play::tiling_set ( game, map, static_cast < int32_t > ( dice.roll ( 16 ) ), static_cast < int32_t > ( dice.roll ( 16 ) ), 1 );

	things.push ( map );

}

void tests::sharing_answers_as_a_fresh_space ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::list < world::entity > things;
	stock::list < world::entity > remembered;
	world::snapshot before;
	sharing_dice dice;
	stock::text why;
	int32_t met [ 3 ] = { };
	int32_t round = 0;
	bool same = true;

	bodies_bench_start ( bench );
	sharing_crowd ( game, things, dice );

	for ( ; round < SHARING_ROUNDS && same; round++ ) {

		if ( round == SHARING_ROUNDS / 4 ) {

			world::snapshot_take ( game, before );
			remembered = things;

		}

		if ( round == SHARING_ROUNDS / 2 ) {

			report.expect ( world::snapshot_restore ( game, before ), "the world goes back a hundred rounds" );
			things = remembered;

		} else if ( round == SHARING_ROUNDS * 3 / 4 ) {

			for ( world::entity one : things )
				world::world_destroy ( game, one );

			sharing_crowd ( game, things, dice );

		} else {

			world::entity one = things [ static_cast < int32_t > ( dice.roll ( SHARING_CROWD ) ) ];
			world::entity other = things [ static_cast < int32_t > ( dice.roll ( SHARING_CROWD ) ) ];
			bool flat = world::world_has ( game, one, game.types.position_2d );
			int32_t type = flat ? game.types.position_2d : game.types.position;

			if ( flat != world::world_has ( game, other, game.types.position_2d ) )
				play::tiling_set ( game, things.back ( ), static_cast < int32_t > ( dice.roll ( 16 ) ), static_cast < int32_t > ( dice.roll ( 16 ) ), dice.roll ( 2 ) );
			else if ( !( one == other ) && dice.roll ( 10 ) == 0 )
				world::world_remove ( game, one, flat ? game.types.collider_2d : game.types.collider_3d );
			else if ( world::world_has ( game, other, flat ? game.types.collider_2d : game.types.collider_3d ) ) {

				double place [ 3 ] = { };
				uint8_t collider [ TYPES_COLLIDER_3D_SIZE ] = { };
				int32_t shape = flat ? game.types.collider_2d : game.types.collider_3d;
				int32_t size = flat ? TYPES_COLLIDER_2D_SIZE : TYPES_COLLIDER_3D_SIZE;

				stock::bytes_copy ( place, world::world_read ( game, other, type ), flat ? 16 : 24 );
				stock::bytes_copy ( collider, world::world_read ( game, other, shape ), size );
				stock::bytes_copy ( world::world_write ( game, one, type ), place, flat ? 16 : 24 );
				stock::bytes_copy ( world::world_add ( game, one, shape ), collider, size );

			}

		}

		same = sharing_same_answers ( game, false, dice, met [ 0 ], why ) && sharing_same_answers ( game, true, dice, met [ 1 ], why );

	}

	stock::writer line;

	line.add ( "after each of 400 rounds of stacking bodies in one place, taking colliders away and back, setting tiles, a rewind and another scene, rays, casts and overlaps get a fresh space's answers" );

	if ( !same )
		line.add ( ": in round " ).number ( round ).add ( " " ).add ( why );

	report.expect ( same, line.get ( ) );
	line.clear ( );
	line.add ( "  " ).number ( met [ 0 ] ).add ( " rays met something in 3D, " ).number ( met [ 1 ] ).add ( " in 2D\n" );
	os::console_write ( line.get ( ), line.size ( ) );
	report.expect ( met [ 0 ] > 150 && met [ 1 ] > 2000, "and many of them met something, in 3D and in 2D" );

	flatten_bench level;
	stock::list < world::entity > heroes;

	flatten_scene ( level, heroes );
	same = true;

	for ( round = 0; round < SHARING_FLATTENED && same; round++ ) {

		if ( round % 20 == 10 )
			flatten_ask ( level.game, play::flatten_find ( level.game ), 1 );

		flatten_run ( level, 1 );
		same = sharing_same_answers ( level.game, true, dice, met [ 2 ], why );

	}

	report.expect ( same, same ? "a flattened level answers the same while it turns" : why.get ( ) );
	report.expect ( met [ 2 ] > 200, "and rays meet its shapes" );

	play::shared_space& projected = play::sharing_of ( level.game, true, true );
	int64_t builds = projected.builds;
	const float from [ 3 ] = { 3.0f, 5.0f, 0.0f };
	const float toward [ 3 ] = { 0.0f, -1.0f, 0.0f };
	lathe::hit hit;

	for ( int32_t i = 0; i < 20; i++ )
		play::bodies_ray ( level.game, true, from, toward, 100.0f, 0xFFFFFFFFu, world::entity ( ), hit );

	report.same ( projected.builds, builds, "twenty rays into a level that stands still project it no more" );

}

void tests::sharing_rewound_answers ( world::world& game, const stock::list < lathe::probe >& asked, const stock::list < world::moved_transform >* moved, stock::list < sharing_answer >& out ) {

	out.clear ( );

	for ( const lathe::probe& one : asked ) {

		sharing_answer& made = out.emplace ( );
		bool through = one.kind == lathe::PROBE_THROUGH;

		made.count = play::probing_seen ( game, one, through ? nullptr : made.hits, through ? made.passages : nullptr, SHARING_ANSWERS, moved );

	}

}

bool tests::sharing_alike ( const sharing_answer& a, const sharing_answer& b, float slack ) {

	auto near = [ & ] ( const lathe::vector3& x, const lathe::vector3& y ) {

		return stock::abs ( x.x - y.x ) <= slack && stock::abs ( x.y - y.y ) <= slack && stock::abs ( x.z - y.z ) <= slack;

	};

	bool alike = a.count == b.count;

	for ( int32_t i = 0; i < SHARING_ANSWERS && alike; i++ ) {

		const lathe::hit& one = a.hits [ i ];
		const lathe::hit& two = b.hits [ i ];
		const lathe::passage& in = a.passages [ i ];
		const lathe::passage& on = b.passages [ i ];

		alike = one.what == two.what && near ( one.point, two.point ) && near ( one.normal, two.normal ) && stock::abs ( one.distance - two.distance ) <= slack;
		alike = alike && in.what == on.what && near ( in.enter, on.enter ) && near ( in.leave, on.leave ) && stock::abs ( in.from - on.from ) <= slack && stock::abs ( in.to - on.to ) <= slack;

	}

	return alike;

}

void tests::sharing_answers_for_bodies_put_elsewhere ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::list < world::entity > things;
	stock::list < world::entity > parts;
	sharing_dice dice;
	int32_t met = 0;
	int32_t wrong = 0;
	int32_t written = 0;

	bodies_bench_start ( bench );

	world::entity ship = world::world_create ( game );
	lathe::enclosure inside;

	world::world_add ( game, ship, game.types.position );
	world::world_add ( game, ship, game.types.rotation );
	inside.size = { 12.0f, 12.0f, 12.0f };
	stock::bytes_copy ( world::world_add ( game, ship, game.types.enclosure ), &inside, sizeof ( inside ) );
	things.push ( ship );

	for ( int32_t i = 0; i < SHARING_CROWD; i++ ) {

		uint32_t shape = i % 3 == 0 ? TYPES_COLLIDER_BOX : i % 3 == 1 ? TYPES_COLLIDER_SPHERE : TYPES_COLLIDER_CAPSULE;
		world::entity one = bodies_solid ( game, dice.spread ( 8.0 ), dice.spread ( 8.0 ), dice.spread ( 8.0 ), shape, i % 2 == 0 );

		world::world_add ( game, one, game.types.rotation );
		things.push ( one );

		if ( i % 4 == 1 )
			world::hierarchy_set_parent ( game, one, ship, 0 );

		if ( i % 4 != 0 )
			continue;

		world::entity part = world::world_create ( game );
		const double beside [ 3 ] = { 1.5, 0.0, 0.0 };

		stock::bytes_copy ( world::world_add ( game, part, game.types.position ), beside, 24 );
		world::world_add ( game, part, game.types.rotation );
		world::world_add ( game, part, game.types.collider_3d );
		world::hierarchy_set_parent ( game, part, one, 0 );
		parts.push ( part );

	}

	for ( int32_t round = 0; round < SHARING_REWINDS; round++ ) {

		stock::list < world::moved_transform > moved;
		stock::list < lathe::probe > asked;
		stock::list < sharing_answer > first;
		stock::list < sharing_answer > second;
		const stock::list < world::entity >& from = round % 2 ? parts : things;

		for ( int32_t i = round % 3 == 0 ? 0 : 1; i < from.count ( ); i += 3 ) {

			world::moved_transform& made = moved.emplace ( );
			stock::vector3 axis = { 0.3f, 1.0f, static_cast < float > ( dice.spread ( 1.0 ) ) };

			made.one = from [ i ];
			made.position = round % 2 ? stock::vector3d { dice.spread ( 2.0 ), 1.0, 0.0 } : stock::vector3d { dice.spread ( 8.0 ), dice.spread ( 8.0 ), dice.spread ( 8.0 ) };
			made.rotation = stock::axis_angle ( stock::normalize ( axis ), static_cast < float > ( dice.spread ( 3.0 ) ) );
			made.turned = true;

		}

		for ( int32_t i = 0; i < SHARING_QUESTIONS; i++ ) {

			const uint32_t kinds [ 5 ] = { lathe::PROBE_RAY, lathe::PROBE_SWEEP, lathe::PROBE_THROUGH, lathe::PROBE_TOUCHING, lathe::PROBE_NEAREST };
			lathe::probe& made = asked.emplace ( );

			made.kind = kinds [ i % 5 ];
			made.from = { static_cast < float > ( dice.spread ( 8.0 ) ), static_cast < float > ( dice.spread ( 8.0 ) ), -12.0f };
			made.direction = { 0.0f, 0.0f, 1.0f };
			made.distance = 24.0f;

			if ( made.kind == lathe::PROBE_TOUCHING || made.kind == lathe::PROBE_NEAREST )
				made.from.z = static_cast < float > ( dice.spread ( 8.0 ) );

		}

		play::sharing_refresh ( game, play::sharing_of ( game, false ) );

		uint64_t before = world::snapshot_hash ( game );
		uint64_t stamp = game.stamps.settled.load ( );

		sharing_rewound_answers ( game, asked, &moved, first );
		written += world::snapshot_hash ( game ) != before || game.stamps.settled.load ( ) != stamp ? 1 : 0;

		stock::list < world::moved_transform > stood;

		for ( const world::moved_transform& one : moved ) {

			world::placed_transform now = world::transforms_local ( game, one.one );

			stood.push ( { one.one, now.position, now.rotation, true } );
			world::cells_write ( game, one.one, game.types.position, one.position );
			world::cells_write ( game, one.one, game.types.rotation, one.rotation );

		}

		sharing_rewound_answers ( game, asked, nullptr, second );

		for ( const world::moved_transform& one : stood ) {

			world::cells_write ( game, one.one, game.types.position, one.position );
			world::cells_write ( game, one.one, game.types.rotation, one.rotation );

		}

		for ( int32_t i = 0; i < asked.count ( ); i++ ) {

			met += first [ i ].count > 0 ? 1 : 0;
			wrong += sharing_alike ( first [ i ], second [ i ], round % 2 ? 1.0e-3f : 0.0f ) ? 0 : 1;

		}

	}

	report.same ( wrong, 0, "rays, casts, lines through, overlaps and nearest points meet bodies said to stand elsewhere exactly where they would meet them there, with their parts and with a ship and all in it" );
	report.expect ( met > SHARING_REWINDS * SHARING_QUESTIONS / 4, "and more than a quarter of them met something" );
	report.same ( written, 0, "and nothing in the world is written" );

}

void tests::sharing_follows_a_world_put_back ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	world::snapshot before;
	stock::text why;

	bodies_bench_start ( bench );

	world::entity wall = bodies_solid ( game, 5.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity spare = world::world_create ( game );

	world::world_add ( game, spare, game.types.scale );
	world::snapshot_take ( game, before );

	const float from [ 3 ] = { 0.0f, 0.0f, 0.0f };
	const float toward [ 3 ] = { 1.0f, 0.0f, 0.0f };
	const float wide [ 3 ] = { 3.0f, 1.0f, 1.0f };
	lathe::hit hit;

	stock::bytes_copy ( world::world_add ( game, wall, game.types.scale ), wide, 12 );
	report.expect ( play::bodies_ray ( game, false, from, toward, 100.0f, 0xFFFFFFFFu, world::entity ( ), hit ), "a ray meets the wall" );
	report.close ( hit.distance, 3.5, 1.0e-4, "made three meters wide, in a table of its own" );
	report.expect ( world::snapshot_restore ( game, before ), "the world goes back to before that table was" );
	report.expect ( play::bodies_ray ( game, false, from, toward, 100.0f, 0xFFFFFFFFu, world::entity ( ), hit ), "the ray meets the wall again" );
	report.close ( hit.distance, 4.5, 1.0e-4, "a meter wide as it was" );
	world::world_add ( game, spare, game.types.position );
	world::world_add ( game, spare, game.types.collider_3d );
	report.expect ( sharing_same ( game, false, why ), "and a table that takes the place of the one cut off is read as what it is now" );

}

void tests::sharing_follows_parents_and_tiles ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::text why;

	bodies_bench_start ( bench );

	world::entity cart = world::world_create ( game );
	world::entity arm = world::world_create ( game );
	const double start [ 3 ] = { 1.0, 0.0, 0.0 };
	const double moved [ 3 ] = { 40.0, 0.0, 0.0 };

	stock::bytes_copy ( world::world_add ( game, cart, game.types.position ), start, 24 );
	stock::bytes_copy ( world::world_add ( game, arm, game.types.position ), start, 24 );

	world::entity hand = bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );

	world::hierarchy_set_parent ( game, arm, cart, 0 );
	world::hierarchy_set_parent ( game, hand, arm, 0 );

	auto across = [ & ] ( bool flat ) {

		const float from [ 3 ] = { -10.0f, 0.0f, 0.0f };
		const float toward [ 3 ] = { 1.0f, 0.0f, 0.0f };
		lathe::hit hit;

		return play::bodies_ray ( game, flat, from, toward, 1000.0f, 0xFFFFFFFFu, world::entity ( ), hit ) ? hit.distance : -1.0f;

	};

	report.close ( across ( false ), 11.5, 1.0e-4, "a ray meets a collider two parents deep, 2 meters along and half a meter wide" );
	stock::bytes_copy ( world::world_write ( game, cart, game.types.position ), moved, 24 );
	report.close ( across ( false ), 50.5, 1.0e-4, "moving the topmost parent, which has no collider, moves it for the next ray" );
	world::world_destroy ( game, arm );
	report.close ( across ( false ), 9.5, 1.0e-4, "and destroying the parent between them leaves it at its own place" );

	lathe::tile_map_2d tiles;
	world::entity map = world::world_create ( game );
	const double corner [ 2 ] = { 0.0, -0.5 };
	const double shifted [ 2 ] = { 5.0, -0.5 };

	tiles.width = 8;
	tiles.height = 1;
	tiles.cell = { 1.0f, 1.0f };
	tiles.solid = true;
	stock::bytes_copy ( world::world_add ( game, map, game.types.position_2d ), corner, 16 );
	stock::bytes_copy ( world::world_add ( game, map, game.types.tile_map_2d ), &tiles, sizeof ( tiles ) );
	report.expect ( across ( true ) < 0.0f, "an empty tile map stops nothing" );
	play::tiling_set ( game, map, 3, 0, 1 );
	report.close ( across ( true ), 13.0, 1.0e-4, "a tile set in column 3 stops the next ray" );
	play::tiling_set ( game, map, 1, 0, 1 );
	report.close ( across ( true ), 11.0, 1.0e-4, "one set nearer stops the one after" );
	stock::bytes_copy ( world::world_write ( game, map, game.types.position_2d ), shifted, 16 );
	report.close ( across ( true ), 16.0, 1.0e-4, "and moving the map moves its tiles" );
	report.expect ( sharing_same ( game, true, why ), "with the same bodies a fresh space has" );

}

void tests::sharing_sees_each_write_of_one_system ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	world::system_record made;
	stock::list < float > seen;

	bodies_bench_start ( bench );
	bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_SPHERE, false );
	made.name = stock::text ( "mover" );
	made.given = &seen;
	made.run = [ ] ( world::system_context& context ) {

		world::world& in = *context.in;
		stock::list < float >& out = *static_cast < stock::list < float >* > ( context.record->given );
		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, in.types.collider_3d, world::query_access::READ );
		world::query_add ( all, in.types.position, world::query_access::WRITE );
		world::query_next ( in, all, walk, chunk );

		for ( int32_t i = 0; i < 4; i++ ) {

			const double place [ 3 ] = { 0.0, i * 2.0, 0.0 };
			const float from [ 3 ] = { 0.0f, 100.0f, 0.0f };
			const float down [ 3 ] = { 0.0f, -1.0f, 0.0f };
			lathe::hit hit;

			stock::bytes_copy ( chunk.arrays [ 1 ], place, 24 );
			play::bodies_ray ( in, false, from, down, 1000.0f, 0xFFFFFFFFu, world::entity ( ), hit );
			out.push ( hit.distance );

		}

	};
	world::schedule_add ( bench.plan, made );
	world::schedule_build ( bench.plan );
	bodies_run ( bench, 1 );
	report.same ( seen.count ( ), 4, "the system casts four rays" );

	for ( int32_t i = 0; i < seen.count ( ); i++ )
		report.close ( seen [ i ], 99.5 - i * 2.0, 1.0e-3, "a system that keeps one pointer and moves a ball between its rays sees each move" );

}

void tests::sharing_cast ( world::system_context& context ) {

	sharing_rays& rays = *static_cast < sharing_rays* > ( context.record->given );
	sharing_dice dice;
	int64_t began = os::clock_now ( );

	rays.met = 0;

	for ( int32_t i = 0; i < rays.count; i++ ) {

		const float from [ 3 ] = { static_cast < float > ( dice.spread ( 40.0 ) ), 30.0f, static_cast < float > ( dice.spread ( 40.0 ) ) };
		const float toward [ 3 ] = { static_cast < float > ( dice.spread ( 1.0 ) ), -1.0f, static_cast < float > ( dice.spread ( 1.0 ) ) };
		lathe::hit hit;

		rays.met += play::bodies_ray ( *context.in, false, from, toward, 100.0f, 0xFFFFFFFFu, world::entity ( ), hit ) ? 1 : 0;

	}

	rays.taken = os::clock_now ( ) - began;

}

void tests::sharing_casts_ten_thousand_rays_within_budget ( check& report ) {

	bodies_bench bench;
	bodies_bench alone;
	world::system_record made;
	sharing_rays rays;
	stock::list < int64_t > times;

	bodies_bench* both [ 2 ] = { &bench, &alone };

	for ( bodies_bench* one : both ) {

		bodies_bench_start ( *one );
		bodies_size ( one->game, bodies_solid ( one->game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 100.0f, 1.0f, 100.0f );

		for ( int32_t i = 0; i < 1000; i++ )
			bodies_solid ( one->game, ( i % 10 ) * 1.5 - 6.75, 0.6 + ( ( i / 10 ) % 10 ) * 1.5, ( i / 100 ) * 1.5 - 6.75, TYPES_COLLIDER_BOX, true );

	}

	const play::shared_space& used = play::sharing_of ( bench.game, false );
	int64_t reads = 0;

	rays.count = SHARING_RAYS;
	made.name = stock::text ( "looker" );
	made.given = &rays;
	made.run = sharing_cast;
	made.after.push ( stock::text ( BODIES_SYSTEM ) );
	world::schedule_add ( bench.plan, made );
	world::schedule_build ( bench.plan );

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		bodies_run ( bench, 1 );
		times.push ( rays.taken );

		if ( tick == 0 )
			reads = used.reads;

	}

	bodies_run ( alone, 60 );
	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

#if defined ( LATHE_CHECKS )
	double budget = 60.0;
#else
	double budget = 10.0;
#endif

	double middle = static_cast < double > ( times [ times.count ( ) / 2 ] ) / 1.0e6;
	double slowest = static_cast < double > ( times.back ( ) ) / 1.0e6;
	stock::writer line;
	stock::writer note;

	line.add ( "10000 rays a tick into 1000 moving boxes take under " ).fixed ( budget, 0 ).add ( " ms on one core, the median tick took " ).fixed ( middle, 2 ).add ( " ms and the slowest " ).fixed ( slowest, 2 ).add ( " ms" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( middle < budget, line.get ( ) );
	line.clear ( );
	line.add ( "60 ticks of 1000 moving boxes and 600000 rays build the space once, built " ).number ( used.builds ).add ( " times, and after the first tick read no body back from its components, read " ).number ( used.reads - reads );
	report.expect ( used.builds == 1 && used.reads == reads, line.get ( ) );
	report.expect ( rays.met > SHARING_RAYS / 2, "most of the rays meet the ground or a box" );
	report.expect ( bodies_hash ( bench.game ) == bodies_hash ( alone.game ), "and casting them leaves the world in the same bits as never casting" );

}

void tests::shared_space_tests ( suite& into ) {

	into.add ( "sharing_keeps_up_with_any_edit", sharing_keeps_up_with_any_edit );
	into.add ( "sharing_answers_as_a_fresh_space", sharing_answers_as_a_fresh_space );
	into.add ( "sharing_answers_for_bodies_put_elsewhere", sharing_answers_for_bodies_put_elsewhere );
	into.add ( "sharing_follows_a_world_put_back", sharing_follows_a_world_put_back );
	into.add ( "sharing_follows_parents_and_tiles", sharing_follows_parents_and_tiles );
	into.add ( "sharing_sees_each_write_of_one_system", sharing_sees_each_write_of_one_system );
	into.add ( "sharing_casts_ten_thousand_rays_within_budget", sharing_casts_ten_thousand_rays_within_budget );

}