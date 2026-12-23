#include "tests/far_tests/far_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/jellies_tests/jellies_tests.h"
#include "tests/jointing_tests/jointing_tests.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/moving_tests/moving_tests.h"
#include "tests/pouring_tests/pouring_tests.h"
#include "tests/ropes_tests/ropes_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "tests/vehicles_tests/vehicles_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "physics/geometry/frames/frames.h"
#include "play/draping/draping.h"
#include "play/moving/moving.h"
#include "play/pouring/pouring.h"
#include "play/strands/strands.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/snapshots/snapshots.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::far_scene ( draping_bench& bench, stock::vector3d origin, bool calm ) {

	world::world& game = bench.bodies.game;
	double x = origin.x;
	double y = origin.y;
	double z = origin.z;
	lathe::cloth_3d cloth;
	lathe::soft_body_3d jelly;
	lathe::rope_3d rope;
	lathe::joint_3d hinge;
	lathe::drops_3d drops;
	lathe::thrown thrown;
	lathe::force_zone_3d water;
	lathe::vehicle car;
	world::entity wheels [ 4 ];

	bodies_bench_start ( bench.bodies );
	play::moving_add ( bench.bodies.plan, &game.types );
	world::schedule_build ( bench.bodies.plan );
	surfaces_slab ( game, x, y - 0.5, z, 80.0f, 1.0f, 80.0f );

	for ( int32_t i = 0; i < 6; i++ )
		bodies_solid ( game, x + 0.03 * i, y + 0.5 + i, z, TYPES_COLLIDER_BOX, true );

	bodies_solid ( game, x + 5.0, y + 1.0, z + ( calm ? 0.375 : 0.0 ), TYPES_COLLIDER_SPHERE, false );
	cloth.hold = calm ? lathe::CLOTH_TOP : lathe::CLOTH_LOOSE;
	cloth.size = { 2.0f, 2.0f };
	cloth.columns = 12;
	cloth.rows = 12;
	draping_add ( game, { x + 5.0, y + 2.5, z }, cloth );
	jellies_add ( game, { x - 5.0, y + 1.5, z }, jelly );
	rope.length = calm ? 3.2f : 2.5f;
	rope.pieces = 12;
	rope.to = ropes_name ( ropes_load ( game, { x - 9.0, y + 2.6, z + 1.0 }, 4.0f ) );
	ropes_add ( game, { x - 10.0, y + 5.0, z }, rope );
	hinge.kind = lathe::JOINT_BALL;
	hinge.anchor = { 0.0f, 1.5f, 0.0f };
	jointing_add ( game, bodies_solid ( game, x + 10.0, y + 3.0, z, TYPES_COLLIDER_BOX, true ), hinge );
	pouring_add ( game, { x, y + 1.0, z + 8.0 }, drops );

	world::entity walker = moving_walker ( game, x, y + 1.0, z - 8.0 );
	lathe::walker who = moving_read ( game, walker );

	who.wish = { 0.3f, 0.0f, -1.0f };
	surfaces_give ( game, walker, game.types.walker, &who, sizeof ( who ) );
	bodies_solid ( game, x + 0.5, y + 0.5, z - 11.0, TYPES_COLLIDER_BOX, true );

	world::entity ball = world::world_create ( game );
	const double place [ 3 ] = { x + 6.0, y + 2.0, z - 8.0 };

	thrown.velocity = { 1.0, 3.0, -6.0 };
	surfaces_give ( game, ball, game.types.position, place, sizeof ( place ) );
	surfaces_give ( game, ball, game.types.thrown, &thrown, sizeof ( thrown ) );
	water.kind = lathe::ZONE_WATER;
	zones_make ( game, water, x + 16.0, y + 1.0, z, 4.0f, 2.0f, 4.0f );
	zones_mass ( game, bodies_solid ( game, x + 16.0, y + 3.0, z, TYPES_COLLIDER_BOX, true ), 500.0f );
	car.throttle = 0.4f;
	car.steer = 0.5f;
	vehicles_make ( game, car, x - 20.0, y + 0.6, z, wheels );

}

void tests::far_points ( const world::world& game, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

	stock::list < play::drape > drapes;
	stock::list < play::pour > pours;
	stock::list < play::strand > strands;

	out.clear ( );
	play::draping_read ( game, drapes );
	play::pouring_read ( game, pours );
	play::strands_read ( game, false, strands );

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );
		stock::list < stock::vector3 > points;
		stock::list < play::strand_spot > spots;
		play::forming_cloth cloth;
		stock::vector3 block;

		if ( !one.valid ( ) )
			continue;

		if ( world::world_has ( game, one, game.types.position ) )
			out.push ( bodies_where ( game, one ) - ( world::hierarchy_parent ( game, one ).valid ( ) ? stock::vector3d ( ) : origin ) );

		if ( ( world::world_has ( game, one, game.types.cloth_3d ) || world::world_has ( game, one, game.types.soft_body_3d ) ) && play::draping_shown ( game, one, drapes, cloth, points, block ) )
			for ( stock::vector3 point : points )
				out.push ( physics::frames_whole ( point, block ) - origin );

		points.clear ( );

		if ( world::world_has ( game, one, game.types.drops_3d ) && play::pouring_shown ( game, one, pours, points, block ) )
			for ( stock::vector3 point : points )
				out.push ( physics::frames_whole ( point, block ) - origin );

		if ( world::world_has ( game, one, game.types.rope_3d ) )
			play::strands_shown ( game, one, false, strands, spots );

		for ( const play::strand_spot& spot : spots )
			out.push ( spot.point - origin );

	}

}

double tests::far_apart ( const stock::list < stock::vector3d >& a, const stock::list < stock::vector3d >& b ) {

	double most = a.count ( ) == b.count ( ) && a.count ( ) > 0 ? 0.0 : 1000.0;

	for ( int32_t i = 0; i < a.count ( ) && i < b.count ( ); i++ )
		most = stock::max ( most, static_cast < double > ( stock::length ( stock::relative ( a [ i ], b [ i ] ) ) ) );

	return most;

}

double tests::far_parted ( stock::vector3d a, stock::vector3d b ) {

	draping_bench one;
	draping_bench two;
	stock::list < stock::vector3d > first;
	stock::list < stock::vector3d > second;

	far_scene ( one, a, true );
	far_scene ( two, b, true );
	bodies_run ( one.bodies, 60 );
	bodies_run ( two.bodies, 60 );
	far_points ( one.bodies.game, a, first );
	far_points ( two.bodies.game, b, second );

	return far_apart ( first, second );

}

double tests::far_ride ( double start, int32_t ticks ) {

	bodies_bench bench;
	lathe::vehicle what;
	world::entity wheels [ 4 ];

	bodies_bench_start ( bench );
	surfaces_slab ( bench.game, 0.0, -0.5, start, 60.0f, 1.0f, 400.0f );
	what.throttle = 0.7f;

	world::entity car = vehicles_make ( bench.game, what, 0.0, 0.6, start, wheels );

	bodies_run ( bench, ticks );

	return start - bodies_where ( bench.game, car ).z;

}

bool tests::far_doll ( check& report, stock::vector3d at, stock::list < uint8_t >& posed ) {

	animator_stage stage;
	bool opened = animator_stage_open ( report, stage, nullptr, "Aim" );

	if ( opened ) {

		world::store_handle pose;

		limbs_box ( stage.game, static_cast < float > ( at.x ), static_cast < float > ( at.y ) - 0.5f, static_cast < float > ( at.z ), 20.0f, 1.0f, 20.0f );
		draping_move ( stage.game, stage.hero, at );
		animator_ticks ( stage, 2 );
		world::world_add ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 0 ] = 1;
		animator_ticks ( stage, 300 );
		stock::bytes_copy ( &pose, world::world_read ( stage.game, stage.hero, stage.game.types.skeleton_3d ), 8 );
		posed.clear ( );
		posed.add ( world::store_bytes ( stage.game.data, pose ), world::store_size ( stage.game.data, pose ) );

	}

	animator_stage_close ( stage );

	return opened;

}

void tests::far_scenes_run_as_they_do_near_the_origin ( check& report ) {

	draping_bench near;
	draping_bench away;
	stock::vector3d origin = { 26624.0, 0.0, 16384.0 };
	stock::list < stock::vector3d > first;
	stock::list < stock::vector3d > second;

	far_scene ( near, { } );
	far_scene ( away, origin );

	for ( int32_t part = 0; part < 4; part++ ) {

		bodies_run ( near.bodies, FAR_TICKS / 4 );
		bodies_run ( away.bodies, FAR_TICKS / 4 );
		far_points ( near.bodies.game, { }, first );
		far_points ( away.bodies.game, origin, second );

		double apart = far_apart ( first, second );

		report.expect ( apart < 0.0001, stock::writer ( ).add ( "31 km out, everything is where it is at the origin after " ).number ( ( part + 1 ) * FAR_TICKS / 4 ).add ( " ticks, the farthest " ).fixed ( apart * 1000.0, 4 ).add ( " mm off" ).get ( ) );

	}

}

void tests::far_scenes_rewind_and_load_to_the_same_bits ( check& report ) {

	draping_bench bench;
	draping_bench other;
	world::snapshot mark;
	jobs::pool workers;

	far_scene ( bench, { 26624.0, 0.0, 16384.0 } );
	bodies_run ( bench.bodies, 90 );
	world::snapshot_take ( bench.bodies.game, mark );
	bodies_run ( bench.bodies, 90 );

	uint64_t whole = draping_hash ( bench.bodies.game );

	world::snapshot_restore ( bench.bodies.game, mark );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 90 );
	workers.stop ( );
	report.expect ( draping_hash ( bench.bodies.game ) == whole, "taken back and run again on three workers, a scene 31 km out ends in the same bits" );
	far_scene ( other, { 26624.0, 0.0, 16384.0 } );
	world::snapshot_restore ( other.bodies.game, mark );
	bodies_run ( other.bodies, 90 );
	report.expect ( draping_hash ( other.bodies.game ) == whole, "and so it does loaded into another world" );

}

void tests::far_things_reach_over_the_edge_of_a_block ( check& report ) {

	stock::vector3d edge = { 1083.0, 0.0, 1088.25 };
	double inside = far_parted ( { 1047.0, 0.0, 1044.25 }, edge );
	double apart = far_parted ( { 16.0, 0.0, 16.0 }, { 1083.0, 0.0, 1088.0 } );

	report.expect ( inside < 0.01, stock::writer ( ).add ( "with the edges of two blocks through the scene everything moves as it does inside one, the farthest " ).fixed ( inside * 1000.0, 3 ).add ( " mm off after a second" ).get ( ) );
	report.expect ( apart < 0.01, stock::writer ( ).add ( "and what starts at rest moves as it does close to the origin, the farthest " ).fixed ( apart * 1000.0, 3 ).add ( " mm off" ).get ( ) );

}

void tests::far_sheets_and_liquids_start_where_they_are_put ( check& report ) {

	const stock::vector3d places [ 2 ] = { { 16.0, 0.0, 16.0 }, { 985.0, 0.0, 990.0 } };
	stock::list < stock::vector3d > ends [ 2 ];

	for ( int32_t i = 0; i < 2; i++ ) {

		draping_bench bench;
		lathe::cloth_3d cloth;
		lathe::drops_3d drops;
		world::world& game = bench.bodies.game;
		stock::vector3d at = places [ i ];

		bodies_bench_start ( bench.bodies );
		surfaces_slab ( game, at.x, -0.5, at.z, 20.0f, 1.0f, 20.0f );
		cloth.columns = 8;
		cloth.rows = 8;
		draping_add ( game, { at.x, 3.25, at.z + 0.25 }, cloth );
		pouring_add ( game, { at.x + 0.25, 1.0, at.z + 5.25 }, drops );
		bodies_run ( bench.bodies, 60 );
		far_points ( game, at, ends [ i ] );

	}

	double apart = far_apart ( ends [ 0 ], ends [ 1 ] );

	report.expect ( apart < 0.0005, stock::writer ( ).add ( "a hung sheet and poured drops 1.4 km out keep to where they are beside the origin, the farthest " ).fixed ( apart * 1000.0, 4 ).add ( " mm off after a second" ).get ( ) );

}

void tests::far_cars_drive_from_block_to_block ( check& report ) {

	double plain = far_ride ( 0.0, 480 );

	report.expect ( plain > 20.0, stock::writer ( ).add ( "a car drives " ).fixed ( plain, 3 ).add ( " m in eight seconds" ).get ( ) );
	report.close ( far_ride ( 1098.0, 480 ), plain, 0.01, "and as far over the edge of a block, on ground that lies in the one it leaves" );
	report.close ( far_ride ( 26624.0, 480 ), plain, 0.0001, "and 26 km out" );

}

void tests::far_dolls_fall_as_they_do_near_the_origin ( check& report ) {

	stock::list < uint8_t > near;
	stock::list < uint8_t > away;

	if ( !far_doll ( report, { }, near ) || !far_doll ( report, { 26624.0, 0.0, 16384.0 }, away ) )
		return;

	report.expect ( near.count ( ) > 0 && near.count ( ) == away.count ( ) && stock::bytes_equal ( near.data ( ), away.data ( ), near.count ( ) ), "a character falls limp into the same pose 31 km out as at the origin, to the bit" );

}

void tests::far_dolls_stand_over_the_edge_of_a_block ( check& report ) {

	const double places [ 3 ] = { 0.0, FRAMES_BLOCK * 0.5, FRAMES_BLOCK * 8.5 };
	animation::pose posed [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		animator_stage stage;
		lathe::ragdoll_3d doll;

		doll.active = true;
		doll.muscle = 0.6f;
		doll.carry = 0.8f;

		if ( animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

			limbs_box ( stage.game, static_cast < float > ( places [ i ] ), -0.5f, static_cast < float > ( places [ i ] ), 20.0f, 1.0f, 20.0f );
			draping_move ( stage.game, stage.hero, { places [ i ], 0.0, places [ i ] } );
			world::cells_put ( stage.game, stage.hero, stage.game.types.ragdoll_3d, doll );
			animator_ticks ( stage, 300 );
			animator_pose ( stage, posed [ i ] );

		}

		animator_stage_close ( stage );

	}

	for ( int32_t i = 1; i < 3; i++ ) {

		float most = posed [ i ].locals.count ( ) == posed [ 0 ].locals.count ( ) && posed [ 0 ].locals.count ( ) > 0 ? 0.0f : 10.0f;

		for ( int32_t joint = 0; joint < stock::min ( posed [ 0 ].locals.count ( ), posed [ i ].locals.count ( ) ); joint++ )
			most = stock::max ( most, animator_turn_gap ( posed [ 0 ].locals [ joint ].rotation, posed [ i ].locals [ joint ].rotation ) );

		report.expect ( most < 0.01f, stock::writer ( ).add ( "a ragdoll whose muscles hold it up stands on the corner of four blocks " ).fixed ( places [ i ], 0 ).add ( " m out as it does inside one, no joint off by more than " ).fixed ( static_cast < double > ( most ), 5 ).add ( " radians" ).get ( ) );

	}

}

void tests::far_tests ( suite& into ) {

	into.add ( "far_dolls_stand_over_the_edge_of_a_block", far_dolls_stand_over_the_edge_of_a_block );
	into.add ( "far_scenes_run_as_they_do_near_the_origin", far_scenes_run_as_they_do_near_the_origin );
	into.add ( "far_scenes_rewind_and_load_to_the_same_bits", far_scenes_rewind_and_load_to_the_same_bits );
	into.add ( "far_things_reach_over_the_edge_of_a_block", far_things_reach_over_the_edge_of_a_block );
	into.add ( "far_sheets_and_liquids_start_where_they_are_put", far_sheets_and_liquids_start_where_they_are_put );
	into.add ( "far_cars_drive_from_block_to_block", far_cars_drive_from_block_to_block );
	into.add ( "far_dolls_fall_as_they_do_near_the_origin", far_dolls_fall_as_they_do_near_the_origin );

}