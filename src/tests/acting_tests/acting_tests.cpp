#include "tests/acting_tests/acting_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/ties_tests/ties_tests.h"
#include "net/replication/figures/figures.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "play/hitting/hitting.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/ties/ties.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::acting_open ( check& report, acting_bench& bench, const net::sim_settings* rough ) {

	const double place [ 3 ] = { 0.0, 0.0, ACTING_FAR };
	world::system_record fire;

	if ( !animator_shelf ( report, animator_test_machine, bench.root ) )
		return false;

	play::animating_add ( bench.duel.server_plan );
	fire.name = stock::text ( "acting_server_fire" );
	fire.run = acting_server_fire;
	fire.given = &bench;
	fire.module = -1;
	world::schedule_add ( bench.duel.server_plan, fire );
	fire.name = stock::text ( "acting_client_fire" );
	fire.run = acting_client_fire;
	world::schedule_add ( bench.duel.client_plan, fire );

	if ( !report.expect ( prediction_open ( bench.duel, rough, 2.0 ), "a server and a client connect" ) )
		return false;

	bench.hero = animator_hero ( bench.duel.server, place, true, nullptr );
	world::world_add ( bench.duel.server, bench.hero, bench.duel.server.types.net_entity );

	int32_t nobody = -1;

	stock::bytes_copy ( world::world_write ( bench.duel.server, bench.hero, bench.duel.server.types.net_entity ) + 4, &nobody, 4 );

	return true;

}

void tests::acting_close ( acting_bench& bench ) {

	animation::shelf_close ( );

	if ( !bench.root.empty ( ) )
		os::folder_remove_tree ( bench.root );

}

lathe::part_ray tests::acting_ray ( const world::world& in, world::entity shooter ) {

	const lathe::net_input* given = reinterpret_cast < const lathe::net_input* > ( world::world_read ( in, shooter, in.types.net_input ) );
	lathe::part_ray made;
	double place [ 3 ] = { };

	prediction_place ( in, shooter, place );
	stock::bytes_copy ( &made.seer, &shooter, 8 );
	made.ignore = made.seer;
	made.from = { static_cast < float > ( place [ 0 ] ), static_cast < float > ( place [ 1 ] ) + ACTING_KNEE, static_cast < float > ( place [ 2 ] ) };
	made.direction = { stock::sin ( given->aim.x ) * stock::cos ( given->aim.y ), stock::sin ( given->aim.y ), stock::cos ( given->aim.x ) * stock::cos ( given->aim.y ) };
	made.distance = 100.0f;
	made.seen = true;

	return made;

}

void tests::acting_server_fire ( world::system_context& context ) {

	acting_bench& bench = *static_cast < acting_bench* > ( context.record->given );
	world::world& in = *context.in;
	const uint8_t* given = bench.duel.avatar.valid ( ) ? world::world_read ( in, bench.duel.avatar, in.types.net_input ) : nullptr;

	if ( !given || ( reinterpret_cast < const lathe::net_input* > ( given )->pressed & 1u ) == 0 )
		return;

	lathe::part_ray ray = acting_ray ( in, bench.duel.avatar );
	lathe::part_hit found;

	uint64_t before = world::snapshot_hash ( in );

	net::server_side_parts_given ( &bench.duel.authority, in, ray, found );
	bench.written += world::snapshot_hash ( in ) == before ? 0 : 1;
	bench.ruled.push ( found );
	play::hitting_parts ( in, ray, found );
	bench.plain.push ( found );

}

void tests::acting_client_fire ( world::system_context& context ) {

	acting_bench& bench = *static_cast < acting_bench* > ( context.record->given );
	world::world& in = *context.in;
	world::entity shooter = net::client_side_owned ( bench.duel.player );
	const uint8_t* given = shooter.valid ( ) ? world::world_read ( in, shooter, in.types.net_input ) : nullptr;

	if ( !given || bench.duel.player.events.muted || ( reinterpret_cast < const lathe::net_input* > ( given )->pressed & 1u ) == 0 )
		return;

	lathe::part_hit found;

	net::client_side_parts_given ( &bench.duel.player, in, acting_ray ( in, shooter ), found );
	bench.seen.push ( found );

}

void tests::a_steady_walk_is_sent_once_a_second ( check& report ) {

	acting_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.delay = 40000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.1f;
	rough.seed = 811;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	int64_t last = -1;
	int32_t sent = 0;
	int32_t wrong = 0;
	int32_t compared = 0;
	stock::list < play::character_work > truth;

	for ( int32_t t = 0; t < PREDICTION_RATE * 6; t++ ) {

		if ( t == PREDICTION_RATE ) {

			animation::animator_input input;

			play::characters_input_read ( bench.duel.server, world::world_read ( bench.duel.server, bench.hero, bench.duel.server.types.animator_3d ), input );
			animation::animators_value_set ( input, animation::machines_key ( "speed" ), 1.4f );
			play::characters_input_write ( bench.duel.server, bench.hero, input );

		}

		prediction_step ( bench.duel, idle );
		truth.resize ( static_cast < int32_t > ( bench.duel.authority.tick ) + 1 );
		play::characters_work_read ( bench.duel.server, bench.hero, truth.back ( ) );

		const net::publisher& replicas = bench.duel.authority.replicas;

		for ( const net::published& one : replicas.entities ) {

			if ( !one.alive || !( one.local == bench.hero ) || one.history.empty ( ) )
				continue;

			int64_t tick = one.history.back ( ).state.acting.tick;

			sent += t >= PREDICTION_RATE * 2 && tick != last ? 1 : 0;
			last = tick;

		}

		net::mirrored* there = net::mirror_find ( bench.duel.player.replicas, net::ids_net ( replicas.ids, bench.hero ), false );
		int64_t shown = static_cast < int64_t > ( bench.duel.player.view_time );
		play::character_work drawn;

		if ( t < PREDICTION_RATE || !there || shown < 0 || shown >= truth.count ( ) || !net::client_side_figure ( bench.duel.player, *there, static_cast < double > ( shown ), there->acting, drawn ) )
			continue;

		compared++;
		drawn.made = truth [ static_cast < int32_t > ( shown ) ].made;
		drawn.model = truth [ static_cast < int32_t > ( shown ) ].model;
		wrong += net::figures_close ( drawn, truth [ static_cast < int32_t > ( shown ) ] ) ? 0 : 1;

	}

	report.expect ( sent >= 3 && sent <= 5, stock::text ( stock::writer ( ).add ( "four seconds of walking are sent as one state a second: " ).number ( sent ).get ( ) ).get ( ) );
	report.expect ( compared > PREDICTION_RATE * 4, stock::text ( stock::writer ( ).add ( "the walker is drawn on the other computer on " ).number ( compared ).add ( " ticks" ).get ( ) ).get ( ) );
	report.expect ( wrong <= PREDICTION_RATE / 4, stock::text ( stock::writer ( ).add ( "and does there what it did on the server, but for the moments a lost packet held back: " ).number ( wrong ).add ( " ticks differ" ).get ( ) ).get ( ) );
	acting_close ( bench );

}

void tests::a_shot_hits_the_part_the_shooter_saw ( check& report ) {

	acting_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.delay = 100000000ll;
	rough.jitter = 10000000ll;
	rough.seed = 812;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	animation::animator_input input;

	bench.duel.authority.settings.history = ACTING_HISTORY;
	play::characters_input_read ( bench.duel.server, world::world_read ( bench.duel.server, bench.hero, bench.duel.server.types.animator_3d ), input );
	animation::animators_value_set ( input, animation::machines_key ( "speed" ), 4.0f );
	play::characters_input_write ( bench.duel.server, bench.hero, input );

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		prediction_step ( bench.duel, idle );

	for ( int32_t shot = 0; shot < 60; shot++ ) {

		lathe::input fire;

		fire.aim.x = static_cast < float > ( shot % 12 - 6 ) * 0.02f + 0.01f;
		fire.buttons = 1;
		fire.pressed = 1;
		prediction_step ( bench.duel, fire );

		for ( int32_t t = 0; t < 6; t++ )
			prediction_step ( bench.duel, idle );

	}

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench.duel, idle );

	int32_t hits = 0;
	int32_t agreed = 0;
	int32_t present = 0;

	if ( !report.same ( bench.ruled.count ( ), 60, "every shot reaches the server" ) || !report.same ( bench.seen.count ( ), 60, "and each was cast once where it was fired" ) ) {

		acting_close ( bench );

		return;

	}

	for ( int32_t i = 0; i < 60; i++ ) {

		hits += bench.seen [ i ].bone != 0 ? 1 : 0;
		agreed += bench.seen [ i ].bone == bench.ruled [ i ].bone && stock::abs ( bench.seen [ i ].distance - bench.ruled [ i ].distance ) < 0.02f ? 1 : 0;
		present += bench.seen [ i ].bone == bench.plain [ i ].bone && stock::abs ( bench.seen [ i ].distance - bench.plain [ i ].distance ) < 0.02f ? 1 : 0;

	}

	report.expect ( hits >= 10 && hits < 60, stock::text ( stock::writer ( ).add ( "some shots at a runner's knees hit a leg and some pass: " ).number ( hits ).add ( " of 60 hit" ).get ( ) ).get ( ) );
	report.same ( agreed, 60, "the server finds the same part at the same distance as the shooter" );
	report.expect ( present < 50, stock::text ( stock::writer ( ).add ( "where the legs as they are on the server now would have answered alike for only " ).number ( present ).get ( ) ).get ( ) );
	acting_close ( bench );

}

void tests::acting_aim ( acting_bench& bench, const double* at, lathe::input& out ) {

	double self [ 3 ] = { };

	prediction_place ( bench.duel.client, net::client_side_owned ( bench.duel.player ), self );

	double x = at [ 0 ] - self [ 0 ];
	double y = at [ 1 ] - self [ 1 ] - static_cast < double > ( ACTING_KNEE );
	double z = at [ 2 ] - self [ 2 ];

	out.aim.x = static_cast < float > ( stock::atan2 ( x, z ) );
	out.aim.y = static_cast < float > ( stock::atan2 ( y, stock::sqrt ( x * x + z * z ) ) );
	out.buttons = 1;
	out.pressed = 1;

}

void tests::a_shot_hits_a_walker_without_a_collider_where_it_was_seen ( check& report ) {

	acting_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.delay = 100000000ll;
	rough.seed = 814;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	world::world& in = bench.duel.server;
	const double from [ 3 ] = { -3.0, 0.0, ACTING_FAR };
	const float sideways [ 4 ] = { 0.0f, 0.70710678f, 0.0f, 0.70710678f };
	animation::animator_input input;

	stock::bytes_copy ( world::world_write ( in, bench.hero, in.types.rotation ), sideways, 16 );
	play::characters_input_read ( in, world::world_read ( in, bench.hero, in.types.animator_3d ), input );
	animation::animators_value_set ( input, animation::machines_key ( "speed" ), ACTING_STRIDE );
	input.root_motion = true;
	play::characters_input_write ( in, bench.hero, input );
	report.expect ( !world::world_has ( in, bench.hero, in.types.collider_3d ), "the walker has a skeleton and no collider" );

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench.duel, idle );

	uint32_t walker = net::ids_net ( bench.duel.authority.replicas.ids, bench.hero );

	for ( int32_t shot = 0; shot < 20; shot++ ) {

		net::pose_sample seen;
		lathe::input fire;
		double stands [ 3 ] = { };

		stock::bytes_copy ( world::world_write ( in, bench.hero, in.types.position ), from, 24 );

		for ( int32_t t = 0; t < PREDICTION_RATE; t++ ) {

			prediction_step ( bench.duel, idle );
			prediction_place ( in, bench.hero, stands );

			if ( net::interpolator_sample ( bench.duel.player.poses, walker, bench.duel.player.view_time, seen ) && seen.place [ 0 ] > -1.6 && seen.place [ 0 ] < -1.4 && stands [ 0 ] > seen.place [ 0 ] )
				break;

		}

		double at [ 3 ] = { seen.place [ 0 ], ACTING_TORSO, seen.place [ 2 ] };

		if ( shot % 2 == 1 )
			at [ 0 ] += static_cast < double > ( ACTING_STRIDE ) * ( static_cast < double > ( bench.duel.player.tick + 1 ) - bench.duel.player.view_time ) / PREDICTION_RATE;

		acting_aim ( bench, at, fire );
		prediction_step ( bench.duel, fire );

		for ( int32_t t = 0; t < PREDICTION_RATE / 2; t++ )
			prediction_step ( bench.duel, idle );

	}

	int32_t ruled [ 2 ] = { };
	int32_t plain [ 2 ] = { };

	if ( !report.same ( bench.ruled.count ( ), 20, "every shot reaches the server" ) ) {

		acting_close ( bench );

		return;

	}

	for ( int32_t i = 0; i < 20; i++ ) {

		ruled [ i % 2 ] += bench.ruled [ i ].bone != 0 ? 1 : 0;
		plain [ i % 2 ] += bench.plain [ i ].bone != 0 ? 1 : 0;

	}

	report.same ( ruled [ 0 ], 10, "ten shots at where the shooter saw the walker hit" );
	report.same ( plain [ 0 ], 0, "though it stands there no longer when the server judges them" );
	report.same ( ruled [ 1 ], 0, "ten at where it stands by then miss" );
	report.same ( plain [ 1 ], 10, "though they would have hit it there" );
	report.same ( bench.written, 0, "and no shot changes a bit of the world" );
	acting_close ( bench );

}

void tests::a_shot_hits_an_arm_where_what_it_is_tied_to_was_seen ( check& report ) {

	acting_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.delay = 100000000ll;
	rough.seed = 813;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	world::world& in = bench.duel.server;
	const double stands [ 3 ] = { 0.0, 0.0, ACTING_FAR + ACTING_BEHIND };
	const double apart [ 3 ] = { ACTING_APART, 0.0, ACTING_FAR + ACTING_BEHIND };

	stock::bytes_copy ( world::world_write ( in, bench.hero, in.types.position ), stands, 24 );

	world::entity twin = animator_hero ( in, apart, true, nullptr );
	world::entity post = prediction_target ( bench.duel, 0.0, ACTING_FAR, 2.0f, 2.0f );

	world::world_remove ( in, post, in.types.collider_3d );

	const animation::shelf_model* model = play::characters_model ( in, bench.hero );
	stock::text arm = model->bones.joints [ FIGURE_FOREARM_L ].name;

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench.duel, idle );

	const net::id_map& ids = bench.duel.authority.replicas.ids;
	net::mirrored* hero_there = net::mirror_find ( bench.duel.player.replicas, net::ids_net ( ids, bench.hero ), false );
	net::mirrored* post_there = net::mirror_find ( bench.duel.player.replicas, net::ids_net ( ids, post ), false );

	if ( !report.expect ( hero_there && post_there, "the shooter has the character and what its arm is to hold" ) ) {

		acting_close ( bench );

		return;

	}

	const lathe::vector3 raised = { 0.0f, ACTING_RAISED, 0.0f };
	world::entity ties [ 2 ] = { ties_add ( in, bench.hero, TIES_FOLLOW, arm.get ( ), "", post ), ties_add ( bench.duel.client, hero_there->local, TIES_FOLLOW, arm.get ( ), "", post_there->local ) };

	world::cells_edit < lathe::tie_3d > ( in, ties [ 0 ], in.types.tie_3d )->offset = raised;
	world::cells_edit < lathe::tie_3d > ( bench.duel.client, ties [ 1 ], bench.duel.client.types.tie_3d )->offset = raised;

	int32_t untied = 0;

	for ( int32_t shot = 0; shot < 20; shot++ ) {

		net::pose_sample seen;
		lathe::input fire;
		animation::pose posed;

		for ( int32_t t = 0; t < PREDICTION_RATE * 4; t++ ) {

			prediction_step ( bench.duel, idle );

			if ( t > 6 && net::interpolator_sample ( bench.duel.player.poses, post_there->net, bench.duel.player.view_time, seen ) && seen.place [ 0 ] < -ACTING_ASIDE && seen.place [ 0 ] > -ACTING_ASIDE - 0.2 )
				break;

		}

		play::characters_pose_read ( in, twin, model->bones, posed );

		stock::vector3 hand = limbs_place ( model->bones, posed, FIGURE_HAND_L );
		double at [ 3 ] = { seen.place [ 0 ], seen.place [ 1 ] + static_cast < double > ( ACTING_RAISED ), seen.place [ 2 ] };

		if ( shot % 2 == 1 ) {

			lathe::part_ray beside;
			lathe::part_hit found;

			at [ 0 ] = stands [ 0 ] + static_cast < double > ( hand.x );
			at [ 1 ] = stands [ 1 ] + static_cast < double > ( hand.y );
			at [ 2 ] = stands [ 2 ] + static_cast < double > ( hand.z );
			beside.from = { static_cast < float > ( ACTING_APART ), ACTING_KNEE, 0.0f };

			stock::vector3 toward = stock::normalize ( stock::vector3 { hand.x, hand.y - ACTING_KNEE, static_cast < float > ( stands [ 2 ] ) + hand.z } );

			beside.direction = { toward.x, toward.y, toward.z };
			beside.distance = 100.0f;
			untied += play::hitting_parts ( in, beside, found ) ? 1 : 0;

		}

		acting_aim ( bench, at, fire );
		prediction_step ( bench.duel, fire );

	}

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench.duel, idle );

	int32_t hits [ 2 ] = { };
	int32_t agreed = 0;
	int32_t present = 0;

	if ( !report.same ( bench.ruled.count ( ), 20, "every shot reaches the server" ) || !report.same ( bench.seen.count ( ), 20, "and each was cast once where it was fired" ) ) {

		acting_close ( bench );

		return;

	}

	for ( int32_t i = 0; i < 20; i++ ) {

		hits [ i % 2 ] += bench.ruled [ i ].bone != 0 ? 1 : 0;
		agreed += bench.seen [ i ].bone == bench.ruled [ i ].bone && stock::abs ( bench.seen [ i ].distance - bench.ruled [ i ].distance ) < 0.02f ? 1 : 0;
		present += i % 2 == 0 && bench.plain [ i ].bone != 0 ? 1 : 0;

	}

	report.same ( hits [ 0 ], 10, "an arm tied to something moving, with no collider, is hit where the shooter saw it" );
	report.same ( untied, 10, "ten more shots go where the arm of a character without the tie is hit" );
	report.same ( hits [ 1 ], 0, "and all of them miss" );
	report.same ( agreed, 20, "the server finds the same part at the same distance as the shooter" );
	report.same ( present, 0, "where the arm is on the server by then, the first ten would have missed" );
	acting_close ( bench );

}

void tests::damaged_figures_are_refused ( check& report ) {

	net::figure sent;
	net::figure back;
	stock::pack_writer out;

	sent.tick = 900;

	for ( int32_t i = 0; i < 40; i++ )
		sent.bytes.push ( static_cast < uint8_t > ( i * 7 ) );

	net::figures_write ( sent, nullptr, out );
	out.finish ( );

	stock::pack_reader whole ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::figures_read ( whole, nullptr, back ) && net::figures_same ( sent, back ), "a state reads back" );

	stock::pack_writer again;

	net::figures_write ( sent, &sent, again );
	again.finish ( );
	report.same ( again.bytes.count ( ), 1, "one the other side holds takes a single bit" );

	int32_t taken = 0;

	for ( int32_t cut = 0; cut < out.bytes.count ( ); cut++ ) {

		stock::pack_reader part ( out.bytes.data ( ), cut );

		taken += net::figures_read ( part, nullptr, back ) ? 1 : 0;

	}

	report.same ( taken, 0, "none cut short is taken" );

	stock::pack_writer big;

	big.flag ( true );
	big.signed_varint ( 5 );
	big.varint ( FIGURES_BYTES_MOST + 1 );
	big.finish ( );

	stock::pack_reader much ( big.bytes.data ( ), big.bytes.count ( ) );

	report.expect ( !net::figures_read ( much, nullptr, back ), "nor one that claims more bytes than a state may have" );

}

void tests::acting_tests ( suite& into ) {

	into.add ( "a_steady_walk_is_sent_once_a_second", a_steady_walk_is_sent_once_a_second );
	into.add ( "a_shot_hits_the_part_the_shooter_saw", a_shot_hits_the_part_the_shooter_saw );
	into.add ( "a_shot_hits_a_walker_without_a_collider_where_it_was_seen", a_shot_hits_a_walker_without_a_collider_where_it_was_seen );
	into.add ( "a_shot_hits_an_arm_where_what_it_is_tied_to_was_seen", a_shot_hits_an_arm_where_what_it_is_tied_to_was_seen );
	into.add ( "damaged_figures_are_refused", damaged_figures_are_refused );

}