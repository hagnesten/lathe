#include "tests/carving_tests/carving_tests.h"
#include "tests/breaking_tests/breaking_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "image/transfer/transfer.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "workshop/hollowing/hollowing.h"
#include "workshop/project/project.h"
#include "stock/strings/paths/paths.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "jobs/pool/pool.h"
#include "play/carve_looks/carve_looks.h"
#include "play/carving/carving.h"
#include "play/forming/forming.h"
#include "play/moving/moving.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "workshop/actions/actions.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

tests::carving_bench::carving_bench ( ) {

	bodies_bench_start ( bodies );
	surfaces_slab ( bodies.game, 0.0, -0.5, 0.0, 60.0f, 1.0f, 60.0f );

}

tests::carving_bench::~carving_bench ( ) {

	play::forming_close ( );
	play::carving_close ( );

}

world::entity tests::carving_block ( world::world& game, stock::vector3d at, lathe::vector3 size, float cell, bool moving ) {

	world::entity one = bodies_solid ( game, at.x, at.y, at.z, TYPES_COLLIDER_BOX, moving );
	lathe::voxels_3d rule;

	rule.size = size;
	rule.cell = cell;
	world::cells_put ( game, one, game.types.voxels_3d, rule );

	return one;

}

lathe::voxels_3d* tests::carving_rule ( world::world& game, world::entity one ) {

	return world::cells_edit < lathe::voxels_3d > ( game, one, game.types.voxels_3d );

}

void tests::carving_ball ( world::world& game, world::entity into, stock::vector3 at, float radius, float power ) {

	lathe::carve_3d told;

	told.into = world::cells_entity ( into );
	told.at = { at.x, at.y, at.z };
	told.radius = radius;
	told.power = power;
	world::events_post ( game, game.types.carve_3d, &told, sizeof ( told ) );

}

void tests::carving_box ( world::world& game, world::entity into, stock::vector3 at, stock::vector3 half ) {

	lathe::carve_3d told;

	told.into = world::cells_entity ( into );
	told.at = { at.x, at.y, at.z };
	told.half = { half.x, half.y, half.z };
	told.shape = lathe::CARVE_BOX;
	world::events_post ( game, game.types.carve_3d, &told, sizeof ( told ) );

}

int32_t tests::carving_cells ( const world::world& game, world::entity one ) {

	play::carving_volume what;

	return play::carving_open ( game, one, what ) ? what.grid.head->solid : 0;

}

stock::list < world::entity > tests::carving_loose ( const world::world& game ) {

	stock::list < world::entity > all;
	stock::list < world::entity > made;

	play::moving_gather ( game, game.types.voxels_3d, all );

	for ( world::entity one : all ) {

		lathe::voxels_3d rule;

		if ( world::cells_read ( game, one, game.types.voxels_3d, rule ) && rule.since > 0 )
			made.push ( one );

	}

	return made;

}

uint64_t tests::carving_scene_hash ( const world::world& game ) {

	stock::list < world::entity > all;
	uint64_t hash = bodies_hash ( game );

	play::moving_gather ( game, game.types.voxels_3d, all );

	for ( world::entity one : all ) {

		play::carving_volume what;
		uint64_t held = play::carving_open ( game, one, what ) ? sim::chunks_hash ( what.grid ) : 0;

		hash = stock::hash_bytes ( &held, sizeof ( held ), hash );

	}

	return hash;

}

void tests::carving_holds_what_lies_on_it ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;

	carving_block ( game, { 0.0, 1.0, 0.0 }, { 4.0f, 2.0f, 2.0f }, 0.1f, false );

	world::entity ball = bodies_solid ( game, 0.3, 3.0, 0.2, TYPES_COLLIDER_SPHERE, true );
	world::entity crate = carving_block ( game, { 6.0, 1.0, 0.0 }, { 1.0f, 1.0f, 1.0f }, 0.1f, true );

	bodies_run ( bench.bodies, 150 );
	report.close ( bodies_where ( game, ball ).y, 2.5, 0.01, "a ball comes to rest on a still volume" );
	report.close ( bodies_where ( game, crate ).y, 0.5, 0.01, "and a loose one on the floor" );
	report.same ( carving_cells ( game, crate ), 1000, "with every cell it began with" );

}

void tests::carving_opens_a_way_through ( check& report ) {

	double ends [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		carving_bench bench;
		world::world& game = bench.bodies.game;
		world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f, false );

		if ( i == 1 )
			carving_ball ( game, wall, { 0.0f, 1.5f, 0.0f }, 0.8f, 0.0f );

		bodies_run ( bench.bodies, 2 );

		world::entity ball = breaking_ball ( game, { 0.0, 1.5, 2.0 }, 1.0f, { 0.0f, 0.0f, -6.0f } );

		bodies_run ( bench.bodies, 60 );
		ends [ i ] = bodies_where ( game, ball ).z;

		if ( i == 1 )
			report.expect ( carving_cells ( game, wall ) < 6000 && carving_cells ( game, wall ) > 4500, stock::writer ( ).add ( "the hole leaves " ).number ( carving_cells ( game, wall ) ).add ( " of 6000 cells" ).get ( ) );

	}

	report.expect ( ends [ 0 ] > 0.7, "a whole wall stops a ball" );
	report.close ( ends [ 1 ], -4.0, 0.05, "and lets it through where it was cut" );

}

void tests::carving_drops_what_nothing_holds ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 2.0f, 3.0f, 0.5f }, 0.1f, false );
	lathe::rigid_body_3d rigid;

	carving_box ( game, wall, { 0.0f, 1.0f, 0.0f }, { 2.0f, 0.2f, 1.0f } );
	bodies_run ( bench.bodies, 2 );

	stock::list < world::entity > loose = carving_loose ( game );

	if ( !report.same ( loose.count ( ), 1, "a wall cut across loses its top as one piece" ) )
		return;

	world::cells_read ( game, loose [ 0 ], game.types.rigid_body_3d, rigid );
	report.same ( carving_cells ( game, wall ), 20 * 8 * 5, "the foot stays" );
	report.same ( carving_cells ( game, loose [ 0 ] ), 20 * 18 * 5, "the rest is in the piece" );
	report.close ( rigid.mass, 1800.0 * 0.001 * 2400.0, 0.5, "which weighs what its cells weigh" );
	report.close ( bodies_where ( game, loose [ 0 ] ).y, 2.1, 0.01, "and starts where it was" );
	bodies_run ( bench.bodies, 90 );
	report.close ( bodies_where ( game, loose [ 0 ] ).y, 1.7, 0.02, "then falls onto the foot" );

}

void tests::carving_splits_a_body ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity beam = carving_block ( game, { 0.0, 5.0, 0.0 }, { 3.0f, 0.4f, 0.4f }, 0.1f, true );
	lathe::rigid_body_3d* rigid = world::cells_edit < lathe::rigid_body_3d > ( game, beam, game.types.rigid_body_3d );
	lathe::rigid_body_3d parts [ 2 ];

	rigid->gravity_scale = 0.0f;
	rigid->angular_damping = 0.0f;
	rigid->linear_damping = 0.0f;
	rigid->angular_velocity = { 0.0f, 0.0f, 2.0f };
	bodies_run ( bench.bodies, 1 );
	carving_ball ( game, beam, { 0.5f, 5.0f, 0.0f }, 0.35f, 0.0f );
	bodies_run ( bench.bodies, 1 );

	stock::list < world::entity > loose = carving_loose ( game );

	if ( !report.same ( loose.count ( ), 1, "a turning beam cut in two gives one new body" ) )
		return;

	world::cells_read ( game, beam, game.types.rigid_body_3d, parts [ 0 ] );
	world::cells_read ( game, loose [ 0 ], game.types.rigid_body_3d, parts [ 1 ] );
	report.expect ( carving_cells ( game, beam ) > carving_cells ( game, loose [ 0 ] ), "the larger half stays the beam" );
	report.close ( parts [ 0 ].mass, carving_cells ( game, beam ) * 2.4, 0.1, "with the mass of what is left" );
	report.close ( parts [ 1 ].angular_velocity.z, 2.0, 0.01, "the other half turns as it did" );
	report.close ( parts [ 1 ].velocity.y, 2.0 * bodies_where ( game, loose [ 0 ] ).x, 0.05, "and flies off with the speed it had there" );

}

void tests::carving_loses_what_is_small ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity post = carving_block ( game, { 0.0, 1.0, 0.0 }, { 0.2f, 2.0f, 0.2f }, 0.1f, false );

	carving_box ( game, post, { 0.0f, 1.8f, 0.0f }, { 0.5f, 0.1f, 0.5f } );
	bodies_run ( bench.bodies, 2 );
	report.same ( carving_loose ( game ).count ( ), 0, "four cells on their own do not become a body" );
	report.same ( carving_cells ( game, post ), 17 * 4, "and are gone" );

}

void tests::carving_by_shots ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f, false );
	const play::carving_kit& kit = *play::carving_kit_find ( "" );
	float strength = kit.kit.kinds [ 1 ].strength;

	breaking_shot ( game, wall, { 0.55f, 1.55f, 0.25f }, { 0.0f, 0.0f, -0.5f * strength } );
	bodies_run ( bench.bodies, 2 );
	report.same ( carving_cells ( game, wall ), 6000, "a shot weaker than a cell takes nothing" );
	breaking_shot ( game, wall, { 0.55f, 1.55f, 0.25f }, { 0.0f, 0.0f, -1.5f * strength } );
	bodies_run ( bench.bodies, 2 );
	report.same ( carving_cells ( game, wall ), 5999, "one that is just strong enough takes one" );
	breaking_shot ( game, wall, { -0.55f, 1.55f, 0.25f }, { 0.0f, 0.0f, -100.0f * strength } );
	bodies_run ( bench.bodies, 2 );

	int32_t gone = 5999 - carving_cells ( game, wall );

	report.expect ( gone > 10 && gone < 100, stock::writer ( ).add ( "a harder one makes a crater of " ).number ( gone ).add ( " cells" ).get ( ) );

}

void tests::carving_fills ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity box = carving_block ( game, { 0.0, 1.0, 0.0 }, { 2.0f, 2.0f, 2.0f }, 0.1f, false );
	lathe::fill_3d told;

	carving_rule ( game, box )->kind = 0;

	world::entity ball = bodies_solid ( game, 0.0, 4.0, 0.0, TYPES_COLLIDER_SPHERE, true );

	bodies_run ( bench.bodies, 1 );
	report.same ( carving_cells ( game, box ), 0, "a volume can begin empty" );
	told.into = world::cells_entity ( box );
	told.at = { 0.0f, 0.5f, 0.0f };
	told.half = { 1.0f, 0.5f, 1.0f };
	told.shape = lathe::CARVE_BOX;
	told.kind = 3;
	world::events_post ( game, game.types.fill_3d, &told, sizeof ( told ) );
	bodies_run ( bench.bodies, 2 );
	report.same ( carving_cells ( game, box ), 4000, "and be filled while the game runs" );
	bodies_run ( bench.bodies, 150 );
	report.close ( bodies_where ( game, ball ).y, 1.5, 0.01, "then it carries a ball" );

}

void tests::carving_clears_its_pieces ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity comb = carving_block ( game, { 0.0, 1.0, 0.0 }, { 4.0f, 2.0f, 0.2f }, 0.1f, false );

	carving_rule ( game, comb )->most = 3;

	for ( int32_t i = 0; i < 6; i++ ) {

		float x = -1.75f + static_cast < float > ( i ) * 0.6f;

		carving_box ( game, comb, { x, 1.5f, 0.0f }, { 0.25f, 0.5f, 0.5f } );
		carving_box ( game, comb, { x, 1.5f, 0.0f }, { 0.25f, 0.5f, 0.5f } );

		lathe::fill_3d told;

		told.into = world::cells_entity ( comb );
		told.at = { x, 1.7f, 0.0f };
		told.half = { 0.15f, 0.15f, 0.1f };
		told.shape = lathe::CARVE_BOX;
		world::events_post ( game, game.types.fill_3d, &told, sizeof ( told ) );
		bodies_run ( bench.bodies, 2 );
		carving_ball ( game, comb, { x, 0.95f, 0.0f }, 0.06f, 0.0f );
		bodies_run ( bench.bodies, 2 );
		report.expect ( carving_loose ( game ).count ( ) == stock::min ( i + 1, 3 ), stock::writer ( ).add ( "after cut " ).number ( i + 1 ).add ( " there are " ).number ( carving_loose ( game ).count ( ) ).add ( " pieces" ).get ( ) );

	}

}

void tests::carving_tells_the_game ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 2.0f, 3.0f, 0.5f }, 0.1f, false );
	lathe::carved_3d told;
	int32_t count = 0;

	bodies_run ( bench.bodies, 1 );
	carving_box ( game, wall, { 0.0f, 1.0f, 0.0f }, { 2.0f, 0.2f, 1.0f } );

	for ( int32_t i = 0; i < 4 && carving_loose ( game ).empty ( ); i++ )
		world::schedule_run_phase ( bench.bodies.plan, game, world::phase::TICK, nullptr );

	world::events_advance ( game );

	const uint8_t* bytes = world::events_read ( game, game.types.carved_3d, count );

	if ( !report.same ( count, 1, "a cut is told once" ) )
		return;

	stock::bytes_copy ( &told, bytes, sizeof ( told ) );
	report.expect ( told.from.index == wall.index, "of which volume" );
	report.same ( told.cells, 20 * 4 * 5, "how many cells went" );
	report.same ( told.loose, 1, "how many pieces came loose" );
	report.close ( told.weight, 400 * 2.4, 0.1, "what they weighed" );
	report.close ( told.middle.y, 1.0, 0.001, "and where" );

}

void tests::carving_gives_the_same_bits_however_it_runs ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	jobs::pool workers;
	world::snapshot halfway;
	world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f, false );

	carving_block ( game, { 0.5, 4.0, 0.0 }, { 1.0f, 1.0f, 1.0f }, 0.1f, true );
	bodies_run ( bench.bodies, 10 );
	carving_ball ( game, wall, { -1.0f, 0.8f, 0.0f }, 0.7f, 0.0f );
	bodies_run ( bench.bodies, 5 );
	world::snapshot_take ( game, halfway );

	uint64_t ends [ 2 ] = { };
	int32_t parts = 0;

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( i == 1 ) {

			world::snapshot_restore ( game, halfway );
			play::forming_close ( );
			play::carving_close ( );
			workers.start ( 3 );
			bench.bodies.plan.workers = &workers;

		}

		carving_box ( game, wall, { 0.0f, 1.2f, 0.0f }, { 3.0f, 0.15f, 1.0f } );
		bodies_run ( bench.bodies, 40 );
		carving_ball ( game, { }, { 0.4f, 1.6f, 0.1f }, 0.6f, 0.0f );
		carving_box ( game, { }, { -0.4f, 2.0f, 0.0f }, { 0.12f, 3.0f, 1.0f } );
		bodies_run ( bench.bodies, 80 );
		parts = carving_loose ( game ).count ( );
		ends [ i ] = carving_scene_hash ( game );

	}

	workers.stop ( );
	report.expect ( parts > 1, stock::writer ( ).number ( parts ).add ( " pieces lie about" ).get ( ) );
	report.expect ( ends [ 0 ] == ends [ 1 ], "played again on three workers they lie the same to the bit" );
	report.expect ( ends [ 0 ] == CARVING_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( ends [ 0 ], 16 ).get ( ) );

}

void tests::carving_is_made_by_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	auto run = [ & ] ( const char* before, const stock::text& id, const char* after ) {

		return workshop::actions_command ( registry, at, stock::writer ( ).add ( before ).add ( id ).add ( after ).get ( ) );

	};

	workshop::action_result made = run ( "voxels_add size=\"2 2 1\" kind=brick", stock::text ( ), "" );

	if ( !report.expect ( made.fine, made.message.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );
	int32_t steps = bench.doc.at;

	report.same ( carving_cells ( bench.game, one ), 4000, "a volume 2 by 2 by 1 meters has 4000 cells" );

	workshop::action_result cut = run ( "voxels_carve shape=box at=\"0 1 0\" size=\"1 1 2\" id=", made.value, "" );

	report.expect ( cut.fine && bench.doc.at == steps + 1, cut.message.get ( ) );
	report.same ( carving_cells ( bench.game, one ), 3000, "a window is cut in one step" );
	report.expect ( run ( "voxels_fill shape=box at=\"0 0.75 0\" size=\"1 0.5 1\" kind=wood id=", made.value, "" ).fine, "and half filled with wood" );
	report.same ( carving_cells ( bench.game, one ), 3500, "with 500 cells" );

	workshop::action_result read = run ( "voxels_read id=", made.value, "" );

	report.expect ( read.fine && read.value.find ( "\"brick\"" ) >= 0 && read.value.find ( "\"wood\"" ) >= 0, "which are read back by kind" );
	report.expect ( !run ( "voxels_carve at=\"9 9 9\" id=", made.value, "" ).fine, "a cut that meets nothing is refused" );
	report.expect ( !run ( "voxels_fill at=\"0 1 0\" kind=cheese id=", made.value, "" ).fine, "so is a kind it does not have" );
	report.expect ( !run ( "voxels_carve shape=capsule at=\"0 1 0\" id=", made.value, "" ).fine, "and a capsule without an end" );
	workshop::journal_undo ( bench.doc );
	workshop::journal_undo ( bench.doc );
	report.same ( carving_cells ( bench.game, one ), 4000, "undone twice it is whole" );
	play::carving_close ( );

}

void tests::carving_draws_every_kind ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 2.0f, 3.0f, 0.5f }, 0.1f, false );
	lathe::fill_3d told;
	stock::list < graphics::mesh_item > items;
	stock::list < stock::vector3d > lines;

	told.into = world::cells_entity ( wall );
	told.at = { 0.0f, 0.25f, 0.0f };
	told.half = { 2.0f, 0.25f, 1.0f };
	told.shape = lathe::CARVE_BOX;
	told.kind = 2;
	world::events_post ( game, game.types.fill_3d, &told, sizeof ( told ) );
	bodies_run ( bench.bodies, 2 );
	play::carve_looks_gather ( game, { }, LATHE_LAYERS_ALL, items );

	if ( !report.same ( items.count ( ), 2, "a wall of two kinds is drawn in two parts" ) )
		return;

	report.expect ( items [ 0 ].sheet_first == 0 && items [ 1 ].sheet_first == items [ 0 ].sheet_count && items [ 0 ].sheet_count + items [ 1 ].sheet_count == items [ 0 ].sheet.get ( )->corners.count ( ), "that share one sheet and leave nothing out" );
	report.expect ( items [ 1 ].color [ 0 ] > items [ 1 ].color [ 2 ] * 1.5f, "the brick one is red" );
	report.expect ( play::carve_looks_lines ( game, wall, lines ) && lines.count ( ) == 24, "and a chosen one has its twelve edges outlined" );

	world::entity road = carving_block ( game, { 20.0, 0.5, 0.0 }, { 14.0f, 0.4f, 2.0f }, 0.1f, false );
	const graphics::mesh_sheet* before [ 3 ] = { };
	const graphics::mesh_sheet* after [ 3 ] = { };

	const graphics::mesh_sheet** both [ 2 ] = { before, after };

	for ( const graphics::mesh_sheet** sheets : both ) {

		play::carving_volume what;
		play::carve_look look;

		play::carving_look_up ( game, road, what );

		if ( !report.expect ( play::carve_looks_find ( game, road, what, look ) && look.parts.count ( ) == 3, "140 cells are drawn in three groups of 64" ) )
			return;

		for ( int32_t i = 0; i < 3; i++ )
			sheets [ i ] = look.parts [ i ].sheet.get ( );

		carving_ball ( game, road, { 26.5f, 0.7f, 0.0f }, 0.3f, 0.0f );
		bodies_run ( bench.bodies, 2 );

	}

	report.expect ( before [ 0 ] == after [ 0 ] && before [ 1 ] == after [ 1 ] && before [ 2 ] != after [ 2 ], "and a cut makes only the group it is in anew" );

	play::carving_volume whole;
	stock::list < uint64_t > marks;
	uint64_t keys [ 2 ] = { };

	play::carving_open ( game, road, whole );

	for ( uint64_t& key : keys ) {

		sim::skinning_marks ( whole.grid, marks );
		key = sim::skinning_group_key ( whole.grid, marks, { 1, 0, 0 } );
		sim::carving_grow ( whole.bytes, sim::carving_ball ( { 128.5f, 1.5f, 5.5f }, 0.6f, CARVING_ALL ) );
		sim::chunks_open ( whole.bytes.data ( ), whole.bytes.count ( ), whole.grid );
		sim::chunks_set ( whole.grid, 128, 1, 5, 0 );

	}

	report.expect ( keys [ 0 ] != keys [ 1 ], "but one at the edge makes the group beside it anew too" );
	play::carve_looks_close ( );

}

void tests::carving_is_made_from_a_model ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project opened;
	stock::text root;
	stock::text file;
	stock::text why;

	if ( !report.expect ( content_bench ( root, file ) && workshop::project_open ( file, opened, why ), why.get ( ) ) )
		return;

	stock::text art = stock::path_join ( root, "Bench/art" );
	const char* points = "v 0 0 0\nv 2 0 0\nv 2 1 0\nv 0 1 0\nv 0 0 1\nv 2 0 1\nv 2 1 1\nv 0 1 1\n";
	const char* sides = "f 1 4 3 2\nf 5 6 7 8\nf 1 2 6 5\nf 4 8 7 3\nf 1 5 8 4\nf 2 3 7 6\n";

	build_write ( art, "crate.obj", stock::writer ( ).add ( "mtllib crate.mtl\n" ).add ( points ).add ( "usemtl plank\n" ).add ( sides ).get ( ) );
	build_write ( art, "crate.mtl", "newmtl plank\nKd 0.35 0.2 0.08\n" );
	build_write ( art, "open.obj", stock::writer ( ).add ( points ).add ( "f 5 6 7 8\n" ).get ( ) );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &opened;
	animation::shelf_root ( stock::path_join ( root, "Bench" ) );

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "voxels_model path=\"art/crate.obj\" cell=0.1 moving=true" );

	if ( report.expect ( made.fine, made.message.get ( ) ) ) {

		world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );
		play::carving_volume what;

		report.same ( bench.doc.at, steps + 1, "a volume is made from a model in one step" );
		report.expect ( play::carving_open ( bench.game, one, what ) && what.cells.x == 20 && what.cells.y == 10 && what.cells.z == 10, "as many cells as it is large" );
		report.expect ( what.grid.head->solid == 2000 && sim::chunks_kind ( what.grid, 5, 5, 5 ) == 3, "full of wood, the kind nearest to its color" );
		report.close ( what.placed.position.x, 1.0, 0.0001, "and it stands where the model would" );

	}

	made = workshop::actions_command ( registry, at, "voxels_model path=\"art/crate.obj\" cell=0.1 scale=2 kind=steel" );
	report.expect ( made.fine && carving_cells ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) ) == 16000, "twice as large it has eight times the cells" );

	stock::text line = stock::writer ( ).add ( "voxels_model path=\"art/crate.obj\" cell=0.2 id=" ).add ( made.value ).take ( );
	workshop::action_result again = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( again.fine && again.value == made.value && carving_cells ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) ) == 250, "a volume is made again from the model with larger cells" );
	made = workshop::actions_command ( registry, at, "voxels_model path=\"art/crate.obj\" cell=0.1 kinds=\"art/crate.cells\"" );

	stock::list < uint8_t > written;
	sim::matter_kit kit;

	report.expect ( made.fine && os::file_load ( stock::path_join ( art, "crate.cells" ), written ) == os::file_error::NONE && sim::matter_parse ( reinterpret_cast < const char* > ( written.data ( ) ), written.count ( ), kit, why ), made.message.get ( ) );

	if ( report.expect ( kit.kinds.count ( ) == 2 && kit.kinds [ 1 ].name == "plank", "a kinds file that is not there is made from the model's materials" ) ) {

		models::model_part part;

		for ( int32_t i = 0; i < 3; i++ )
			part.color [ i ] = static_cast < float > ( image::srgb_to_linear ( ( kit.kinds [ 1 ].color >> ( 16 - i * 8 ) & 255u ) / 255.0 ) );

		report.same ( workshop::hollowing_nearest ( kit, part ), 1, "with its color" );
		report.close ( part.color [ 0 ], 0.35, 0.01, "as red as in the file" );

	}

	const char* wrong [ 5 ] = { "path=\"art/open.obj\"", "path=\"art/none.obj\"", "path=\"art/hero.png\"", "path=\"art/crate.obj\" kind=cheese", "path=\"art/crate.obj\" cell=0.005 scale=100" };

	for ( const char* one : wrong )
		report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "voxels_model " ).add ( one ).get ( ) ).fine, one );

	os::folder_remove_tree ( root );
	animation::shelf_root ( stock::text ( ) );
	animation::shelf_close ( );
	play::carving_close ( );

}

void tests::carving_lists_an_emptied_chunk ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity road = carving_block ( game, { 9.6, 0.8, 0.0 }, { 19.2f, 1.6f, 1.6f }, 0.1f, false );
	play::carving_volume what;
	play::carve_look look;
	stock::list < uint64_t > was;
	stock::list < uint64_t > now;
	stock::list < int32_t > slots;
	lathe::fill_3d told;

	auto changed = [ & ] ( ) {

		bodies_run ( bench.bodies, 2 );
		play::carving_open ( game, road, what );
		was = stock::move ( now );
		sim::skinning_marks ( what.grid, now );
		sim::skinning_changed ( was, now, slots );

	};

	changed ( );
	report.same ( slots.count ( ), 12, "a volume seen for the first time has all its 12 chunks new" );
	carving_ball ( game, road, { 8.8f, 0.8f, 0.0f }, 0.4f, 0.0f );
	changed ( );
	report.expect ( slots.count ( ) == 1 && slots [ 0 ] == 5 && sim::chunks_stored ( what.grid, 5 ), "a cut lists the chunk it is in, which is now a stored one" );
	carving_box ( game, road, { 8.8f, 0.8f, 0.0f }, { 0.8f, 1.0f, 1.0f } );
	changed ( );
	report.expect ( slots.count ( ) == 1 && slots [ 0 ] == 5 && what.grid.table [ 5 ] == 0, "emptied, it is listed at its place with nothing in it, though no chunk is stored any more" );
	told.into = world::cells_entity ( road );
	told.at = { 8.8f, 0.8f, 0.0f };
	told.half = { 0.8f, 1.0f, 1.0f };
	told.shape = lathe::CARVE_BOX;
	told.kind = 3;
	world::events_post ( game, game.types.fill_3d, &told, sizeof ( told ) );
	changed ( );
	report.expect ( slots.count ( ) == 1 && slots [ 0 ] == 5 && what.grid.table [ 5 ] == 3, "filled with one kind it is listed with that kind" );
	changed ( );
	report.same ( slots.count ( ), 0, "and nothing is listed when nothing changed" );
	report.expect ( play::carve_looks_find ( game, road, what, look ) && look.parts.count ( ) == 3, "it is drawn in three groups" );
	carving_box ( game, road, { 9.6f, 0.8f, 0.0f }, { 3.2f, 1.0f, 1.0f } );
	changed ( );
	report.same ( slots.count ( ), 4, "a cut through a whole group lists its four chunks" );
	report.expect ( play::carve_looks_find ( game, road, what, look ) && look.parts.count ( ) == 2 && look.parts [ 0 ].group.x == 0 && look.parts [ 1 ].group.x == 2, "and the emptied group is no longer drawn" );
	play::carve_looks_close ( );

}

void tests::carving_never_gives_a_stamp_twice ( check& report ) {

	carving_bench bench;
	world::world& game = bench.bodies.game;
	world::entity wall = carving_block ( game, { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f, false );
	const float places [ 4 ] = { -1.0f, 1.0f, -1.0f, 0.2f };
	uint64_t stamps [ 4 ] = { };
	uint64_t keys [ 4 ] = { };
	uint64_t cells [ 4 ] = { };
	world::snapshot before;

	carving_ball ( game, wall, { 0.0f, 2.5f, 0.0f }, 0.3f, 0.0f );
	bodies_run ( bench.bodies, 2 );
	world::snapshot_take ( game, before );

	for ( int32_t i = 0; i < 4; i++ ) {

		play::carving_volume what;
		play::carve_look look;

		world::snapshot_restore ( game, before );
		carving_ball ( game, wall, { places [ i ], 1.5f, 0.0f }, 0.3f, 0.0f );
		bodies_run ( bench.bodies, 2 );

		if ( !report.expect ( play::carving_open ( game, wall, what ) && play::carve_looks_find ( game, wall, what, look ) && look.parts.count ( ) == 1, "the wall is one group" ) )
			return;

		stamps [ i ] = what.grid.head->mark;
		cells [ i ] = sim::chunks_hash ( what.grid );
		keys [ i ] = look.parts [ 0 ].key;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		for ( int32_t k = 0; k < i; k++ ) {

			bool same = cells [ i ] == cells [ k ];

			report.expect ( same == ( i == 2 && k == 0 ), "only the same cut leaves the same cells" );
			report.expect ( ( stamps [ i ] == stamps [ k ] ) == same && ( keys [ i ] == keys [ k ] ) == same, "after a rewind another cut gets another stamp and another key, and the same cut the same ones" );

		}

	}

	play::carve_looks_close ( );

}

void tests::carving_packs_its_kinds_for_the_card ( check& report ) {

	const char* file = "lathe cells 1\nkind \"brick\"\ncolor \"#ff0000\"\nrough 0.5\nkind \"ember\"\ncolor \"#000000\"\nglow \"#00ff00\"\nbright 4\nmetal 1\n";
	sim::matter_kit kit;
	stock::list < play::carve_shade > shades;
	stock::text why;

	if ( !report.expect ( sim::matter_parse ( file, stock::length ( file ), kit, why ), why.get ( ) ) )
		return;

	play::carve_looks_shades ( kit, shades );
	report.same ( shades.count ( ), 256, "every kind has its place" );
	report.expect ( shades [ 1 ].color [ 0 ] == 1.0f && shades [ 1 ].color [ 1 ] == 0.0f && stock::half_to_float ( shades [ 1 ].rough ) == 0.5f && shades [ 1 ].glow [ 1 ] == 0, "a color and a roughness" );
	report.expect ( stock::half_to_float ( shades [ 2 ].glow [ 1 ] ) == 4.0f && shades [ 2 ].glow [ 0 ] == 0 && stock::half_to_float ( shades [ 2 ].metal ) == 1.0f, "a glow as strong as the file says" );

}

void tests::carving_tests ( suite& into ) {

	into.add ( "carving_holds_what_lies_on_it", carving_holds_what_lies_on_it );
	into.add ( "carving_opens_a_way_through", carving_opens_a_way_through );
	into.add ( "carving_drops_what_nothing_holds", carving_drops_what_nothing_holds );
	into.add ( "carving_splits_a_body", carving_splits_a_body );
	into.add ( "carving_loses_what_is_small", carving_loses_what_is_small );
	into.add ( "carving_by_shots", carving_by_shots );
	into.add ( "carving_fills", carving_fills );
	into.add ( "carving_clears_its_pieces", carving_clears_its_pieces );
	into.add ( "carving_tells_the_game", carving_tells_the_game );
	into.add ( "carving_gives_the_same_bits_however_it_runs", carving_gives_the_same_bits_however_it_runs );
	into.add ( "carving_is_made_by_actions", carving_is_made_by_actions );
	into.add ( "carving_draws_every_kind", carving_draws_every_kind );
	into.add ( "carving_is_made_from_a_model", carving_is_made_from_a_model );
	into.add ( "carving_lists_an_emptied_chunk", carving_lists_an_emptied_chunk );
	into.add ( "carving_never_gives_a_stamp_twice", carving_never_gives_a_stamp_twice );
	into.add ( "carving_packs_its_kinds_for_the_card", carving_packs_its_kinds_for_the_card );

}