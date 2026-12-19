#include "tests/flatten_tests/flatten_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/flattening/flatten/flatten.h"
#include "play/session/session.h"
#include "workshop/actions/actions.h"
#include "workshop/views/space/space.h"
#include "code/reflect/model/model.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "world/lines/lines.h"
#include "sdk/lathe/lathe.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/trigonometry/trigonometry.h"

void tests::flatten_bench_start ( flatten_bench& bench ) {

	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };

	world::world_start ( bench.game );
	bench.plan = world::schedule ( );
	play::bodies_add ( bench.plan, &bench.game.types );
	play::flatten_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), step, 16 );

}

world::entity tests::flatten_block ( world::world& game, double x, double y, double z, float wide, float tall, float deep ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	const float size [ 3 ] = { wide, tall, deep };
	lathe::collider_3d collider;

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.scale ), size, 12 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_3d ), &collider, sizeof ( collider ) );

	return one;

}

world::entity tests::flatten_level ( world::world& game, float turn, float ease ) {

	world::entity one = world::world_create ( game );
	lathe::flatten_3d made;
	play::flat_view view = play::silhouettes_view ( turn );

	made.turn = turn;
	made.ease = ease;
	made.right = { view.right.x, view.right.y, view.right.z };
	made.toward = { view.toward.x, view.toward.y, view.toward.z };
	stock::bytes_copy ( world::world_add ( game, one, game.types.flatten_3d ), &made, sizeof ( made ) );

	return one;

}

world::entity tests::flatten_hero ( world::world& game, double x, double y, double z, float size ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	lathe::rigid_body_2d body;
	lathe::collider_2d collider;

	body.lock_rotation = true;
	body.can_sleep = false;
	collider.size = { size, size };
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.rigid_body_2d ), &body, sizeof ( body ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_2d ), &collider, sizeof ( collider ) );

	return one;

}

void tests::flatten_run ( flatten_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ )
		world::schedule_tick ( bench.plan, bench.game, nullptr );

}

void tests::flatten_ask ( world::world& game, world::entity level, int32_t steps ) {

	lathe::flatten_3d settings;

	play::flatten_read ( game, level, settings );
	settings.request += steps;
	play::flatten_write ( game, level, settings );

}

stock::vector3d tests::flatten_where ( const world::world& game, world::entity one ) {

	stock::vector3d at;
	const uint8_t* cell = world::world_read ( game, one, game.types.position );

	if ( cell )
		stock::bytes_copy ( &at, cell, 24 );

	return at;

}

float tests::flatten_area ( const play::flat_shapes& shapes ) {

	float area = 0.0f;

	for ( const play::flat_outline& one : shapes.outlines )
		area += stock::abs ( stock::polygon_area ( shapes.points.data ( ) + one.first, one.count ) );

	return area;

}

void tests::flatten_scene ( flatten_bench& bench, stock::list < world::entity >& heroes ) {

	world::world& game = bench.game;

	flatten_bench_start ( bench );
	flatten_level ( game, 0.0f, 0.25f );
	flatten_block ( game, 0.0, -0.5, 0.0, 30.0f, 1.0f, 30.0f );
	flatten_block ( game, 3.0, 1.25, -6.0, 2.0f, 0.5f, 2.0f );
	flatten_block ( game, -4.0, 2.25, 5.0, 3.0f, 0.5f, 1.0f );
	flatten_block ( game, 6.0, 3.25, 2.0, 1.0f, 0.5f, 4.0f );
	flatten_block ( game, -1.5, 0.5, -9.0, 1.0f, 1.0f, 1.0f );

	world::entity lift = flatten_block ( game, 8.0, 1.0, -3.0, 2.0f, 0.25f, 2.0f );
	lathe::rigid_body_3d moving;

	moving.kind = lathe::BODY_KINEMATIC;
	moving.velocity = { 0.0f, 0.4f, 0.0f };
	stock::bytes_copy ( world::world_add ( game, lift, game.types.rigid_body_3d ), &moving, sizeof ( moving ) );

	const double starts [ 3 ] [ 3 ] = { { 3.0, 5.0, 0.0 }, { -4.0, 6.0, 0.0 }, { 0.5, 3.0, 4.0 } };
	const float pushes [ 3 ] = { 1.5f, -2.0f, 0.75f };

	heroes.clear ( );

	for ( int32_t h = 0; h < 3; h++ ) {

		world::entity one = flatten_hero ( game, starts [ h ] [ 0 ], starts [ h ] [ 1 ], starts [ h ] [ 2 ], 0.5f );

		stock::bytes_copy ( world::world_write ( game, one, game.types.rigid_body_2d ) + 20, &pushes [ h ], 4 );
		heroes.push ( one );

	}

}

uint64_t tests::flatten_hash ( const world::world& game ) {

	uint64_t hash = 0;
	const int32_t kinds [ 4 ] = { game.types.position, game.types.rotation, game.types.rigid_body_2d, game.types.flatten_3d };

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) )
			continue;

		for ( int32_t kind : kinds ) {

			const world::type_record* record = world::types_at ( game.types, kind );
			const uint8_t* cell = world::world_read ( game, one, kind );

			if ( !record || !cell )
				continue;

			int32_t size = kind == game.types.flatten_3d ? FLATTEN_CONTACTS : record->size;

			hash = stock::hash_bytes ( cell, size, hash );

			if ( kind != game.types.flatten_3d )
				continue;

			world::store_handle handle;

			stock::bytes_copy ( &handle, cell + FLATTEN_CONTACTS, 8 );

			const uint8_t* bytes = world::store_bytes ( game.data, handle );

			if ( bytes )
				hash = stock::hash_bytes ( bytes, world::store_size ( game.data, handle ), hash );

		}

	}

	return hash;

}

void tests::flatten_type_matches_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::flatten_3d made;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.flatten_3d );

	if ( !report.expect ( record && record->size == static_cast < int32_t > ( sizeof ( made ) ), "flatten_3d is as big in the engine as in the SDK" ) )
		return;

	const int32_t offsets [ 14 ] = { __builtin_offsetof ( lathe::flatten_3d, turn ), __builtin_offsetof ( lathe::flatten_3d, step ), __builtin_offsetof ( lathe::flatten_3d, layers ), __builtin_offsetof ( lathe::flatten_3d, meshes ), __builtin_offsetof ( lathe::flatten_3d, height ), __builtin_offsetof ( lathe::flatten_3d, ease ), __builtin_offsetof ( lathe::flatten_3d, follow ), __builtin_offsetof ( lathe::flatten_3d, distance ), __builtin_offsetof ( lathe::flatten_3d, request ), __builtin_offsetof ( lathe::flatten_3d, turning ), __builtin_offsetof ( lathe::flatten_3d, from ), __builtin_offsetof ( lathe::flatten_3d, right ), __builtin_offsetof ( lathe::flatten_3d, toward ), __builtin_offsetof ( lathe::flatten_3d, contacts ) };
	bool placed = record->fields.count ( ) == 14;
	bool same = placed;

	for ( int32_t f = 0; placed && f < 14; f++ ) {

		const world::field_record& field = record->fields [ f ];

		placed = field.offset == offsets [ f ];
		same = same && ( field.kind == world::field_kind::ENTITY || field.kind == world::field_kind::BUFFER || stock::bytes_equal ( record->defaults.data ( ) + field.offset, reinterpret_cast < const uint8_t* > ( &made ) + field.offset, world::field_bytes ( game.types, field ) ) );

	}

	report.expect ( placed, "every field sits where the engine reads it" );
	report.expect ( same, "and starts with the SDK's defaults: a quarter turn, every layer, meshes counted, ten meters tall" );

	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::flatten_3d" ), stock::text ( ) );

	report.expect ( found >= 0 && mirror.types [ found ].builtin && mirror.types [ found ].fields.count ( ) == 14, "game code's generator knows it as a built-in component" );

}

void tests::flatten_projects_a_box_behind_another_as_one ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	play::flat_shapes sources;
	play::flat_shapes merged;

	flatten_bench_start ( bench );

	world::entity front = flatten_block ( game, 0.0, 0.5, 0.0, 1.0f, 1.0f, 1.0f );

	flatten_block ( game, 0.0, 0.5, -4.0, 1.0f, 1.0f, 1.0f );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );
	play::silhouettes_merge ( sources, merged );

	bool both = sources.outlines.count ( ) == 2;

	for ( int32_t i = 0; both && i < 2; i++ ) {

		const stock::polygon_box& box = sources.outlines [ i ].bounds;

		both = sources.outlines [ i ].box && box.low_x == -0.5f && box.high_x == 0.5f && box.low_y == 0.0f && box.high_y == 1.0f;

	}

	report.expect ( both, "a cube and a cube four meters behind it both project to the same square" );

	if ( report.expect ( merged.outlines.count ( ) == 1, "which merge into one shape" ) ) {

		const play::flat_outline& one = merged.outlines [ 0 ];

		report.expect ( one.box && one.bounds.low_x == -0.5f && one.bounds.high_y == 1.0f && one.owner == front && one.depth == 0.0, "the square, named after the cube that came first, at its depth" );

	}

	flatten_bench offset;

	flatten_bench_start ( offset );
	flatten_block ( offset.game, 0.0, 0.5, 0.0, 1.0f, 1.0f, 1.0f );
	flatten_block ( offset.game, 0.5, 1.0, -4.0, 1.0f, 1.0f, 1.0f );
	play::silhouettes_project ( offset.game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );
	play::silhouettes_merge ( sources, merged );
	report.expect ( merged.outlines.count ( ) == 3 && stock::abs ( flatten_area ( merged ) - 1.75f ) < 1.0e-5f, "a cube half hidden behind another merges into three boxes that cover exactly the outline both make, 1.75 square meters" );

	float top = -1.0f;

	for ( const play::flat_outline& one : merged.outlines )
		if ( one.bounds.low_x == 0.0f && one.bounds.high_x == 1.0f )
			top = one.bounds.high_y;

	report.expect ( top == 1.5f, "the boxes are cut from the top down, so the highest step is one box" );

}

void tests::flatten_closes_a_gap_with_a_solid_behind ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	play::flat_shapes sources;
	play::flat_shapes merged;

	flatten_bench_start ( bench );
	flatten_block ( game, 1.5, -0.25, 0.0, 3.0f, 0.5f, 1.0f );
	flatten_block ( game, 6.5, -0.25, 0.0, 3.0f, 0.5f, 1.0f );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );
	play::silhouettes_merge ( sources, merged );
	report.expect ( merged.outlines.count ( ) == 2, "two ledges with a gap between them stay two shapes" );

	flatten_block ( game, 4.0, -0.25, -6.0, 2.0f, 0.5f, 1.0f );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );
	play::silhouettes_merge ( sources, merged );

	bool one = merged.outlines.count ( ) == 1;

	report.expect ( one && merged.outlines [ 0 ].bounds.low_x == 0.0f && merged.outlines [ 0 ].bounds.high_x == 8.0f && merged.outlines [ 0 ].bounds.low_y == -0.5f && merged.outlines [ 0 ].bounds.high_y == 0.0f, "a block six meters behind the gap closes it: one floor eight meters long" );

	play::silhouettes_project ( game, play::silhouettes_view ( 90.0f ), 0xFFFFFFFFu, true, sources );
	play::silhouettes_merge ( sources, merged );

	bool front = false;
	bool behind = false;

	for ( const play::flat_outline& made : merged.outlines ) {

		front = front || ( made.bounds.low_x == -0.5f && made.bounds.high_x == 0.5f );
		behind = behind || ( made.bounds.low_x == 5.5f && made.bounds.high_x == 6.5f );

	}

	report.expect ( merged.outlines.count ( ) == 2 && front && behind, "a quarter turn later the two ledges line up as one and the block behind stands apart" );

}

void tests::flatten_projects_a_ramp ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	play::flat_shapes sources;
	stock::quaternion tilt = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 20.0f * stock::pi_float / 180.0f );

	flatten_bench_start ( bench );

	world::entity ramp = flatten_block ( game, 0.0, 0.0, 0.0, 8.0f, 0.5f, 2.0f );

	stock::bytes_copy ( world::world_add ( game, ramp, game.types.rotation ), &tilt, 16 );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );

	float top = 0.0f;
	bool sloped = sources.outlines.count ( ) == 1 && !sources.outlines [ 0 ].box && sources.outlines [ 0 ].count == 4;

	report.expect ( sloped, "a board tilted toward the view projects to a sloped four-sided outline" );
	report.expect ( sloped && play::silhouettes_top ( sources, sources.outlines [ 0 ], 0.0f, top ) && stock::abs ( top - 0.25f / stock::cos ( 20.0f * stock::pi_float / 180.0f ) ) < 1.0e-4f, "whose top at its middle is the board's top surface" );

	play::silhouettes_project ( game, play::silhouettes_view ( 90.0f ), 0xFFFFFFFFu, true, sources );

	float rise = 4.0f * stock::sin ( 20.0f * stock::pi_float / 180.0f ) + 0.25f * stock::cos ( 20.0f * stock::pi_float / 180.0f );

	report.expect ( sources.outlines.count ( ) == 1 && sources.outlines [ 0 ].box && stock::abs ( sources.outlines [ 0 ].bounds.high_y - rise ) < 1.0e-4f && sources.outlines [ 0 ].bounds.high_x == 1.0f, "seen from the side it is a box as tall as the slope rises" );

	world::entity level = flatten_level ( game, 0.0f, 0.0f );
	world::entity ball = world::world_create ( game );
	const double at [ 3 ] = { 1.0, 1.2, 0.0 };
	lathe::rigid_body_2d body;
	lathe::collider_2d round;

	round.shape = lathe::COLLIDER_2D_CIRCLE;
	round.radius = 0.2f;
	stock::bytes_copy ( world::world_add ( game, ball, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, ball, game.types.rigid_body_2d ), &body, sizeof ( body ) );
	stock::bytes_copy ( world::world_add ( game, ball, game.types.collider_2d ), &round, sizeof ( round ) );
	flatten_run ( bench, 90 );

	stock::vector3d rolled = flatten_where ( game, ball );
	float surface = 0.0f;

	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );
	play::silhouettes_top ( sources, sources.outlines [ 0 ], static_cast < float > ( rolled.x ), surface );
	report.expect ( level.valid ( ) && rolled.x < 0.0 && stock::abs ( rolled.y - 0.2 / stock::cos ( 20.0 * stock::pi_float / 180.0 ) - surface ) < 0.05, "a ball dropped on it rolls down the slope, resting on its surface" );

}

void tests::flatten_counts_layers_and_marked_meshes ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	play::flat_shapes sources;

	flatten_bench_start ( bench );

	world::entity crate = flatten_block ( game, 0.0, 0.5, 0.0, 1.0f, 1.0f, 1.0f );
	world::entity ghost = flatten_block ( game, 3.0, 0.5, 0.0, 1.0f, 1.0f, 1.0f );
	world::entity drum = world::world_create ( game );
	world::entity hero = flatten_hero ( game, -3.0, 2.0, 0.0, 0.5f );
	const double at [ 3 ] = { 6.0, 0.5, 2.0 };
	lathe::mesh_3d shown;
	uint32_t layer = 4;

	shown.shape = lathe::MESH_3D_CYLINDER;
	stock::bytes_copy ( world::world_add ( game, drum, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, drum, game.types.mesh_3d ), &shown, sizeof ( shown ) );
	stock::bytes_copy ( world::world_add ( game, hero, game.types.mesh_3d ), &shown, sizeof ( shown ) );
	stock::bytes_copy ( world::world_write ( game, ghost, game.types.collider_3d ) + 44, &layer, 4 );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu, true, sources );
	report.expect ( sources.outlines.count ( ) == 3, "colliders on every layer and a solid mesh count, but a 2D body's own mesh does not" );

	bool round = false;

	for ( const play::flat_outline& one : sources.outlines )
		round = round || ( one.owner == drum && one.box && one.bounds.low_x == 5.5f && one.bounds.high_x == 6.5f && one.bounds.low_y == 0.0f && one.bounds.high_y == 1.0f );

	report.expect ( round, "an upright cylinder seen from the side is a box as wide as it is round" );
	play::silhouettes_project ( game, play::silhouettes_view ( 0.0f ), 0xFFFFFFFFu & ~( 1u << 4 ), false, sources );
	report.expect ( sources.outlines.count ( ) == 1 && sources.outlines [ 0 ].owner == crate, "leaving out layer 4 and meshes leaves only the crate" );

}

void tests::flatten_body_lands_on_a_ledge_that_lines_up_from_one_side ( check& report ) {

	for ( int32_t side = 0; side < 2; side++ ) {

		flatten_bench bench;
		world::world& game = bench.game;

		flatten_bench_start ( bench );
		flatten_block ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );
		flatten_block ( game, 3.0, 1.75, -6.0, 2.0f, 0.5f, 2.0f );
		flatten_level ( game, side == 0 ? 0.0f : 90.0f, 0.0f );

		world::entity hero = flatten_hero ( game, 3.0, 4.0, 0.0, 0.5f );

		flatten_run ( bench, 90 );

		stock::vector3d landed = flatten_where ( game, hero );
		stock::writer line;

		if ( side == 0 ) {

			line.add ( "looking down -Z, a hero falling at z = 0 lands on a ledge six meters behind it, which lines up with it on screen: y " ).fixed ( landed.y, 3 ).add ( ", z " ).fixed ( landed.z, 3 );
			report.expect ( stock::abs ( landed.y - 2.25 ) < 0.03, line.get ( ) );
			report.expect ( landed.z == -6.0 && landed.x == 3.0, "and stands at the ledge's depth, its screen place unchanged" );
			report.expect ( !world::world_has ( game, hero, game.types.position_2d ), "the 2D world of lathe_physics leaves it alone" );

		} else {

			line.add ( "a quarter turn away the ledge is off to the side, so the hero falls to the floor: y " ).fixed ( landed.y, 3 );
			report.expect ( stock::abs ( landed.y - 0.25 ) < 0.03, line.get ( ) );

		}

	}

}

void tests::flatten_rebuilds_the_shapes_on_the_tick_it_turns ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;

	flatten_bench_start ( bench );
	flatten_block ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );
	flatten_block ( game, 3.0, 1.75, -6.0, 2.0f, 0.5f, 2.0f );

	world::entity level = flatten_level ( game, 0.0f, 0.3f );
	world::entity hero = flatten_hero ( game, 3.0, 4.0, 0.0, 0.5f );
	lathe::flatten_3d settings;

	flatten_run ( bench, 90 );
	flatten_ask ( game, level, 1 );
	flatten_run ( bench, 1 );
	play::flatten_read ( game, level, settings );
	report.expect ( settings.turn == 90.0f && settings.right.x == 0.0f && settings.right.z == -1.0f && settings.toward.x == 1.0f && settings.request == 0, "a requested turn is taken on the next tick, with exact axes for a quarter turn" );
	report.expect ( settings.turning == 0.3f && settings.from == 0.0f, "and the view starts its swing from where it was" );

	stock::vector3d held = flatten_where ( game, hero );

	flatten_run ( bench, 10 );
	report.expect ( flatten_where ( game, hero ).y == held.y, "bodies hold still while the view swings" );

	flatten_run ( bench, 60 );

	stock::vector3d after = flatten_where ( game, hero );
	stock::writer line;

	line.add ( "after the turn the ledge is rebuilt across the new view and the hero, which landed at its depth, still stands on it: y " ).fixed ( after.y, 3 ).add ( ", x " ).fixed ( after.x, 3 ).add ( ", z " ).fixed ( after.z, 3 );
	report.expect ( stock::abs ( after.y - 2.25 ) < 0.03 && after.z == -6.0, line.get ( ) );

	play::flat_shapes sources;
	play::flat_shapes merged;

	play::silhouettes_project ( game, play::silhouettes_view ( settings.turn ), settings.layers, settings.meshes, sources );
	play::silhouettes_merge ( sources, merged );

	bool ledge = false;

	for ( const play::flat_outline& one : merged.outlines )
		ledge = ledge || ( one.bounds.low_x == 5.0f && one.bounds.high_x == 7.0f && one.bounds.high_y == 2.0f );

	report.expect ( ledge, "the ledge spans 5 to 7 across the turned view, its depth range before" );

}

void tests::flatten_turn_keeps_the_screen_place ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;

	flatten_bench_start ( bench );
	flatten_block ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );
	flatten_block ( game, 1.0, 1.0, 4.0, 6.0f, 1.0f, 1.0f );

	world::entity level = flatten_level ( game, 0.0f, 0.25f );
	world::entity hero = flatten_hero ( game, -1.0, 6.0, 4.0, 0.5f );

	flatten_run ( bench, 3 );

	stock::vector3d before = flatten_where ( game, hero );

	flatten_ask ( game, level, -1 );
	flatten_run ( bench, 1 );

	stock::vector3d after = flatten_where ( game, hero );
	lathe::flatten_3d settings;
	stock::writer line;

	play::flatten_read ( game, level, settings );
	line.add ( "on the turn a body in the air moves only along the new view, onto the depth of the highest solid below it: from x " ).fixed ( before.x, 3 ).add ( " to " ).fixed ( after.x, 3 );
	report.expect ( settings.turn == 270.0f && after.y == before.y && after.z == before.z && after.x == 1.0, line.get ( ) );

	flatten_ask ( game, level, 1 );
	flatten_run ( bench, 1 );
	play::flatten_read ( game, level, settings );

	bool waits = settings.turn == 270.0f && settings.request == 1;

	flatten_run ( bench, 30 );
	play::flatten_read ( game, level, settings );
	report.expect ( waits && settings.turn == 0.0f && settings.request == 0, "a request made while the view swings waits for the swing to end" );

}

void tests::flatten_rays_see_the_flattened_world ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	lathe::hit found;

	flatten_bench_start ( bench );
	flatten_block ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );

	world::entity ledge = flatten_block ( game, 3.0, 1.75, -6.0, 2.0f, 0.5f, 2.0f );
	world::entity level = flatten_level ( game, 0.0f, 0.0f );
	world::entity hero = flatten_hero ( game, 3.0, 4.0, 0.0, 0.5f );
	const float from [ 2 ] = { 3.0f, 4.0f };
	const float down [ 2 ] = { 0.0f, -1.0f };
	world::entity seen;

	report.expect ( play::bodies_ray ( game, true, from, down, 10.0f, 0xFFFFFFFFu, hero, found ), "a 2D ray cast in a flattened world hits something" );
	stock::bytes_copy ( &seen, &found.what, 8 );
	report.expect ( seen == ledge && stock::abs ( found.point.y - 2.0f ) < 1.0e-4f && stock::abs ( found.distance - 2.0f ) < 1.0e-4f, "the ledge behind, at its top, passing the hero casting it" );

	flatten_ask ( game, level, 1 );
	flatten_run ( bench, 1 );

	const float across [ 2 ] = { 0.0f, 4.0f };

	report.expect ( play::bodies_ray ( game, true, across, down, 10.0f, 0xFFFFFFFFu, hero, found ) && stock::abs ( found.point.y ) < 1.0e-4f, "a quarter turn later the same ray reaches the floor" );

}

void tests::flatten_camera_draws_straight_on ( check& report ) {

	world::world game;
	play::drawing_eye eye;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	lathe::camera_3d lens;
	lathe::flatten_3d made;
	const double at [ 3 ] = { 0.0, 1.0, 50.0 };

	made.height = 8.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.flatten_3d ), &made, sizeof ( made ) );

	if ( !report.expect ( play::drawing_find_eye ( game, eye ) && eye.flat == 8.0f, "a camera with a flatten_3d draws an orthographic view eight meters tall" ) )
		return;

	float matrix [ 16 ] = { };
	stock::matrix4 both;

	play::drawing_eye_matrix ( eye, 16.0f / 9.0f, matrix );
	stock::bytes_copy ( &both, matrix, 64 );

	stock::vector3 near = stock::project_point ( both, { 2.0f, 3.0f, -10.0f } );
	stock::vector3 far = stock::project_point ( both, { 2.0f, 3.0f, -90.0f } );

	report.expect ( near.x == far.x && near.y == far.y && stock::abs ( near.y - 0.75f ) < 1.0e-6f, "so a ledge far behind lands on the same pixels as one in front" );

	lathe::flatten_3d plain;

	plain.height = 0.0f;
	stock::bytes_copy ( world::world_write ( game, camera, game.types.flatten_3d ), &plain, sizeof ( plain ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.flat == 0.0f, "a height of zero keeps the camera's own lens" );

}

void tests::flatten_outlines_show_in_the_scene_view ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	stock::list < stock::vector3d > lines;
	stock::list < graphics::mesh_line > drawn;
	const double eye [ 3 ] = { 0.0, 2.0, 20.0 };

	flatten_bench_start ( bench );
	flatten_block ( game, 1.5, -0.25, 0.0, 3.0f, 0.5f, 1.0f );
	flatten_block ( game, 6.5, -0.25, 0.0, 3.0f, 0.5f, 1.0f );

	world::entity level = flatten_level ( game, 0.0f, 0.0f );

	report.expect ( play::flatten_lines ( game, level, lines ) && lines.count ( ) == 16, "a selected flatten outlines its two ledges as eight edges" );
	report.expect ( !play::flatten_lines ( game, world::world_create ( game ), lines ), "and an entity without one outlines nothing" );
	workshop::views_space_collider ( game, level, eye, drawn );
	report.expect ( drawn.count ( ) == 8 && drawn [ 0 ].color [ 0 ] > drawn [ 0 ].color [ 2 ] && drawn [ 0 ].color [ 1 ] < drawn [ 0 ].color [ 0 ], "the scene view draws them in amber, apart from green colliders" );

}

void tests::flatten_action_turns_the_view_in_the_editor_and_in_play ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::play_state play;
	stock::list < code::module_entry > modules;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	report.expect ( !workshop::actions_command ( registry, at, "flatten_turn" ).fine, "with no flatten in the scene there is nothing to turn" );

	uint64_t camera = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, camera, "position.value", "0 2 50" );
	workshop::journal_add ( bench.doc, camera, "camera_3d" );
	workshop::journal_add ( bench.doc, camera, "flatten_3d" );

	int32_t steps = bench.doc.at;
	workshop::action_result turned = workshop::actions_command ( registry, at, "flatten_turn" );
	world::entity one = world::scenes_find ( bench.game, camera );
	lathe::flatten_3d settings;
	stock::quaternion yaw;

	play::flatten_read ( bench.game, one, settings );
	stock::bytes_copy ( &yaw, world::world_read ( bench.game, one, bench.game.types.rotation ), 16 );
	report.expect ( turned.fine && settings.turn == 90.0f && settings.toward.x == 1.0f && bench.doc.at == steps + 1, turned.fine ? "flatten_turn turns the view a quarter as one step" : turned.message.get ( ) );
	report.expect ( stock::abs ( yaw.y - 0.70710678f ) < 1.0e-5f && stock::abs ( yaw.w - 0.70710678f ) < 1.0e-5f, "and turns the camera with it" );
	report.expect ( workshop::actions_command ( registry, at, "flatten_turn by=-2" ).fine && workshop::actions_command ( registry, at, "edit_undo" ).fine, "turns go either way and undo" );
	play::flatten_read ( bench.game, one, settings );
	report.expect ( settings.turn == 90.0f, "undo brings the quarter turn back" );

	at.play = &play;
	at.modules = &modules;

	if ( !report.expect ( workshop::actions_command ( registry, at, "play_start paused=true" ).fine, "the scene plays" ) )
		return;

	workshop::action_result asked = workshop::actions_command ( registry, at, "flatten_turn" );
	world::entity played = world::scenes_find ( *play.in, camera );

	report.expect ( asked.fine && asked.value == "1", "while playing, flatten_turn asks for a turn" );
	report.expect ( workshop::actions_command ( registry, at, "play_step ticks=1" ).fine && play::flatten_read ( *play.in, played, settings ) && settings.turn == 180.0f && settings.turning > 0.0f, "which the game takes on its next tick" );
	play::flatten_read ( bench.game, one, settings );
	report.expect ( settings.turn == 90.0f, "and the scene itself is left as it was" );
	workshop::actions_command ( registry, at, "play_stop" );

}

void tests::flatten_ends_in_fixed_bits_after_turns ( check& report ) {

	flatten_bench first;
	flatten_bench second;
	stock::list < world::entity > heroes;
	stock::list < world::entity > others;
	world::snapshot mark;
	const int32_t when [ 4 ] = { 100, 220, 340, 460 };
	const int32_t which [ 4 ] = { 1, 1, -1, 2 };

	flatten_scene ( first, heroes );
	flatten_scene ( second, others );

	world::entity level = play::flatten_find ( first.game );
	world::entity also = play::flatten_find ( second.game );

	for ( int32_t tick = 0; tick < 600; tick++ ) {

		for ( int32_t t = 0; t < 4; t++ ) {

			if ( tick != when [ t ] )
				continue;

			flatten_ask ( first.game, level, which [ t ] );
			flatten_ask ( second.game, also, which [ t ] );

		}

		if ( tick == 300 )
			world::snapshot_take ( first.game, mark );

		flatten_run ( first, 1 );
		flatten_run ( second, 1 );

	}

	uint64_t hash = flatten_hash ( first.game );
	stock::writer line;
	lathe::flatten_3d settings;
	int32_t moved = 0;

	play::flatten_read ( first.game, level, settings );

	for ( world::entity one : heroes )
		if ( flatten_where ( first.game, one ).y < 4.0 )
			moved++;

	report.expect ( settings.turn == 270.0f && moved == 3, "the view ends three quarters round and every hero has come down onto something" );
	report.expect ( hash == flatten_hash ( second.game ), "two runs of a flattened scene with four turns end in the same bits" );
	line.add ( "600 ticks of three heroes, a lift and five blocks with four turns end in the bits this test fixes for every system and build, got 0x" ).hex ( hash, 16 );
	report.expect ( hash == FLATTEN_SCENE_HASH, line.get ( ) );

	if ( !report.expect ( world::snapshot_restore ( first.game, mark ), "the flattened world rewinds" ) )
		return;

	for ( int32_t tick = 300; tick < 600; tick++ ) {

		for ( int32_t t = 0; t < 4; t++ )
			if ( tick == when [ t ] )
				flatten_ask ( first.game, level, which [ t ] );

		flatten_run ( first, 1 );

	}

	report.expect ( flatten_hash ( first.game ) == hash, "and plays the same bits again from tick 300, contacts included" );

}

void tests::flatten_large_level_steps_within_budget ( check& report ) {

	flatten_bench bench;
	world::world& game = bench.game;
	stock::list < int64_t > times;

	flatten_bench_start ( bench );
	flatten_level ( game, 0.0f, 0.0f );

	for ( int32_t i = 0; i < 500; i++ ) {

		int32_t column = i % 50;
		int32_t row = i / 50;

		flatten_block ( game, column - 25.0, ( column * 7 + row * 3 ) % 5 + row * 0.5 - 4.0, ( i * 13 ) % 11 - 5.0, 1.0f, 1.0f, 1.0f );

	}

	for ( int32_t h = 0; h < 10; h++ )
		flatten_hero ( game, h * 5.0 - 22.0, 12.0, 0.0, 0.5f );

	for ( int32_t tick = 0; tick < 120; tick++ ) {

		if ( tick % 40 == 20 )
			flatten_ask ( game, play::flatten_find ( game ), 1 );

		int64_t began = os::clock_now ( );

		flatten_run ( bench, 1 );
		times.push ( os::clock_now ( ) - began );

	}

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

#if defined ( LATHE_CHECKS )
	double budget = 40.0;
#else
	double budget = 8.0;
#endif

	double middle = static_cast < double > ( times [ times.count ( ) / 2 ] ) / 1.0e6;
	stock::writer line;
	stock::writer note;

	line.add ( "a level of 500 blocks at scattered depths and 10 heroes, flattened, merged and stepped each tick with three turns, takes under " ).fixed ( budget, 0 ).add ( " ms a tick, the median tick took " ).fixed ( middle, 2 ).add ( " ms" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( middle < budget, line.get ( ) );

}

void tests::flatten_tests ( suite& into ) {

	into.add ( "flatten_type_matches_the_sdk", flatten_type_matches_the_sdk );
	into.add ( "flatten_projects_a_box_behind_another_as_one", flatten_projects_a_box_behind_another_as_one );
	into.add ( "flatten_closes_a_gap_with_a_solid_behind", flatten_closes_a_gap_with_a_solid_behind );
	into.add ( "flatten_projects_a_ramp", flatten_projects_a_ramp );
	into.add ( "flatten_counts_layers_and_marked_meshes", flatten_counts_layers_and_marked_meshes );
	into.add ( "flatten_body_lands_on_a_ledge_that_lines_up_from_one_side", flatten_body_lands_on_a_ledge_that_lines_up_from_one_side );
	into.add ( "flatten_rebuilds_the_shapes_on_the_tick_it_turns", flatten_rebuilds_the_shapes_on_the_tick_it_turns );
	into.add ( "flatten_turn_keeps_the_screen_place", flatten_turn_keeps_the_screen_place );
	into.add ( "flatten_rays_see_the_flattened_world", flatten_rays_see_the_flattened_world );
	into.add ( "flatten_camera_draws_straight_on", flatten_camera_draws_straight_on );
	into.add ( "flatten_outlines_show_in_the_scene_view", flatten_outlines_show_in_the_scene_view );
	into.add ( "flatten_action_turns_the_view_in_the_editor_and_in_play", flatten_action_turns_the_view_in_the_editor_and_in_play );
	into.add ( "flatten_ends_in_fixed_bits_after_turns", flatten_ends_in_fixed_bits_after_turns );
	into.add ( "flatten_large_level_steps_within_budget", flatten_large_level_steps_within_budget );

}