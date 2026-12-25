#include "tests/draping_tests/draping_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/ropes_tests/ropes_tests.h"
#include "tests/forming_tests/forming_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "jobs/pool/pool.h"
#include "play/bodies/bodies.h"
#include "play/draping/draping.h"
#include "play/drape_looks/drape_looks.h"
#include "play/forming/forming.h"
#include "physics/soft/softness/softness.h"
#include "physics/soft/tearing/tearing.h"
#include "physics/soft/weaving/weaving.h"
#include "workshop/actions/actions.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

tests::draping_bench::~draping_bench ( ) {

	play::forming_close ( );

}

world::entity tests::draping_add ( world::world& game, stock::vector3d at, const lathe::cloth_3d& how ) {

	world::entity one = world::world_create ( game );

	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.cloth_3d, &how, sizeof ( how ) );

	return one;

}

world::entity tests::draping_pin ( world::world& game, stock::vector3d at, world::entity cloth, float radius ) {

	world::entity one = world::world_create ( game );
	lathe::soft_pin_3d how;

	how.held = ropes_name ( cloth );
	how.radius = radius;
	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.soft_pin_3d, &how, sizeof ( how ) );

	return one;

}

void tests::draping_move ( world::world& game, world::entity one, stock::vector3d at ) {

	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );

}

stock::list < stock::vector3 > tests::draping_points ( const world::world& game, world::entity one ) {

	stock::list < play::drape > all;
	play::forming_cloth cloth;
	stock::list < stock::vector3 > points;

	stock::vector3 block;

	play::draping_read ( game, all );
	play::draping_shown ( game, one, all, cloth, points, block );

	for ( stock::vector3& point : points )
		point = point + block;

	return points;

}

double tests::draping_height ( const world::world& game, world::entity one ) {

	stock::list < stock::vector3 > points = draping_points ( game, one );
	double sum = 0.0;

	for ( stock::vector3 point : points )
		sum += static_cast < double > ( point.y );

	return sum / static_cast < double > ( points.count ( ) );

}

uint64_t tests::draping_hash ( const world::world& game ) {

	int32_t size = 0;
	const uint8_t* bytes = play::bodies_saved ( game, BODIES_CLOTHS, size );

	return stock::hash_bytes ( bytes, size, bodies_hash ( game ) );

}

void tests::draping_scene ( draping_bench& bench ) {

	world::world& game = bench.bodies.game;
	lathe::force_zone_3d wind;
	lathe::cloth_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	wind.push = { 0.0f, 0.0f, 0.0f };
	wind.flow = { 4.0f, 0.0f, 1.0f };
	wind.gust = 0.5f;
	zones_make ( game, wind, 0.0, 2.0, 0.0, 6.0f, 4.0f, 6.0f );
	how.columns = 12;
	how.rows = 10;

	for ( uint32_t i = 0; i < 4; i++ ) {

		how.hold = i;
		how.folds = i == 0;
		draping_add ( game, { i * 1.5 - 3.0, 3.0, i * 0.4 }, how );
		bodies_solid ( game, i * 1.5 - 3.0, 5.0, i * 0.4 + 0.1, i % 2 ? TYPES_COLLIDER_BOX : TYPES_COLLIDER_SPHERE, true );

	}

}

void tests::draping_hangs_from_what_holds_it ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;

	bodies_bench_start ( bench.bodies );
	how.size = { 1.0f, 2.0f };
	how.columns = 8;
	how.rows = 16;

	world::entity curtain = draping_add ( game, { 0.0, 4.0, 0.0 }, how );
	stock::list < stock::vector3 > points = draping_points ( game, curtain );

	report.same ( points.count ( ), 153, "8 by 16 cells meet at 9 by 17 points" );
	report.close ( points [ 0 ].y, 5.0, 0.0001, "a sheet stands about its entity before the game runs" );
	bodies_run ( bench.bodies, 300 );
	points = draping_points ( game, curtain );
	report.close ( points [ 0 ].y, 5.0, 0.0001, "its top edge stays" );
	report.close ( points [ 152 ].y, 3.0, 0.002, "and the rest hangs at its length" );
	how.hold = lathe::CLOTH_LOOSE;
	surfaces_give ( game, curtain, game.types.cloth_3d, &how, sizeof ( how ) );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	bodies_run ( bench.bodies, 900 );

	float highest = 0.0f;

	points = draping_points ( game, curtain );

	for ( stock::vector3 point : points )
		highest = stock::max ( highest, point.y );

	report.expect ( highest < 0.5f, "let go, it falls to the ground in a heap" );
	report.expect ( points [ 0 ].y > 0.0f, "and lies on it" );

}

void tests::draping_hangs_level_when_solved_often ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	float least = 100.0f;
	float most = -100.0f;

	bodies_bench_start ( bench.bodies );
	how.rate = 1920.0f;

	world::entity sheet = draping_add ( game, { 0.0, 4.0, 0.0 }, how );

	bodies_run ( bench.bodies, 1200 );

	stock::list < stock::vector3 > points = draping_points ( game, sheet );

	for ( int32_t i = 600; i < 625; i++ ) {

		least = stock::min ( least, points [ i ].y );
		most = stock::max ( most, points [ i ].y );

	}

	report.expect ( most - least < 0.0015f, stock::writer ( ).add ( "solved often, the lower edge hangs level to " ).fixed ( static_cast < double > ( most - least ) * 1000.0, 2 ).add ( " mm" ).get ( ) );

}

void tests::draping_follows_its_pins ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;

	bodies_bench_start ( bench.bodies );
	how.hold = lathe::CLOTH_LOOSE;
	how.columns = 10;
	how.rows = 10;

	world::entity cape = draping_add ( game, { 0.0, 5.0, 0.0 }, how );
	world::entity left = draping_pin ( game, { -1.0, 6.0, 0.0 }, cape, 0.05f );
	world::entity right = draping_pin ( game, { 1.5, 6.0, 0.0 }, cape, 0.05f );

	bodies_run ( bench.bodies, 60 );

	stock::list < stock::vector3 > points = draping_points ( game, cape );

	report.close ( points [ 0 ].x, -1.0, 0.0001, "a pin holds the corner it covers" );
	report.close ( points [ 10 ].x, 1.0, 0.0001, "one that covers nothing holds the nearest point where it is" );

	for ( int32_t i = 1; i <= 60; i++ ) {

		draping_move ( game, left, { -1.0, 6.0, i * 0.02 } );
		draping_move ( game, right, { 1.5, 6.0, i * 0.02 } );
		bodies_run ( bench.bodies, 1 );

	}

	points = draping_points ( game, cape );
	report.close ( points [ 0 ].z, 1.2, 0.0001, "both carry it along" );
	report.close ( points [ 10 ].z, 1.2, 0.0001, "point for point" );
	report.expect ( points [ 115 ].z < 1.1f, "the free end trails behind" );
	world::world_destroy ( game, right );
	bodies_run ( bench.bodies, 120 );
	points = draping_points ( game, cape );
	report.expect ( points [ 10 ].y < 5.5f, "a pin that goes away lets go" );
	report.close ( points [ 0 ].y, 6.0, 0.0001, "and the other still holds" );

}

void tests::draping_flies_in_the_wind ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	lathe::force_zone_3d wind;

	bodies_bench_start ( bench.bodies );
	how.hold = lathe::CLOTH_SIDE;
	how.size = { 2.0f, 1.0f };
	how.columns = 16;
	how.rows = 8;
	how.weight = 0.1f;
	how.damping = 1.0f;
	wind.push = { 0.0f, 0.0f, 0.0f };
	wind.flow = { 8.0f, 0.0f, 0.0f };
	wind.gust = 0.5f;

	world::entity flag = draping_add ( game, { 1.0, 5.0, 0.0 }, how );

	bodies_run ( bench.bodies, 600 );

	float still = draping_points ( game, flag ) [ 76 + 8 ].x;
	world::entity blower = zones_make ( game, wind, 0.0, 5.0, 0.0, 8.0f, 4.0f, 4.0f );
	float moved = 0.0f;
	double out = 0.0;

	report.expect ( stock::abs ( still ) < 0.6f, "a flag droops in still air" );
	bodies_run ( bench.bodies, 180 );

	for ( int32_t i = 0; i < 120; i++ ) {

		stock::vector3 before = draping_points ( game, flag ) [ 84 ];

		bodies_run ( bench.bodies, 1 );

		stock::vector3 now = draping_points ( game, flag ) [ 84 ];

		moved += stock::length ( now - before );
		out += static_cast < double > ( now.x ) / 120.0;

	}

	report.expect ( out > 1.6, stock::writer ( ).add ( "it stands out in wind, " ).fixed ( out, 2 ).add ( " m of 2" ).get ( ) );
	report.expect ( moved > 1.0f, stock::writer ( ).add ( "and flutters in gusts, " ).fixed ( static_cast < double > ( moved ), 2 ).add ( " m in two seconds" ).get ( ) );
	world::world_destroy ( game, blower );
	bodies_run ( bench.bodies, 2000 );

	stock::vector3 before = draping_points ( game, flag ) [ 84 ];

	bodies_run ( bench.bodies, 60 );
	report.expect ( stock::abs ( before.x ) < 0.6f && stock::length ( draping_points ( game, flag ) [ 84 ] - before ) < 0.01f, stock::writer ( ).add ( "the wind gone, it droops and comes to rest at " ).fixed ( static_cast < double > ( before.x ), 3 ).get ( ) );

}

void tests::draping_sinks_slowly_and_is_lifted ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	lathe::force_zone_3d what;
	stock::quaternion lying = { -0.70710677f, 0.0f, 0.0f, 0.70710677f };

	bodies_bench_start ( bench.bodies );
	how.hold = lathe::CLOTH_LOOSE;
	how.size = { 1.0f, 1.0f };
	how.columns = 6;
	how.rows = 6;
	what.kind = lathe::ZONE_WATER;
	zones_make ( game, what, 0.0, 0.0, 0.0, 6.0f, 10.0f, 6.0f );
	what = lathe::force_zone_3d ( );
	what.push = { 0.0f, 9.81f, 0.0f };
	zones_make ( game, what, 20.0, 0.0, 0.0, 6.0f, 10.0f, 6.0f );

	world::entity wet = draping_add ( game, { 0.0, 4.0, 0.0 }, how );
	world::entity lifted = draping_add ( game, { 20.0, 2.0, 0.0 }, how );

	surfaces_give ( game, wet, game.types.rotation, &lying, sizeof ( lying ) );
	bodies_run ( bench.bodies, 60 );

	double from = draping_height ( game, wet );

	bodies_run ( bench.bodies, 60 );
	report.close ( from - draping_height ( game, wet ), 0.0626, 0.012, "flat in water, a sheet of 0.2 kg a square meter sinks about 6 cm a second" );
	report.close ( draping_height ( game, lifted ), 2.0, 0.02, "a push as strong as gravity holds it in the air" );

}

void tests::draping_moves_whole_when_its_entity_jumps ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;

	bodies_bench_start ( bench.bodies );
	how.columns = 8;
	how.rows = 8;

	world::entity curtain = draping_add ( game, { 0.0, 5.0, 0.0 }, how );

	bodies_run ( bench.bodies, 1500 );

	stock::list < stock::vector3 > before = draping_points ( game, curtain );

	draping_move ( game, curtain, { 40.0, 5.0, 0.0 } );
	bodies_run ( bench.bodies, 1 );

	stock::list < stock::vector3 > after = draping_points ( game, curtain );
	float worst = 0.0f;

	for ( int32_t i = 0; i < after.count ( ); i++ )
		worst = stock::max ( worst, stock::length ( after [ i ] - before [ i ] - stock::vector3 { 40.0f, 0.0f, 0.0f } ) );

	report.close ( worst, 0.0, 0.005, "a curtain moved 40 meters at once hangs there as it did" );
	draping_move ( game, curtain, { 3000.0, 5.0, 0.0 } );
	bodies_run ( bench.bodies, 300 );
	before = draping_points ( game, curtain );
	bodies_run ( bench.bodies, 60 );
	after = draping_points ( game, curtain );
	worst = 0.0f;

	for ( int32_t i = 0; i < after.count ( ); i++ )
		worst = stock::max ( worst, stock::length ( after [ i ] - before [ i ] ) );

	report.close ( worst, 0.0, 0.01, "and three kilometers out it hangs as still" );

}

void tests::draping_is_drawn_between_ticks ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	world::smoothing smooth;

	bodies_bench_start ( bench.bodies );
	how.hold = lathe::CLOTH_LOOSE;
	how.columns = 4;
	how.rows = 4;

	world::entity sheet = draping_add ( game, { 0.0, 5.0, 0.0 }, how );

	bodies_run ( bench.bodies, 20 );

	float before = draping_points ( game, sheet ) [ 0 ].y;

	bodies_run ( bench.bodies, 1 );

	float now = draping_points ( game, sheet ) [ 0 ].y;

	smooth.blend = 0.25f;
	game.smooth = &smooth;
	report.close ( draping_points ( game, sheet ) [ 0 ].y, before + ( now - before ) * 0.25f, 0.0001, "a quarter of the way to the next tick, cloth is drawn a quarter of the way" );
	game.smooth = nullptr;
	report.expect ( now < before - 0.01f, "while it falls" );

}

void tests::draping_tears_where_it_is_pulled_hardest ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	stock::list < stock::vector3d > lines;
	stock::list < play::drape > all;

	bodies_bench_start ( bench.bodies );
	how.columns = 8;
	how.rows = 8;
	how.stretch = 0.02f;
	how.strength = 200.0f;

	world::entity sheet = draping_add ( game, { 0.0, 5.0, 0.0 }, how );
	world::entity pin = draping_pin ( game, { 0.0, 4.0, 0.0 }, sheet, 0.3f );

	bodies_run ( bench.bodies, 120 );
	play::draping_read ( game, all );
	report.same ( all [ 0 ].rips.splits.count ( ), 0, "hanging, it holds" );
	play::drape_looks_lines ( game, sheet, lines );

	int32_t border = lines.count ( );

	for ( int32_t i = 1; i <= 60; i++ ) {

		draping_move ( game, pin, { 0.0, 4.0 - i * 0.03, 0.0 } );
		bodies_run ( bench.bodies, 1 );

	}

	stock::list < stock::vector3 > points = draping_points ( game, sheet );

	play::draping_read ( game, all );
	play::drape_looks_lines ( game, sheet, lines );
	report.expect ( all [ 0 ].rips.splits.count ( ) > 3, stock::writer ( ).add ( "pulled down 1.8 meters, it tears at " ).number ( all [ 0 ].rips.splits.count ( ) ).add ( " points" ).get ( ) );
	report.same ( points.count ( ), 81 + all [ 0 ].rips.splits.count ( ), "each a point more" );
	report.expect ( lines.count ( ) > border, "and has more edges" );
	report.close ( points [ 0 ].y, 6.0, 0.0001, "its corner still hangs from the top" );

}

void tests::draping_torn_points_keep_their_place ( check& report ) {

	physics::fabric fabric;
	physics::soft_form whole;
	physics::soft_form torn;
	physics::soft_state state;
	physics::soft_rips rips;
	int32_t moved = 0;
	int32_t most = 0;

	physics::weaving_sheet ( { 2.0f, 2.0f }, 12, 12, fabric, whole );
	torn = whole;
	physics::softness_start ( whole, { }, { }, state );

	for ( int32_t round = 0; round < 12; round++ ) {

		int32_t before = rips.splits.count ( );

		for ( int32_t i = 0; i < state.points.count ( ); i++ )
			state.points [ i ] = torn.rest [ i ] * ( 2.0f + static_cast < float > ( ( i + round ) % 3 ) );

		physics::tearing_run ( torn, 1.0f, state, rips );
		most = stock::max ( most, rips.splits.count ( ) - before );
		physics::weaving_torn ( whole, rips, fabric, true, torn );

	}

	for ( int32_t f = 0; f < whole.faces.count ( ); f++ )
		for ( int32_t c = 0; c < 3; c++ )
			moved += torn.rest [ torn.faces [ f ].points [ c ] ] == whole.rest [ whole.faces [ f ].points [ c ] ] ? 0 : 1;

	report.expect ( most > 1 && rips.splits.count ( ) > 40, stock::writer ( ).add ( "torn at up to " ).number ( most ).add ( " points a tick, " ).number ( rips.splits.count ( ) ).add ( " in all" ).get ( ) );
	report.same ( moved, 0, "every corner still rests where it was woven" );

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;

	bodies_bench_start ( bench.bodies );
	how.size = { 1.0f, 2.0f };
	how.columns = 8;
	how.rows = 16;
	how.strength = 8.0f;

	world::entity rag = draping_add ( game, { 0.0, 4.0, 0.0 }, how );
	stock::list < play::drape > all;
	float fastest = 0.0f;

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		bodies_run ( bench.bodies, 1 );
		play::draping_read ( game, all );

		for ( stock::vector3 velocity : all [ 0 ].state.velocities )
			fastest = stock::max ( fastest, stock::length ( velocity ) );

	}

	report.expect ( all [ 0 ].rips.splits.count ( ) > 100 && draping_points ( game, rag ).count ( ) == 153 + all [ 0 ].rips.splits.count ( ), "a sheet too weak for its own weight falls to pieces" );
	report.expect ( fastest < 12.0f, stock::writer ( ).add ( "that fall and do not fly off, at most " ).fixed ( static_cast < double > ( fastest ), 1 ).add ( " m/s" ).get ( ) );

}

void tests::draping_cuts_models ( check& report ) {

	forming_bench bench;
	lathe::cloth_3d how;

	if ( !report.expect ( forming_bench_start ( bench ), "a folder for the test" ) )
		return;

	world::world& game = bench.bodies.game;

	how.hold = lathe::CLOTH_TOP;

	world::entity sack = draping_add ( game, { 0.0, 3.0, 0.0 }, how );

	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	forming_name_model ( game, sack, game.types.cloth_3d, __builtin_offsetof ( lathe::cloth_3d, model ), "step.obj" );
	report.same ( draping_points ( game, sack ).count ( ), 16, "a model of 16 corners is a cloth of 16 points" );
	bodies_run ( bench.bodies, 300 );

	float highest = 0.0f;
	float lowest = 10.0f;

	for ( stock::vector3 point : draping_points ( game, sack ) ) {

		highest = stock::max ( highest, point.y );
		lowest = stock::min ( lowest, point.y );

	}

	report.close ( highest, 2.0, 0.02, "a box of tight cloth keeps its shape" );
	report.close ( lowest, 0.01, 0.002, "and nothing holds it up, so it stands on the ground" );
	forming_name_model ( game, sack, game.types.cloth_3d, __builtin_offsetof ( lathe::cloth_3d, model ), "missing.obj" );
	bodies_run ( bench.bodies, 1 );
	report.same ( draping_points ( game, sack ).count ( ), 0, "a file that is not there is no cloth" );

}

void tests::draping_gives_the_same_bits_however_it_runs ( check& report ) {

	draping_bench bench;
	jobs::pool workers;
	world::snapshot halfway;

	draping_scene ( bench );
	bodies_run ( bench.bodies, 60 );
	world::snapshot_take ( bench.bodies.game, halfway );
	bodies_run ( bench.bodies, 120 );

	uint64_t first = draping_hash ( bench.bodies.game );

	world::snapshot_restore ( bench.bodies.game, halfway );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 120 );
	workers.stop ( );
	report.expect ( draping_hash ( bench.bodies.game ) == first, "played again from a snapshot on three workers, cloth does the same to the bit" );
	report.expect ( first == DRAPING_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::draping_shows_both_sides ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	stock::list < graphics::mesh_item > items;
	stock::list < stock::vector3d > lines;

	bodies_bench_start ( bench.bodies );
	how.columns = 2;
	how.rows = 3;

	world::entity sheet = draping_add ( game, { 10.0, 5.0, 0.0 }, how );

	play::drape_looks_gather ( game, { 9.0, 5.0, 0.0 }, LATHE_LAYERS_ALL, items );

	if ( !report.expect ( items.count ( ) == 1 && items [ 0 ].sheet.get ( ), "a cloth is one thing to draw" ) )
		return;

	const graphics::mesh_sheet& made = *items [ 0 ].sheet.get ( );

	report.same ( made.corners.count ( ), 72, "its 12 triangles are drawn from both sides" );
	report.close ( items [ 0 ].model [ 12 ], 1.0, 0.0001, "a meter to the right of the eye" );
	report.close ( made.points [ 5 ], 1.0, 0.0001, "one side faces +z" );
	report.close ( made.points [ 12 * SHEET_POINT_FLOATS + 5 ], -1.0, 0.0001, "and one -z" );
	report.expect ( play::drape_looks_lines ( game, sheet, lines ), "a chosen cloth is outlined" );
	report.same ( lines.count ( ), 10 * 2 + 3 * 2 * BODIES_RING_STEPS, "along its ten edges, with a ring at each of the three points it hangs from" );

}

void tests::draping_is_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	lathe::cloth_3d what;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "cloth_add hold=side" );

	if ( !report.expect ( made.fine, made.message.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

	stock::bytes_copy ( &what, world::world_read ( bench.game, one, bench.game.types.cloth_3d ), sizeof ( what ) );
	report.expect ( bench.doc.at == steps + 1 && what.hold == lathe::CLOTH_SIDE, "cloth held at its side is one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "cloth_add id=" ).add ( made.value ).get ( ) ).fine, "an entity is one cloth" );

	workshop::action_result wind = workshop::actions_command ( registry, at, "zone_add kind=wind" );

	if ( !report.expect ( wind.fine, wind.message.get ( ) ) )
		return;

	one = world::scenes_find ( bench.game, workshop::actions_id ( wind.value.get ( ) ) );
	report.expect ( world::world_has ( bench.game, one, bench.game.types.force_zone_3d ) && !world::world_has ( bench.game, one, bench.game.types.collider_3d ), "a wind blows everywhere" );
	report.expect ( !workshop::actions_command ( registry, at, "zone_add kind=wind flat=true" ).fine, "and only in 3D" );

}

void tests::draping_tests ( suite& into ) {

	into.add ( "draping_hangs_from_what_holds_it", draping_hangs_from_what_holds_it );
	into.add ( "draping_hangs_level_when_solved_often", draping_hangs_level_when_solved_often );
	into.add ( "draping_follows_its_pins", draping_follows_its_pins );
	into.add ( "draping_flies_in_the_wind", draping_flies_in_the_wind );
	into.add ( "draping_sinks_slowly_and_is_lifted", draping_sinks_slowly_and_is_lifted );
	into.add ( "draping_moves_whole_when_its_entity_jumps", draping_moves_whole_when_its_entity_jumps );
	into.add ( "draping_is_drawn_between_ticks", draping_is_drawn_between_ticks );
	into.add ( "draping_tears_where_it_is_pulled_hardest", draping_tears_where_it_is_pulled_hardest );
	into.add ( "draping_torn_points_keep_their_place", draping_torn_points_keep_their_place );
	into.add ( "draping_cuts_models", draping_cuts_models );
	into.add ( "draping_gives_the_same_bits_however_it_runs", draping_gives_the_same_bits_however_it_runs );
	into.add ( "draping_shows_both_sides", draping_shows_both_sides );
	into.add ( "draping_is_made_by_an_action", draping_is_made_by_an_action );

}