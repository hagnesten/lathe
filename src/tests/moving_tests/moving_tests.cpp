#include "tests/moving_tests/moving_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "tests/arriving_tests/arriving_tests.h"
#include "tests/gestures_tests/gestures_tests.h"
#include "play/bodies/bodies.h"
#include "play/moving/moving.h"
#include "play/moving_lines/moving_lines.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "world/resources/resources.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const lathe::engine* lathe::engine_calls = nullptr;

void tests::moving_start ( bodies_bench& bench, double step ) {

	lathe::tick now;

	bodies_bench_start ( bench );
	play::moving_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	now.step = step;
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), &now, sizeof ( now ) );
	bodies_size ( bench.game, bodies_solid ( bench.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 80.0f, 1.0f, 80.0f );

}

world::entity tests::moving_walker ( world::world& game, double x, double y, double z ) {

	lathe::walker made;
	const double place [ 3 ] = { x, y, z };
	world::entity one = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.walker ), &made, sizeof ( made ) );

	return one;

}

lathe::walker tests::moving_read ( const world::world& game, world::entity one ) {

	lathe::walker read;

	stock::bytes_copy ( &read, world::world_read ( game, one, game.types.walker ), sizeof ( read ) );

	return read;

}

lathe::vector2 tests::moving_aim ( double time, double turning ) {

	return { static_cast < float > ( stock::clamp ( time - 0.5, 0.0, 1.0 ) * turning ), 0.0f };

}

lathe::input tests::moving_input ( double from, double step, double turning ) {

	const moving_key keys [ MOVING_STEPS ] = { { 0.1037, 1, true }, { 0.6011, 4, true }, { 1.0203, 2, true }, { 1.2977, 1, false }, { 1.8009, 4, false }, { 1.9333, 4, true }, { 2.4001, 2, false } };
	lathe::input made;

	made.start_aim = moving_aim ( from, turning );
	made.aim = moving_aim ( from + step, turning );

	for ( const moving_key& key : keys ) {

		if ( key.time >= from + step )
			break;

		made.buttons = key.down ? made.buttons | key.bit : made.buttons & ~key.bit;
		made.move = { made.buttons & 2 ? 1.0f : 0.0f, made.buttons & 1 ? -1.0f : 0.0f };

		if ( key.time < from ) {

			made.start_buttons = made.buttons;
			made.start_move = made.move;

			continue;

		}

		lathe::input_event& one = made.events [ made.event_count++ ];

		one.action = key.bit == 4 ? 2u : LATHE_INPUT_NO_ACTION;
		one.down = key.down ? 1 : 0;
		one.fraction = static_cast < float > ( ( key.time - from ) / step );
		one.move = made.move;
		one.aim = moving_aim ( key.time, turning );

	}

	return made;

}

void tests::moving_takes_the_same_keys_to_the_same_place_at_every_tick_rate ( check& report ) {

	const int32_t rates [ MOVING_RATES ] = { 30, 64, 128, 1000 };
	const double turns [ 2 ] = { 0.0, 2.0 };
	const double within [ 2 ] = { 0.0001, 0.015 };
	lathe::engine calls;

	calls.sine = stock::sin;
	calls.cosine = stock::cos;
	lathe::engine_calls = &calls;

	for ( int32_t t = 0; t < 2; t++ ) {

		stock::vector3d ends [ MOVING_RATES ];

		for ( int32_t r = 0; r < MOVING_RATES; r++ ) {

			bodies_bench bench;
			double step = 1.0 / static_cast < double > ( rates [ r ] );

			moving_start ( bench, step );

			world::entity one = moving_walker ( bench.game, 0.0, 0.0, 0.0 );

			for ( int32_t tick = 0; tick < rates [ r ] * 3; tick++ ) {

				lathe::walker who = moving_read ( bench.game, one );

				lathe::walker_steer ( who, moving_input ( static_cast < double > ( tick ) * step, step, turns [ t ] ), step, 4 );
				stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.walker ), &who, sizeof ( who ) );
				bodies_run ( bench, 1 );

			}

			ends [ r ] = bodies_where ( bench.game, one );

		}

		if ( t == 0 )
			report.expect ( ends [ MOVING_RATES - 1 ].z < -4.0 && ends [ MOVING_RATES - 1 ].x > 4.0, "the keys walk it ahead, then to the right" );
		else
			report.expect ( ends [ MOVING_RATES - 1 ].z > 1.0, "turned two radians to the right on the way, ahead and right lead around behind the start" );

		for ( int32_t r = 0; r + 1 < MOVING_RATES; r++ ) {

			double apart = stock::length ( ends [ r ] - ends [ MOVING_RATES - 1 ] );
			stock::writer line;

			line.add ( "seven stamped keys with two jumps" ).add ( t == 0 ? "" : " and a turn" ).add ( " end within " ).fixed ( within [ t ] * 1000.0, 1 ).add ( " mm at " ).number ( rates [ r ] ).add ( " and 1000 ticks a second, off by " ).fixed ( apart * 1000.0, 5 ).add ( " mm" );
			report.expect ( apart < within [ t ], line.get ( ) );

		}

	}

	lathe::engine_calls = nullptr;

}

void tests::moving_tells_of_landings_with_their_moment ( check& report ) {

	bodies_bench bench;
	double step = 1.0 / 60.0;
	double lands = stock::sqrt ( 2.0 * 3.0 / 9.81 );
	int32_t landings = 0;

	moving_start ( bench, step );

	world::entity one = moving_walker ( bench.game, 0.0, 3.0, 0.0 );

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		int32_t count = 0;

		bodies_run ( bench, 1 );

		const uint8_t* events = world::events_read ( bench.game, bench.game.types.walker_event, count );

		for ( int32_t e = 0; e < count; e++ ) {

			lathe::walker_event told;

			stock::bytes_copy ( &told, events + e * static_cast < int32_t > ( sizeof ( told ) ), sizeof ( told ) );

			if ( told.kind != lathe::WALKER_LANDED )
				continue;

			landings++;
			report.close ( ( static_cast < double > ( tick ) + static_cast < double > ( told.fraction ) ) * step, lands, 0.00001, "a fall of three meters lands at the root of twice the height over g, inside its tick" );
			report.close ( static_cast < double > ( told.speed ), 9.81 * lands, 0.0002, "at g times that" );

		}

	}

	report.same ( landings, 1, "and tells of it once" );
	report.expect ( moving_read ( bench.game, one ).grounded, "it stands" );

	const double far_out [ 3 ] = { 100000.0123, 0.0, 0.0 };

	stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.position ), far_out, 24 );
	report.close ( world::transforms_world ( bench.game, one ).position.x, far_out [ 0 ], 0.000001, "a place a hundred kilometers out is read back whole" );

}

void tests::moving_pushes_what_it_walks_into ( check& report ) {

	bodies_bench bench;

	moving_start ( bench, 1.0 / 60.0 );

	world::entity crate = bodies_solid ( bench.game, 3.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity one = moving_walker ( bench.game, 0.0, 0.0, 0.0 );

	for ( int32_t tick = 0; tick < 90; tick++ ) {

		lathe::walker who = moving_read ( bench.game, one );

		who.wish = { 1.0f, 0.0f, 0.0f };
		stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.walker ), &who, sizeof ( who ) );
		bodies_run ( bench, 1 );

	}

	stock::vector3d stood = bodies_where ( bench.game, one );
	stock::vector3d pushed = bodies_where ( bench.game, crate );

	report.expect ( pushed.x > 4.0 && pushed.x - stood.x > 0.8, "a crate in the way is pushed along and not walked through" );

}

void tests::moving_walks_on_a_flat_plane ( check& report ) {

	bodies_bench bench;
	lathe::walker made;
	const double place [ 2 ] = { 0.0, 0.5 };

	moving_start ( bench, 1.0 / 60.0 );

	world::entity one = world::world_create ( bench.game );

	bodies_flat ( bench.game, 0.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	bodies_flat ( bench.game, 1.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	made.wish = { 1.0f, 0.0f, 1.0f };
	made.speed = 1.0f;
	stock::bytes_copy ( world::world_add ( bench.game, one, bench.game.types.position_2d ), place, 16 );
	stock::bytes_copy ( world::world_add ( bench.game, one, bench.game.types.walker ), &made, sizeof ( made ) );
	bodies_run ( bench, 60 );

	double now [ 2 ] = { };

	stock::bytes_copy ( now, world::world_read ( bench.game, one, bench.game.types.position_2d ), 16 );
	report.close ( now [ 0 ], 1.0 - 1.0 / 100.0, 0.001, "on a 2D place it walks in the plane" );
	report.close ( now [ 1 ], 0.5, 0.0001, "over the seam between two boxes" );

}

void tests::moving_throws_land_in_one_spot ( check& report ) {

	const int32_t rates [ MOVING_RATES ] = { 30, 64, 128, 1000 };
	stock::vector3d ends [ MOVING_RATES ];
	bool rested = true;

	for ( int32_t r = 0; r < MOVING_RATES; r++ ) {

		bodies_bench bench;
		double step = 1.0 / static_cast < double > ( rates [ r ] );
		double release = 0.2137;
		int32_t tick = static_cast < int32_t > ( release / step );
		const double place [ 3 ] = { 0.0, 1.6, 0.0 };
		lathe::thrown made;

		moving_start ( bench, step );
		bodies_run ( bench, tick );

		world::entity ball = world::world_create ( bench.game );

		made.velocity = { 8.0, 5.0, -2.0 };
		made.moment = static_cast < float > ( release / step - static_cast < double > ( tick ) );
		stock::bytes_copy ( world::world_add ( bench.game, ball, bench.game.types.position ), place, 24 );
		stock::bytes_copy ( world::world_add ( bench.game, ball, bench.game.types.thrown ), &made, sizeof ( made ) );
		bodies_run ( bench, rates [ r ] * 5 );
		stock::bytes_copy ( &made, world::world_read ( bench.game, ball, bench.game.types.thrown ), sizeof ( made ) );
		rested = rested && made.resting;
		ends [ r ] = bodies_where ( bench.game, ball );
		made.velocity = { 0.0, 4.0, 0.0 };
		made.resting = false;
		stock::bytes_copy ( world::world_write ( bench.game, ball, bench.game.types.thrown ), &made, sizeof ( made ) );
		bodies_run ( bench, rates [ r ] / 3 );
		rested = rested && bodies_where ( bench.game, ball ).y > 0.8;

	}

	report.expect ( rested, "every throw comes to rest, and flies again when thrown from there" );

	for ( int32_t r = 0; r + 1 < MOVING_RATES; r++ ) {

		double apart = stock::length ( ends [ r ] - ends [ MOVING_RATES - 1 ] );
		stock::writer line;

		line.add ( "a throw let go of inside a tick rests within a millimeter at " ).number ( rates [ r ] ).add ( " and 1000 ticks a second, off by " ).fixed ( apart * 1000.0, 5 ).add ( " mm" );
		report.expect ( apart < 0.001, line.get ( ) );

	}

}

void tests::moving_swims_in_zones_of_water ( check& report ) {

	for ( int32_t flat = 0; flat < 2; flat++ ) {

		bodies_bench bench;
		world::entity one;

		moving_start ( bench, 1.0 / 60.0 );

		if ( flat ) {

			lathe::force_zone_2d river;
			lathe::walker made;
			const double place [ 2 ] = { 0.0, 4.0 };

			river.kind = lathe::ZONE_WATER;
			river.flow = { 0.5f, 0.0f };
			zones_make_flat ( bench.game, river, 0.0, 0.0, 20.0f, 8.0f );
			one = world::world_create ( bench.game );
			stock::bytes_copy ( world::world_add ( bench.game, one, bench.game.types.position_2d ), place, 16 );
			stock::bytes_copy ( world::world_add ( bench.game, one, bench.game.types.walker ), &made, sizeof ( made ) );

		} else {

			lathe::force_zone_3d river;

			river.kind = lathe::ZONE_WATER;
			river.flow = { 0.5f, 0.0f, 0.0f };
			zones_make ( bench.game, river, 0.0, 4.0, 0.0, 20.0f, 8.0f, 20.0f );
			one = moving_walker ( bench.game, 0.0, 8.0, 0.0 );

		}

		bodies_run ( bench, 480 );

		lathe::walker who = moving_read ( bench.game, one );
		double height = flat ? 0.0 : bodies_where ( bench.game, one ).y;

		if ( flat )
			stock::bytes_copy ( &height, world::world_read ( bench.game, one, bench.game.types.position_2d ) + 8, 8 );

		report.expect ( who.swimming && !who.grounded, flat ? "in 2D as well a walker swims" : "in a zone of water a walker swims" );
		report.close ( height, flat ? 4.0 - 1.35 : 8.0 - 1.35, 0.0001, "floats at its top" );
		report.close ( who.velocity.x, 0.5, 0.0001, "and is carried by its flow" );

	}

}

double tests::moving_animated ( check& report, animator_stage& stage, double height, double ahead ) {

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) )
		return -1.0;

	stock::vector3d place;

	play::moving_add ( stage.plan, &stage.game.types );
	play::bodies_add ( stage.plan, &stage.game.types );
	report.expect ( world::schedule_build ( stage.plan ), "animation, movement and physics run in one plan" );
	world::cells_put ( stage.game, stage.hero, stage.game.types.walker, lathe::walker ( ) );
	world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 1;
	bodies_size ( stage.game, bodies_solid ( stage.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );

	if ( height > 0.0 )
		bodies_size ( stage.game, bodies_solid ( stage.game, 0.0, height * 0.5, ahead + 2.0, TYPES_COLLIDER_BOX, false ), 4.0f, static_cast < float > ( height ), 4.0f );

	animator_ticks ( stage, 90 );
	world::cells_read ( stage.game, stage.hero, stage.game.types.position, place );
	report.close ( place.y, height > 0.0 && height < 0.3 ? height : 0.0, 0.001, "its feet stay on what is under them" );
	report.close ( place.x, 0.0, 0.001, "and it keeps its line" );

	return place.z;

}

void tests::moving_follows_the_travel_of_clips ( check& report ) {

	animator_stage stage;

	report.close ( moving_animated ( report, stage, 0.0, 0.0 ), 2.1, 0.01, "a second and a half of a 1.4 m/s walk takes a walker as far as its clip goes, 2.1 m" );
	report.close ( moving_read ( stage.game, stage.hero ).velocity.z, 1.4, 0.15, "at the clip's own speed, not the walker's 5 m/s" );
	world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 0;
	animator_ticks ( stage, 10 );
	report.close ( moving_read ( stage.game, stage.hero ).velocity.z, 0.0, 0.0001, "without root motion it brakes to a stand" );
	animator_stage_close ( stage );
	report.close ( moving_animated ( report, stage, 3.0, 1.5 ), 1.15, 0.01, "a wall at 1.5 m stops it with its radius of 0.35 m left" );
	animator_stage_close ( stage );
	report.close ( moving_animated ( report, stage, 0.2, 1.0 ), 2.1, 0.01, "a step 0.2 m high does not" );
	animator_stage_close ( stage );

}

void tests::moving_arrives_where_a_gesture_brings_it ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, gestures_machine ( arriving_lunge ).get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	lathe::arrive_3d to;
	stock::vector3d place;

	play::moving_add ( stage.plan, &stage.game.types );
	play::bodies_add ( stage.plan, &stage.game.types );
	report.expect ( world::schedule_build ( stage.plan ), "animation, movement and physics run in one plan" );
	world::cells_put ( stage.game, stage.hero, stage.game.types.walker, lathe::walker ( ) );
	bodies_size ( stage.game, bodies_solid ( stage.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );
	bodies_size ( stage.game, bodies_solid ( stage.game, 0.0, 0.5, 3.0, TYPES_COLLIDER_BOX, false ), 4.0f, 1.0f, 4.0f );
	to.place = { 0.0f, 1.0f, 1.5f };
	arriving_begin ( stage, to );
	animator_ticks ( stage, 30 );
	world::cells_read ( stage.game, stage.hero, stage.game.types.position, place );
	report.expect ( stock::abs ( place.x ) < 0.001 && stock::abs ( place.y - 1.0 ) < 0.001 && stock::abs ( place.z - 1.5 ) < 0.001, "a climb onto a block 1 m high ends where its gesture says, though the walker alone could not step up" );
	animator_ticks ( stage, 6 );
	world::cells_read ( stage.game, stage.hero, stage.game.types.position, place );
	report.expect ( moving_read ( stage.game, stage.hero ).grounded && stock::abs ( place.y - 1.0 ) < 0.001 && stock::abs ( place.z - 1.64 ) < 0.001, "then it stands on the block and the clip walks it on, 0.14 m in 0.1 s" );
	animator_stage_close ( stage );

}

uint64_t tests::moving_hash ( const world::world& game ) {

	uint64_t hash = bodies_hash ( game );
	const int32_t kinds [ 2 ] = { game.types.walker, game.types.thrown };

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );

		for ( int32_t kind : kinds )
			if ( one.valid ( ) && world::world_has ( game, one, kind ) )
				hash = stock::hash_bytes ( world::world_read ( game, one, kind ), world::types_at ( game.types, kind )->size, hash );

	}

	return hash;

}

void tests::moving_scene ( bodies_bench& bench ) {

	moving_start ( bench, 1.0 / 60.0 );

	for ( int32_t i = 0; i < 6; i++ ) {

		double across = static_cast < double > ( i ) * 1.5;
		world::entity one = moving_walker ( bench.game, across, 1.0, 0.0 );
		lathe::walker who = moving_read ( bench.game, one );
		world::entity ball = world::world_create ( bench.game );
		const double place [ 3 ] = { across, 2.0, 4.0 };
		lathe::thrown what;

		who.wish = { 0.2f, 0.0f, -1.0f };
		what.velocity = { 0.5 * static_cast < double > ( i ), 3.0, -6.0 };
		stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.walker ), &who, sizeof ( who ) );
		stock::bytes_copy ( world::world_add ( bench.game, ball, bench.game.types.position ), place, 24 );
		stock::bytes_copy ( world::world_add ( bench.game, ball, bench.game.types.thrown ), &what, sizeof ( what ) );
		bodies_solid ( bench.game, across, 0.5, -3.0, TYPES_COLLIDER_BOX, true );

	}

}

void tests::moving_gives_the_same_bits_again_and_on_every_worker ( check& report ) {

	bodies_bench bench;
	bodies_bench many;
	world::snapshot mark;
	jobs::pool workers;

	moving_scene ( bench );
	bodies_run ( bench, 60 );
	world::snapshot_take ( bench.game, mark );
	bodies_run ( bench, 180 );

	uint64_t hash = moving_hash ( bench.game );

	report.expect ( hash == MOVING_SCENE_HASH, stock::writer ( ).add ( "walkers, throws and pushed crates end in the known state; it is now " ).hex ( hash, 16 ).get ( ) );
	world::snapshot_restore ( bench.game, mark );
	bodies_run ( bench, 180 );
	report.expect ( moving_hash ( bench.game ) == hash, "going back three seconds and running them again gives the same bits" );
	moving_scene ( many );
	workers.start ( 8 );
	many.plan.workers = &workers;
	bodies_run ( many, 240 );
	workers.stop ( );
	report.expect ( moving_hash ( many.game ) == hash, "and so do eight workers" );

}

void tests::moving_editor_adds_walkers_and_throws ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result walker = workshop::actions_command ( registry, at, "walker_add" );

	if ( !report.expect ( walker.fine && bench.doc.at == steps + 1, "a walker is made as one step" ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( walker.value.get ( ) ) );
	double top = 0.0;
	double low = 1.0;

	report.expect ( play::moving_lines ( bench.game, one, lines ), "it has an outline" );

	for ( const stock::vector3d& point : lines ) {

		top = stock::max ( top, point.y );
		low = stock::min ( low, point.y );

	}

	report.close ( top, 1.8, 0.00001, "as tall as it stands" );
	report.close ( low, 0.0, 0.00001, "from its feet" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "walker_add id=" ).add ( walker.value ).get ( ) ).fine, "a second walker on it is refused" );

	workshop::action_result ball = workshop::actions_command ( registry, at, "entity_create_3d kind=sphere" );
	workshop::action_result thrown = workshop::actions_command ( registry, at, stock::writer ( ).add ( "thrown_add id=" ).add ( ball.value ).get ( ) );
	lathe::thrown made;

	if ( !report.expect ( thrown.fine, thrown.message.get ( ) ) )
		return;

	one = world::scenes_find ( bench.game, workshop::actions_id ( ball.value.get ( ) ) );
	stock::bytes_copy ( &made, world::world_read ( bench.game, one, bench.game.types.thrown ), sizeof ( made ) );
	report.expect ( made.radius == 0.5f && made.velocity.y == 5.0, "a sphere is thrown at its own size" );
	report.expect ( play::moving_lines ( bench.game, one, lines ) && lines [ lines.count ( ) - 1 ].y < -100.0, "with nothing under it, its drawn path falls away" );

}

void tests::moving_tests ( suite& into ) {

	into.add ( "moving_takes_the_same_keys_to_the_same_place_at_every_tick_rate", moving_takes_the_same_keys_to_the_same_place_at_every_tick_rate );
	into.add ( "moving_tells_of_landings_with_their_moment", moving_tells_of_landings_with_their_moment );
	into.add ( "moving_pushes_what_it_walks_into", moving_pushes_what_it_walks_into );
	into.add ( "moving_walks_on_a_flat_plane", moving_walks_on_a_flat_plane );
	into.add ( "moving_throws_land_in_one_spot", moving_throws_land_in_one_spot );
	into.add ( "moving_swims_in_zones_of_water", moving_swims_in_zones_of_water );
	into.add ( "moving_follows_the_travel_of_clips", moving_follows_the_travel_of_clips );
	into.add ( "moving_arrives_where_a_gesture_brings_it", moving_arrives_where_a_gesture_brings_it );
	into.add ( "moving_gives_the_same_bits_again_and_on_every_worker", moving_gives_the_same_bits_again_and_on_every_worker );
	into.add ( "moving_editor_adds_walkers_and_throws", moving_editor_adds_walkers_and_throws );

}