#include "tests/ropes_tests/ropes_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "play/bodies/bodies.h"
#include "play/probing/probing.h"
#include "play/rope_looks/rope_looks.h"
#include "workshop/actions/actions.h"
#include "world/events/events.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

lathe::entity tests::ropes_name ( world::entity one ) {

	lathe::entity made;

	stock::bytes_copy ( &made, &one, 8 );

	return made;

}

world::entity tests::ropes_add ( world::world& game, stock::vector3d at, const lathe::rope_3d& how ) {

	world::entity one = world::world_create ( game );

	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.rope_3d, &how, sizeof ( how ) );

	return one;

}

world::entity tests::ropes_load ( world::world& game, stock::vector3d at, float mass ) {

	world::entity one = bodies_solid ( game, at.x, at.y, at.z, TYPES_COLLIDER_BOX, true );

	stock::bytes_copy ( world::world_write ( game, one, game.types.rigid_body_3d ) + __builtin_offsetof ( lathe::rigid_body_3d, mass ), &mass, 4 );

	return one;

}

lathe::rope_3d tests::ropes_read ( const world::world& game, world::entity one ) {

	lathe::rope_3d made;

	stock::bytes_copy ( &made, world::world_read ( game, one, game.types.rope_3d ), sizeof ( made ) );

	return made;

}

void tests::ropes_write ( world::world& game, world::entity one, const lathe::rope_3d& how ) {

	surfaces_give ( game, one, game.types.rope_3d, &how, sizeof ( how ) );

}

void tests::ropes_spots ( const world::world& game, world::entity one, stock::list < play::strand_spot >& out ) {

	stock::list < play::strand > all;

	play::strands_read ( game, false, all );
	play::strands_shown ( game, one, false, all, out );

}

void tests::ropes_hang_straight_and_fall_asleep ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	stock::list < play::strand_spot > spots;

	bodies_bench_start ( bench );
	how.length = 2.0f;
	how.pieces = 20;

	world::entity rope = ropes_add ( bench.game, { 1.0, 5.0, 0.0 }, how );

	ropes_spots ( bench.game, rope, spots );
	report.same ( spots.count ( ), 21, "twenty pieces meet at twenty one points" );
	report.close ( spots.back ( ).point.y, 3.0, 0.0001, "a rope tied at one end is laid straight down" );
	bodies_run ( bench, 120 );
	ropes_spots ( bench.game, rope, spots );
	report.close ( spots [ 0 ].point.y, 5.0, 0.0005, "and hangs from where it is tied" );
	report.close ( spots.back ( ).point.y, 3.0, 0.002, "at its full length" );
	report.close ( ropes_read ( bench.game, rope ).force, 9.81, 0.02, "carrying its own kilogram" );
	bodies_run ( bench, 120 );

	stock::list < play::strand > all;

	play::strands_read ( bench.game, false, all );
	report.expect ( all.count ( ) == 1 && ( all [ 0 ].pieces [ 0 ].flags & STRANDS_ASLEEP ), "at rest it sleeps" );

}

void tests::ropes_sag_like_a_chain_between_two_posts ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	stock::list < play::strand_spot > spots;
	stock::vector3d far = { 4.0, 5.0, 0.0 };

	bodies_bench_start ( bench );

	world::entity post = world::world_create ( bench.game );

	surfaces_give ( bench.game, post, bench.game.types.position, &far, sizeof ( far ) );
	how.to = ropes_name ( post );
	how.length = 4.4f;
	how.pieces = 40;

	world::entity rope = ropes_add ( bench.game, { 0.0, 5.0, 0.0 }, how );

	bodies_run ( bench, 600 );
	ropes_spots ( bench.game, rope, spots );
	report.close ( spots [ 20 ].point.y, 5.0 - 0.8011, 0.006, "a tenth longer than the gap, it sags as a hanging chain does" );
	report.close ( spots [ 20 ].point.x, 2.0, 0.003, "lowest in the middle" );
	report.close ( spots [ 10 ].point.y, spots [ 30 ].point.y, 0.003, "and even on both sides" );
	report.close ( spots.back ( ).point.x, 4.0, 0.001, "ending at the far post" );

}

void tests::ropes_hold_heavy_loads_without_stretching ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;

	bodies_bench_start ( bench );

	world::entity load = ropes_load ( bench.game, { 0.0, 5.0, 0.0 }, 1000.0f );

	how.to = ropes_name ( load );
	how.length = 5.0f;
	how.pieces = 32;

	world::entity rope = ropes_add ( bench.game, { 0.0, 10.0, 0.0 }, how );

	bodies_run ( bench, 240 );
	report.close ( bodies_where ( bench.game, load ).y, 5.0, 0.01, "a kilogram of rope holds a thousand and stretches less than a hundredth" );
	report.close ( ropes_read ( bench.game, rope ).force, 1001.0 * 9.81, 60.0, "and tells the pull it carries" );
	surfaces_throw ( bench.game, load, { 4.0f, 0.0f, 0.0f } );

	double longest = 0.0;

	for ( int32_t i = 0; i < 300; i++ ) {

		bodies_run ( bench, 1 );

		stock::vector3d at = bodies_where ( bench.game, load );

		longest = stock::max ( longest, static_cast < double > ( stock::length ( stock::relative ( at, { 0.0, 10.0, 0.0 } ) ) ) );

	}

	report.close ( longest, 5.0, 0.05, "swinging, it stays within a hundredth of its length" );

}

void tests::ropes_never_lift_what_swings_on_them ( check& report ) {

	const stock::vector3d starts [ 2 ] = { { -2.8, 8.2, 0.6 }, { 0.3, 13.0, 0.0 } };

	for ( stock::vector3d start : starts ) {

		bodies_bench bench;
		lathe::rope_3d how;

		bodies_bench_start ( bench );

		world::entity load = ropes_load ( bench.game, start, 200.0f );
		double highest = 0.0;
		double lowest = 100.0;

		how.to = ropes_name ( load );
		how.length = 3.5f;
		how.pieces = 24;
		ropes_add ( bench.game, { 0.0, 10.0, 0.0 }, how );

		for ( int32_t i = 0; i < 600; i++ ) {

			bodies_run ( bench, 1 );

			double y = bodies_where ( bench.game, load ).y;

			highest = stock::max ( highest, y );
			lowest = stock::min ( lowest, y );

		}

		report.expect ( highest < start.y + 0.01, stock::writer ( ).add ( "a load let go never climbs past where it started, reached " ).fixed ( highest, 3 ).get ( ) );
		report.close ( lowest, 6.5, 0.1, "and the rope catches it at its length" );

	}

}

void tests::ropes_reel_in_and_out ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;

	bodies_bench_start ( bench );

	world::entity load = ropes_load ( bench.game, { 0.0, 6.0, 0.0 }, 20.0f );

	how.to = ropes_name ( load );
	how.length = 4.0f;

	world::entity rope = ropes_add ( bench.game, { 0.0, 10.0, 0.0 }, how );

	for ( int32_t i = 0; i < 120; i++ ) {

		how = ropes_read ( bench.game, rope );
		how.length -= 1.0f / 60.0f;
		ropes_write ( bench.game, rope, how );
		bodies_run ( bench, 1 );

	}

	bodies_run ( bench, 120 );
	report.close ( bodies_where ( bench.game, load ).y, 8.0, 0.02, "two seconds of reeling in a meter a second lift the load two meters" );
	how = ropes_read ( bench.game, rope );
	how.length = 3.0f;
	ropes_write ( bench.game, rope, how );
	bodies_run ( bench, 240 );
	report.close ( bodies_where ( bench.game, load ).y, 7.0, 0.03, "and paying out lets it down" );

}

void tests::ropes_drape_over_what_they_meet ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	lathe::probe what;
	lathe::hit found;
	stock::list < play::strand_spot > spots;
	stock::vector3d far = { 2.0, 5.5, 0.0 };

	bodies_bench_start ( bench );
	surfaces_slab ( bench.game, 0.0, 0.0, 0.0, 1.0f, 4.0f, 2.0f );

	world::entity post = world::world_create ( bench.game );

	surfaces_give ( bench.game, post, bench.game.types.position, &far, sizeof ( far ) );
	how.to = ropes_name ( post );
	how.length = 6.0f;
	how.pieces = 40;

	world::entity rope = ropes_add ( bench.game, { -2.0, 5.5, 0.0 }, how );
	stock::list < play::strand > all;

	bodies_run ( bench, 5 );
	how = ropes_read ( bench.game, rope );
	how.cut_at = 0.0f;
	ropes_write ( bench.game, rope, how );
	bodies_run ( bench, 1 );
	how.cut_at = 1.0f;
	ropes_write ( bench.game, rope, how );
	bodies_run ( bench, 600 );
	ropes_spots ( bench.game, rope, spots );
	play::strands_read ( bench.game, false, all );

	double top = -100.0;
	bool outside = true;

	for ( const play::strand_spot& one : spots ) {

		top = stock::max ( top, one.point.y );
		outside = outside && ( one.point.y > 1.98 || stock::abs ( one.point.x ) > 0.48 );

	}

	report.expect ( outside, "a rope dropped on a wall never enters it" );
	report.close ( top, 2.03, 0.02, "and lies across its top" );
	stock::vector3 crossing = stock::rough ( ( spots [ 20 ].point + spots [ 21 ].point ) * 0.5 );

	what.from = { crossing.x, 5.0f, crossing.z };
	what.direction = { 0.0f, -1.0f, 0.0f };
	what.distance = 10.0f;
	report.expect ( play::probing_run ( bench.game, what, &found, nullptr, 1 ) == 1, "a ray from above finds something" );
	report.expect ( found.what.index == rope.index, "which is the rope" );

}

void tests::ropes_come_out_of_the_wall_they_are_tied_in ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	stock::list < play::strand > all;
	stock::list < play::strand_spot > spots;

	bodies_bench_start ( bench );
	surfaces_slab ( bench.game, 0.0, 4.0, 0.0, 6.0f, 0.4f, 1.0f );
	how.length = 3.0f;
	how.pieces = 30;

	world::entity rope = ropes_add ( bench.game, { 0.0, 4.0, 0.0 }, how );

	bodies_run ( bench, 600 );
	play::strands_read ( bench.game, false, all );
	play::strands_shown ( bench.game, rope, false, all, spots );

	double lowest = 10.0;

	for ( const play::strand_spot& spot : spots )
		lowest = stock::min ( lowest, spot.point.y );

	report.close ( lowest, 1.0, 0.005, "tied in the middle of a beam it hangs down out of it at its full length" );
	report.close ( static_cast < double > ( ropes_read ( bench.game, rope ).force ), 9.81, 0.1, "and carries only its own weight" );

}

void tests::ropes_snap_and_are_cut ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	lathe::joint_break told;
	stock::list < play::strand_spot > spots;

	bodies_bench_start ( bench );

	world::entity load = ropes_load ( bench.game, { 0.0, 18.0, 0.0 }, 10.0f );
	world::entity other = ropes_load ( bench.game, { 5.0, 18.0, 0.0 }, 10.0f );

	how.to = ropes_name ( load );
	how.length = 2.0f;
	how.strength = 200.0f;

	world::entity rope = ropes_add ( bench.game, { 0.0, 20.0, 0.0 }, how );

	how.to = ropes_name ( other );
	how.strength = 50.0f;

	world::entity weak = ropes_add ( bench.game, { 5.0, 20.0, 0.0 }, how );
	int32_t snapped = 0;

	for ( int32_t i = 0; i < 60; i++ ) {

		bodies_run ( bench, 1 );

		int32_t count = 0;
		const uint8_t* events = world::events_read ( bench.game, bench.game.types.joint_break, count );

		if ( count == 0 )
			continue;

		stock::bytes_copy ( &told, events, sizeof ( told ) );
		snapped++;

	}

	report.expect ( snapped >= 1 && told.joint.index == weak.index, "a rope too weak for its load snaps and says so" );
	report.expect ( told.force > 50.0f, "with the pull that did it" );
	report.expect ( bodies_where ( bench.game, other ).y < 16.0, "so its load falls" );
	report.close ( bodies_where ( bench.game, load ).y, 18.0, 0.02, "while a strong one holds" );
	how = ropes_read ( bench.game, rope );
	how.cut_at = 0.5f;
	ropes_write ( bench.game, rope, how );
	bodies_run ( bench, 60 );
	report.close ( bodies_where ( bench.game, load ).y, 13.0, 0.2, "until it is cut" );
	ropes_spots ( bench.game, rope, spots );

	int32_t starts = 0;

	for ( const play::strand_spot& one : spots )
		starts += one.start ? 1 : 0;

	report.same ( starts, 2, "in two" );
	report.close ( spots [ 0 ].point.y, 20.0, 0.01, "of which one still hangs" );

}

void tests::ropes_that_bend_stiffly_stand_out ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	stock::list < play::strand_spot > spots;
	float middle [ 2 ] = { };

	bodies_bench_start ( bench );
	how.pieces = 21;
	how.friction = 2.0f;

	for ( int32_t i = 0; i < 2; i++ ) {

		double z = i * 5.0;
		stock::vector3d far = { 1.5, 1.05, z };
		world::entity post = world::world_create ( bench.game );

		surfaces_slab ( bench.game, -1.5, 0.0, z, 2.0f, 2.0f, 1.0f );
		surfaces_slab ( bench.game, 1.5, 0.0, z, 2.0f, 2.0f, 1.0f );
		surfaces_give ( bench.game, post, bench.game.types.position, &far, sizeof ( far ) );
		how.to = ropes_name ( post );
		how.bend = i == 0 ? 0.0f : 50.0f;
		how.cut_at = -1.0f;

		world::entity rope = ropes_add ( bench.game, { -1.5, 1.05, z }, how );

		bodies_run ( bench, 1 );
		how = ropes_read ( bench.game, rope );
		how.cut_at = 0.0f;
		ropes_write ( bench.game, rope, how );
		bodies_run ( bench, 1 );
		how.cut_at = 1.0f;
		ropes_write ( bench.game, rope, how );
		bodies_run ( bench, 240 );
		ropes_spots ( bench.game, rope, spots );
		middle [ i ] = ( spots [ 10 ].point.y + spots [ 11 ].point.y ) * 0.5f;

	}

	report.expect ( middle [ 0 ] < 0.9f, "a limp rope falls into a gap" );
	report.close ( static_cast < double > ( middle [ 1 ] ), 1.03, 0.02, "a stiff one spans it" );

}

void tests::ropes_hang_in_the_plane ( check& report ) {

	bodies_bench bench;
	lathe::rope_2d how;
	stock::list < play::strand > all;
	stock::list < play::strand_spot > spots;
	double at [ 2 ] = { 0.0, 10.0 };

	bodies_bench_start ( bench );

	world::entity load = bodies_flat ( bench.game, 3.0, 10.0, TYPES_COLLIDER_BOX, true );
	world::entity rope = world::world_create ( bench.game );

	how.to = ropes_name ( load );
	how.length = 3.0f;
	surfaces_give ( bench.game, rope, bench.game.types.position_2d, at, sizeof ( at ) );
	surfaces_give ( bench.game, rope, bench.game.types.rope_2d, &how, sizeof ( how ) );

	double longest = 0.0;
	double lowest = 10.0;

	for ( int32_t i = 0; i < 240; i++ ) {

		bodies_run ( bench, 1 );
		stock::bytes_copy ( at, world::world_read ( bench.game, load, bench.game.types.position_2d ), sizeof ( at ) );
		longest = stock::max ( longest, stock::sqrt ( at [ 0 ] * at [ 0 ] + ( at [ 1 ] - 10.0 ) * ( at [ 1 ] - 10.0 ) ) );
		lowest = stock::min ( lowest, at [ 1 ] );

	}

	report.close ( longest, 3.0, 0.03, "a 2D load swings at the length of its rope" );
	report.close ( lowest, 7.0, 0.05, "through the bottom" );
	play::strands_read ( bench.game, true, all );
	play::strands_shown ( bench.game, rope, true, all, spots );
	report.expect ( stock::abs ( spots [ 8 ].point.z ) < 1.0e-5f, "and stays in the plane" );

}

void tests::ropes_wake_and_let_go ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;

	bodies_bench_start ( bench );

	world::entity load = ropes_load ( bench.game, { 0.0, 6.0, 0.0 }, 5.0f );

	how.to = ropes_name ( load );
	how.length = 4.0f;

	world::entity rope = ropes_add ( bench.game, { 0.0, 10.0, 0.0 }, how );

	bodies_run ( bench, 600 );
	report.expect ( zones_asleep ( bench.game, load ), "a load at rest on a rope sleeps with it" );

	for ( int32_t i = 1; i <= 100; i++ ) {

		stock::vector3d moved = { i * 0.01, 10.0, 0.0 };

		surfaces_give ( bench.game, rope, bench.game.types.position, &moved, sizeof ( moved ) );
		bodies_run ( bench, 1 );

	}

	report.expect ( !zones_asleep ( bench.game, load ), "moving where the rope is tied wakes both" );
	bodies_run ( bench, 1800 );
	report.close ( bodies_where ( bench.game, load ).x, 1.0, 0.2, "and the load follows" );
	world::world_destroy ( bench.game, rope );
	bodies_run ( bench, 30 );
	report.expect ( bodies_where ( bench.game, load ).y < 5.5, "taking the rope away lets the load fall" );

}

void tests::ropes_give_the_same_bits_when_rebuilt ( check& report ) {

	bodies_bench bench;
	lathe::rope_3d how;
	world::snapshot halfway;

	auto hash_of = [ & ] ( ) {

		stock::list < play::strand > saved;
		stock::list < uint8_t > bytes;
		int32_t block = __builtin_offsetof ( play::strand_head, spare ) + 4;
		int32_t ends = __builtin_offsetof ( play::strand_head, ends );

		play::strands_read ( bench.game, false, saved );

		for ( const play::strand& one : saved ) {

			const uint8_t* head = reinterpret_cast < const uint8_t* > ( &one.head );

			bytes.add ( head, block );
			bytes.add ( head + ends, STRANDS_HEAD_BYTES - ends );
			bytes.add ( reinterpret_cast < const uint8_t* > ( one.pieces.data ( ) ), one.pieces.count ( ) * STRANDS_PIECE_BYTES );

		}

		return stock::hash_bytes ( bytes.data ( ), bytes.count ( ), bodies_hash ( bench.game ) );

	};

	bodies_bench_start ( bench );
	surfaces_slab ( bench.game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.pieces = 12;

	for ( int32_t i = 0; i < 6; i++ ) {

		world::entity load = ropes_load ( bench.game, { i * 1.5 - 4.0, 3.0, 0.5 }, 1.0f + static_cast < float > ( i ) * 4.0f );

		how.to = ropes_name ( load );
		how.length = 3.0f + static_cast < float > ( i ) * 0.4f;
		how.bend = i % 2 ? 6.0f : 0.0f;
		how.strength = i == 4 ? 180.0f : 0.0f;
		ropes_add ( bench.game, { i * 1.3 - 3.0, 5.0, 0.0 }, how );

	}

	bodies_run ( bench, 90 );
	world::snapshot_take ( bench.game, halfway );
	bodies_run ( bench, 240 );

	uint64_t first = hash_of ( );

	world::snapshot_restore ( bench.game, halfway );
	bodies_run ( bench, 240 );
	report.expect ( hash_of ( ) == first, "played again from a snapshot, ropes do the same to the bit" );
	report.expect ( first == ROPES_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::ropes_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result hung = workshop::actions_command ( registry, at, "rope_add" );

	if ( !report.expect ( hung.fine, hung.message.get ( ) ) )
		return;

	world::entity rope = world::scenes_find ( bench.game, workshop::actions_id ( hung.value.get ( ) ) );

	report.expect ( bench.doc.at == steps + 1, "a rope is one step" );
	report.expect ( play::rope_looks_lines ( bench.game, rope, false, lines ) && lines.count ( ) == 32, "it shows before the game runs" );
	report.close ( lines.back ( ).y, 1.0, 0.0001, "2 meters long from 3 meters up" );

	workshop::action_result crate = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );
	workshop::action_result flat = workshop::actions_command ( registry, at, "rope_add flat=true" );

	report.expect ( flat.fine && world::world_has ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( flat.value.get ( ) ) ), bench.game.types.rope_2d ), "a flat one hangs in the 2D world" );

	workshop::action_result tied = workshop::actions_command ( registry, at, stock::writer ( ).add ( "rope_add id=" ).add ( crate.value ).add ( " to=" ).add ( hung.value ).add ( " slack=50" ).get ( ) );

	if ( !report.expect ( tied.fine, tied.message.get ( ) ) )
		return;

	world::entity cube = world::scenes_find ( bench.game, workshop::actions_id ( crate.value.get ( ) ) );
	double apart = static_cast < double > ( stock::length ( stock::relative ( bodies_where ( bench.game, cube ), bodies_where ( bench.game, rope ) ) ) );

	report.close ( ropes_read ( bench.game, cube ).length, apart * 1.5, 0.001, "slack makes it longer than the gap" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "rope_add id=" ).add ( crate.value ).get ( ) ).fine, "an entity carries one rope" );

}

void tests::ropes_tests ( suite& into ) {

	into.add ( "ropes_hang_straight_and_fall_asleep", ropes_hang_straight_and_fall_asleep );
	into.add ( "ropes_sag_like_a_chain_between_two_posts", ropes_sag_like_a_chain_between_two_posts );
	into.add ( "ropes_hold_heavy_loads_without_stretching", ropes_hold_heavy_loads_without_stretching );
	into.add ( "ropes_never_lift_what_swings_on_them", ropes_never_lift_what_swings_on_them );
	into.add ( "ropes_reel_in_and_out", ropes_reel_in_and_out );
	into.add ( "ropes_drape_over_what_they_meet", ropes_drape_over_what_they_meet );
	into.add ( "ropes_come_out_of_the_wall_they_are_tied_in", ropes_come_out_of_the_wall_they_are_tied_in );
	into.add ( "ropes_snap_and_are_cut", ropes_snap_and_are_cut );
	into.add ( "ropes_that_bend_stiffly_stand_out", ropes_that_bend_stiffly_stand_out );
	into.add ( "ropes_hang_in_the_plane", ropes_hang_in_the_plane );
	into.add ( "ropes_wake_and_let_go", ropes_wake_and_let_go );
	into.add ( "ropes_give_the_same_bits_when_rebuilt", ropes_give_the_same_bits_when_rebuilt );
	into.add ( "ropes_are_made_by_an_action", ropes_are_made_by_an_action );

}