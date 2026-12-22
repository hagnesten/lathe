#include "tests/taking_tests/taking_tests.h"
#include "tests/breaking_tests/breaking_tests.h"
#include "tests/draping_tests/draping_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/pouring_tests/pouring_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "jobs/pool/pool.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/bodies/bodies.h"
#include "play/breaking/breaking.h"
#include "play/filming/filming.h"
#include "play/moving/moving.h"
#include "play/forming/forming.h"
#include "play/take_lines/take_lines.h"
#include "play/taking/taking.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

tests::taking_stage::~taking_stage ( ) {

	play::taking_close ( );
	play::forming_close ( );
	animation::shelf_close ( );

}

void tests::taking_name ( world::world& game, world::entity one, const char* name ) {

	world::store_handle handle;

	world::store_text_set ( game.data, handle, name );
	world::cells_put ( game, one, game.types.name, handle );

}

void tests::taking_scene ( taking_stage& made, stock::vector3d at ) {

	bodies_bench_start ( made.bodies );

	world::world& game = made.bodies.game;
	lathe::breakable_3d how;
	lathe::cloth_3d cloth;
	lathe::liquid_3d liquid;

	surfaces_slab ( game, at.x, at.y - 0.5, at.z, 60.0f, 1.0f, 60.0f );
	made.group = world::world_create ( game );
	world::cells_put ( game, made.group, game.types.position, at );
	how.density = 2000.0f;
	how.strength = 40.0f;
	how.pieces = 12;
	made.wall = breaking_add ( game, at + stock::vector3d { 0.0, 1.0, 0.0 }, { 2.0f, 2.0f, 0.2f }, how, 0.0f );
	made.ball = breaking_ball ( game, at + stock::vector3d { 0.1, 1.2, 3.0 }, 20.0f, { 0.0f, 0.0f, -12.0f } );
	made.crate = bodies_solid ( game, at.x + 4.0, at.y + 3.0, at.z, TYPES_COLLIDER_BOX, true );
	cloth.columns = 8;
	cloth.rows = 8;
	made.cloth = draping_add ( game, at + stock::vector3d { -4.0, 3.0, 0.0 }, cloth );
	liquid.size = { 0.6f, 0.6f, 0.6f };
	liquid.spacing = 0.2f;
	made.liquid = pouring_add ( game, at + stock::vector3d { 8.0, 1.0, 0.0 }, liquid );

	world::entity all [ 5 ] = { made.wall, made.ball, made.crate, made.cloth, made.liquid };
	const char* names [ 5 ] = { "Wall", "Thing", "Thing", "Cloth", "Water" };

	for ( int32_t i = 0; i < 5; i++ ) {

		taking_name ( game, all [ i ], names [ i ] );
		world::hierarchy_set_parent ( game, all [ i ], made.group, i );

	}

}

void tests::taking_record ( taking_stage& made, stock::list < taking_shape >& out ) {

	play::filming film;

	play::filming_start ( made.bodies.game, made.group, BODIES_STEP, 1, film );
	out.push ( taking_look ( made ) );

	for ( int32_t i = 0; i < TAKING_TEST_TICKS; i++ ) {

		bodies_run ( made.bodies, 1 );
		play::filming_tick ( made.bodies.game, film );
		out.push ( taking_look ( made ) );

	}

	play::filming_finish ( film );
	taking_keep ( film.made );

}

void tests::taking_keep ( const physics::take& made ) {

	physics::take copy = made;
	stock::shared < physics::take > none;
	stock::text why;

	play::taking_find ( TAKING_TEST_FILE, none, why );
	play::taking_now.open->back ( ).made = stock::shared < physics::take > ( stock::move ( copy ), stock::memory_tag::ASSETS );

}

void tests::taking_play ( taking_stage& made, const lathe::take_3d& how ) {

	world::world& game = made.bodies.game;
	world::store_handle handle;
	lathe::take_3d put = how;

	world::store_text_set ( game.data, handle, TAKING_TEST_FILE );
	world::cells_hold ( put.take, handle );
	world::cells_put ( game, made.group, game.types.take_3d, put );

}

tests::taking_shape tests::taking_look ( const taking_stage& of ) {

	const world::world& game = of.bodies.game;
	taking_shape made;
	stock::list < play::pour > pours;
	stock::vector3 from;

	made.crate = world::transforms_world ( game, of.crate ).position;
	made.ball = world::transforms_world ( game, of.ball ).position;
	made.cloth = draping_points ( game, of.cloth );
	play::pouring_read ( game, pours );
	play::pouring_shown ( game, of.liquid, pours, made.liquid, from );

	for ( stock::vector3& point : made.liquid )
		point = point + from;

	for ( world::entity one : breaking_all ( game ) ) {

		made.pieces += one == of.wall ? 0 : 1;
		made.middle = made.middle + world::transforms_world ( game, one ).position;

	}

	return made;

}

double tests::taking_gap ( const taking_shape& a, const taking_shape& b, stock::vector3d moved ) {

	double most = stock::max ( stock::length ( a.crate + moved - b.crate ), stock::length ( a.ball + moved - b.ball ) );
	stock::vector3 shift = stock::rough ( moved );

	if ( a.pieces != b.pieces || a.cloth.count ( ) != b.cloth.count ( ) || a.liquid.count ( ) != b.liquid.count ( ) )
		return 1.0e9;

	if ( a.pieces > 0 )
		most = stock::max ( most, stock::length ( a.middle + moved * static_cast < double > ( a.pieces + 1 ) - b.middle ) / static_cast < double > ( a.pieces + 1 ) );

	for ( int32_t i = 0; i < a.cloth.count ( ); i++ )
		most = stock::max ( most, static_cast < double > ( stock::length ( a.cloth [ i ] + shift - b.cloth [ i ] ) ) );

	for ( int32_t i = 0; i < a.liquid.count ( ); i++ )
		most = stock::max ( most, static_cast < double > ( stock::length ( a.liquid [ i ] + shift - b.liquid [ i ] ) ) );

	return most;

}

float tests::taking_standing ( const world::world& game, world::entity wall ) {

	play::break_thing what;
	play::break_part part;
	play::break_mask held;

	if ( world::world_has ( game, wall, game.types.rigid_body_3d ) || !play::breaking_look_up ( game, wall, world::transforms_world ( game, wall ).scale, what ) || !play::breaking_cut ( what ) )
		return 0.0f;

	stock::bytes_copy ( &held, what.state.held, sizeof ( held ) );

	return play::breaking_held ( what, held, part ) ? part.volume * 2000.0f : 0.0f;

}

lathe::take_3d tests::taking_state ( const taking_stage& of ) {

	lathe::take_3d made;

	world::cells_read ( of.bodies.game, of.group, of.bodies.game.types.take_3d, made );

	return made;

}

void tests::taking_reads_back_what_was_written ( check& report ) {

	taking_stage stage;
	stock::list < taking_shape > seen;
	stock::shared < physics::take > kept;
	stock::text why;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > again;
	physics::take read;

	taking_scene ( stage, { } );
	taking_record ( stage, seen );
	play::taking_find ( TAKING_TEST_FILE, kept, why );
	report.expect ( physics::takes_write ( *kept.get ( ), bytes ) && physics::takes_read ( bytes.data ( ), bytes.count ( ), read, why ), why.get ( ) );
	physics::takes_write ( read, again );
	report.expect ( bytes.count ( ) == again.count ( ) && stock::bytes_equal ( bytes.data ( ), again.data ( ), bytes.count ( ) ) && read.bodies.count ( ) > 4 && read.softs.count ( ) == 2, "a take written, read and written again is the same file" );
	report.expect ( bytes.count ( ) < 200000, stock::writer ( ).number ( bytes.count ( ) ).add ( " bytes hold a second and a half" ).get ( ) );

	int32_t refused = 0;
	int32_t tried = 0;

	for ( int32_t size = 0; size < bytes.count ( ); size += 1 + bytes.count ( ) / 97 ) {

		refused += physics::takes_read ( bytes.data ( ), size, read, why ) ? 0 : 1;
		tried++;

	}

	report.same ( refused, tried, "a file cut short anywhere is refused" );

	for ( int32_t at = 12; at < bytes.count ( ); at += 1 + bytes.count ( ) / 211 ) {

		uint8_t was = bytes [ at ];

		bytes [ at ] ^= 0x55;
		physics::takes_read ( bytes.data ( ), bytes.count ( ), read, why );
		bytes [ at ] = was;

	}

	bytes [ 4 ]++;
	report.expect ( !physics::takes_read ( bytes.data ( ), bytes.count ( ), read, why ) && why.starts ( "it was written by another version" ), "one of another version says so" );

}

void tests::taking_keeps_only_the_keys_it_needs ( check& report ) {

	physics::take_body track;
	stock::list < physics::take_key > whole;
	float most = 0.0f;

	for ( int32_t t = 0; t <= 300; t++ ) {

		physics::take_key& key = whole.emplace ( );
		float time = static_cast < float > ( t ) / 60.0f;

		key.tick = t;
		key.position = { time * 2.0f, t < 200 ? 0.0f : ( time - 200.0f / 60.0f ) * ( time - 200.0f / 60.0f ), 0.0f };

	}

	track.keys = whole;
	physics::takes_thin ( track.keys );

	for ( const physics::take_key& key : whole ) {

		stock::vector3 position;
		stock::quaternion rotation;

		physics::takes_pose ( track, static_cast < double > ( key.tick ), position, rotation );
		most = stock::max ( most, stock::length ( position - key.position ) );

	}

	report.expect ( track.keys.count ( ) < 110 && track.keys [ 2 ].tick > 190 && track.keys.back ( ).tick == 300, stock::writer ( ).number ( track.keys.count ( ) ).add ( " of 301 keys are left, three for the straight part" ).get ( ) );
	report.expect ( most <= 0.0002f, "and the path between them is nowhere more than a fifth of a millimeter off" );

}

void tests::taking_plays_what_was_recorded ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;
	double most = 0.0;
	int32_t count = 0;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	report.expect ( seen.back ( ).pieces > 1 && seen.back ( ).crate.y < 0.6 && seen [ 0 ].pieces == 0, "the ball broke the wall, and the crate fell" );
	taking_scene ( second, { } );
	taking_play ( second, lathe::take_3d ( ) );

	for ( int32_t t = 1; t <= TAKING_TEST_TICKS; t++ ) {

		bodies_run ( second.bodies, 1 );

		double gap = taking_gap ( seen [ t ], taking_look ( second ), { } );

		most = stock::max ( most, gap );

		if ( gap >= 0.001 && count++ == 0 )
			report.expect ( false, stock::writer ( ).add ( "tick " ).number ( t ).add ( " is " ).fixed ( gap, 5 ).add ( " m off" ).get ( ) );

	}

	report.expect ( most < 0.001, "at every tick bodies, pieces, cloth and liquid are where they were, to a millimeter" );
	bodies_run ( second.bodies, 5 );

	report.expect ( !taking_state ( second ).playing && taking_gap ( seen.back ( ), taking_look ( second ), { } ) < 0.001, "at its end it stops and all stays as it lies" );

	stock::list < stock::vector3d > lines;

	report.expect ( play::take_lines ( second.bodies.game, second.group, lines ) && lines.count ( ) > 40, "chosen, it draws the way of every body" );

}

void tests::taking_runs_backwards_to_the_whole_wall ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;
	lathe::take_3d how;
	double most = 0.0;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	taking_scene ( second, { } );
	how.speed = -1.0f;
	taking_play ( second, how );

	for ( int32_t t = TAKING_TEST_TICKS - 1; t >= 0; t-- ) {

		bodies_run ( second.bodies, 1 );
		most = stock::max ( most, taking_gap ( seen [ t ], taking_look ( second ), { } ) );

	}

	const world::world& game = second.bodies.game;

	report.expect ( most < 0.001, stock::writer ( ).add ( "every tick is passed the other way, off by at most " ).fixed ( most * 1000.0, 3 ).add ( " mm" ).get ( ) );
	report.expect ( breaking_all ( game ).empty ( ) && world::world_has ( game, second.wall, game.types.mesh_3d ), "and the wall stands whole again, no piece left" );

}

void tests::taking_plays_a_part_at_its_speed ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;
	lathe::take_3d how;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	taking_scene ( second, { } );
	how.start = 0.25f;
	how.end = 1.0f;
	how.speed = 0.5f;
	taking_play ( second, how );
	bodies_run ( second.bodies, 30 );
	report.close ( static_cast < double > ( taking_state ( second ).at ), 0.5, 1e-5, "after half a second at half speed it is a quarter of a second past its start" );
	report.expect ( taking_gap ( seen [ 30 ], taking_look ( second ), { } ) < 0.001, "which is the tick 30 of the recording" );
	bodies_run ( second.bodies, 90 );

	lathe::take_3d now = taking_state ( second );

	report.expect ( now.at == 1.0f && !now.playing && taking_gap ( seen [ 60 ], taking_look ( second ), { } ) < 0.001, "and it stops at its end, at one second" );

}

void tests::taking_goes_again_and_returns ( check& report ) {

	taking_stage first;
	taking_stage second;
	taking_stage third;
	stock::list < taking_shape > seen;
	lathe::take_3d how;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	how.end = 1.0f;
	how.after = lathe::TAKE_AGAIN;
	taking_scene ( second, { } );
	taking_play ( second, how );
	bodies_run ( second.bodies, 75 );
	report.expect ( stock::abs ( taking_state ( second ).at - 0.25f ) < 1e-4f && taking_gap ( seen [ 15 ], taking_look ( second ), { } ) < 0.002, "one that plays again is a quarter of a second in after a second and a quarter" );
	how.after = lathe::TAKE_RETURN;
	taking_scene ( third, { } );
	taking_play ( third, how );
	bodies_run ( third.bodies, 75 );
	report.expect ( taking_state ( third ).back && stock::abs ( taking_state ( third ).at - 0.75f ) < 1e-4f && taking_gap ( seen [ 45 ], taking_look ( third ), { } ) < 0.002, "one that returns is on its way back, three quarters in" );
	bodies_run ( third.bodies, 60 );
	report.expect ( !taking_state ( third ).back && stock::abs ( taking_state ( third ).at - 0.25f ) < 1e-4f, "and turns round again at its start" );

}

void tests::taking_lets_go_into_the_physics ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;
	lathe::take_3d how;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	taking_scene ( second, { } );
	how.end = 0.5f;
	how.after = lathe::TAKE_LET_GO;
	taking_play ( second, how );
	bodies_run ( second.bodies, 30 );
	report.expect ( taking_gap ( seen [ 30 ], taking_look ( second ), { } ) < 0.02, "it is let go where the recording was at half a second" );
	bodies_run ( second.bodies, 60 );

	world::world& game = second.bodies.game;
	stock::list < world::entity > held;

	play::moving_gather ( game, game.types.taken_3d, held );

	taking_shape now = taking_look ( second );
	taking_shape was = seen.back ( );

	report.expect ( held.empty ( ), "the take holds nothing any more" );
	report.expect ( stock::length ( now.crate - was.crate ) < 0.05 && stock::length ( now.ball - was.ball ) < 0.3, "and the crate and the ball go on much as they had" );
	report.close ( breaking_mass ( game ) + taking_standing ( game, second.wall ), 1600.0f, 0.5f, "and the pieces and what still stands weigh what the wall did" );

}

void tests::taking_stands_where_its_entity_does ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;
	double most = 0.0;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	taking_scene ( second, { 40.0, 6.0, -12.0 } );
	taking_play ( second, lathe::take_3d ( ) );

	for ( int32_t t = 1; t <= TAKING_TEST_TICKS; t++ ) {

		bodies_run ( second.bodies, 1 );
		most = stock::max ( most, taking_gap ( seen [ t ], taking_look ( second ), { 40.0, 6.0, -12.0 } ) );

	}

	report.expect ( most < 0.001, stock::writer ( ).add ( "a take played 42 m away runs there, off by at most " ).fixed ( most * 1000.0, 3 ).add ( " mm" ).get ( ) );

}

void tests::taking_pushes_what_is_in_its_way ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	taking_scene ( second, { } );
	taking_play ( second, lathe::take_3d ( ) );

	world::entity can = bodies_solid ( second.bodies.game, 0.1, 1.2, 1.6, TYPES_COLLIDER_SPHERE, true );

	bodies_run ( second.bodies, 12 );
	report.expect ( bodies_where ( second.bodies.game, can ).z < 1.0, "a ball the recording knew nothing of is pushed along by the recorded one" );
	report.expect ( taking_gap ( seen [ 12 ], taking_look ( second ), { } ) < 0.001, "which does not feel it" );

}

void tests::taking_gives_the_same_bits_however_it_runs ( check& report ) {

	taking_stage first;
	taking_stage second;
	stock::list < taking_shape > seen;
	world::snapshot halfway;
	jobs::pool workers;
	lathe::take_3d how;

	taking_scene ( first, { } );
	taking_record ( first, seen );
	how.after = lathe::TAKE_LET_GO;
	how.end = 1.2f;
	taking_scene ( second, { } );
	taking_play ( second, how );
	bodies_run ( second.bodies, 8 );
	world::snapshot_take ( second.bodies.game, halfway );
	bodies_run ( second.bodies, 100 );

	uint64_t hash = bodies_hash ( second.bodies.game );

	world::snapshot_restore ( second.bodies.game, halfway );
	workers.start ( 3 );
	second.bodies.plan.workers = &workers;
	bodies_run ( second.bodies, 100 );
	workers.stop ( );
	report.expect ( bodies_hash ( second.bodies.game ) == hash, "gone back to before the break and played again on three workers it ends the same to the bit" );

}

void tests::taking_is_recorded_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-takes", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	animation::shelf_open ( root );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result group = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );
	stock::text id = group.value;

	workshop::actions_command ( registry, at, stock::writer ( ).add ( "field_set field=name.value values=\"\\\"Big Crate\\\"\" id=" ).add ( id ).get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "sim_take seconds=1 id=" ).add ( id ).get ( ) ).fine, "a thing that does not move by physics has nothing to record" );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add kind=dynamic id=" ).add ( id ).get ( ) );

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, stock::writer ( ).add ( "sim_take seconds=1 id=" ).add ( id ).get ( ) );

	report.expect ( made.fine && made.value == "takes/big_crate.take" && os::file_exists ( stock::path_join ( root, "takes/big_crate.take" ) ), made.message.get ( ) );
	report.expect ( bench.doc.at == steps + 1, "the entity plays the take, in one step" );

	workshop::action_result read = workshop::actions_command ( registry, at, stock::writer ( ).add ( "sim_take_read id=" ).add ( id ).get ( ) );

	report.expect ( read.fine && read.value.find ( "\"ticks\":60" ) >= 0, read.value.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "sim_take seconds=0.5 id=" ).add ( id ).get ( ) ).fine, "recorded again it runs the physics, not the take it had" );
	read = workshop::actions_command ( registry, at, stock::writer ( ).add ( "sim_take_read id=" ).add ( id ).get ( ) );
	report.expect ( read.value.find ( "\"ticks\":30" ) >= 0, "and the new file is the one that is read" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "sim_take seconds=0.5 file=../out id=" ).add ( id ).get ( ) ).fine, "nothing is written outside the game's folder" );
	play::taking_close ( );
	play::forming_close ( );
	animation::shelf_close ( );
	os::folder_remove_tree ( root );

}

void tests::taking_tests ( suite& into ) {

	into.add ( "taking_reads_back_what_was_written", taking_reads_back_what_was_written );
	into.add ( "taking_keeps_only_the_keys_it_needs", taking_keeps_only_the_keys_it_needs );
	into.add ( "taking_plays_what_was_recorded", taking_plays_what_was_recorded );
	into.add ( "taking_runs_backwards_to_the_whole_wall", taking_runs_backwards_to_the_whole_wall );
	into.add ( "taking_plays_a_part_at_its_speed", taking_plays_a_part_at_its_speed );
	into.add ( "taking_goes_again_and_returns", taking_goes_again_and_returns );
	into.add ( "taking_lets_go_into_the_physics", taking_lets_go_into_the_physics );
	into.add ( "taking_stands_where_its_entity_does", taking_stands_where_its_entity_does );
	into.add ( "taking_pushes_what_is_in_its_way", taking_pushes_what_is_in_its_way );
	into.add ( "taking_gives_the_same_bits_however_it_runs", taking_gives_the_same_bits_however_it_runs );
	into.add ( "taking_is_recorded_by_an_action", taking_is_recorded_by_an_action );

}