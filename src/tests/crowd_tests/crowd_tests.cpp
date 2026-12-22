#include "tests/crowd_tests/crowd_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "graphics/meshes/meshes.h"
#include "graphics/skinning/skinning.h"
#include "models/gltf/gltf.h"
#include "world/store/store.h"
#include "jobs/pool/pool.h"
#include "jobs/loops/loops.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::crowd_machine =
	"{ \"parameters\": [ { \"name\": \"speed\", \"value\": 2.7 }, { \"name\": \"aim\", \"value\": 1 } ], \"root\": \"Hips\", "
	"\"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Move\", \"x\": \"speed\", \"points\": [ { \"clip\": \"Walk\", \"x\": 1.4 }, { \"clip\": \"Run\", \"x\": 4 } ] } ] }, "
	"{ \"name\": \"Upper\", \"mask\": [ \"Spine\" ], \"additive\": true, \"weight_parameter\": \"aim\", \"states\": [ { \"name\": \"Aim\", \"clip\": \"Aim\" } ] } ] }";

world::entity tests::crowd_character ( animator_stage& stage, int32_t index ) {

	world::entity one = world::world_create ( stage.game );
	const double place [ 3 ] = { static_cast < double > ( index % 20 ) * 2.0, 0.0, static_cast < double > ( index / 20 ) * 2.0 };
	world::store_handle model;
	world::store_handle machine;
	const float speed = 1.0f;
	const float start = static_cast < float > ( index ) * 0.013f;

	stock::bytes_copy ( world::world_add ( stage.game, one, stage.game.types.position ), place, 24 );
	world::world_add ( stage.game, one, stage.game.types.rotation );
	world::store_text_set ( stage.game.data, model, "hero.glb" );
	stock::bytes_copy ( world::world_add ( stage.game, one, stage.game.types.model_3d ), &model, 8 );
	world::world_add ( stage.game, one, stage.game.types.skeleton_3d );

	uint8_t* animator = world::world_add ( stage.game, one, stage.game.types.animator_3d );

	world::store_text_set ( stage.game.data, machine, "hero.machine" );
	stock::bytes_copy ( animator, &machine, 8 );
	stock::bytes_copy ( animator + 24, &start, 4 );
	stock::bytes_copy ( animator + 28, &speed, 4 );
	animator [ 44 ] = 1;
	animator [ 45 ] = 1;
	animator [ 46 ] = 1;

	return one;

}

void tests::crowd_joints ( const animator_stage& stage, const models::model& read, world::entity one, stock::list < stock::matrix4 >& out ) {

	stock::list < stock::matrix4 > deltas;
	graphics::mesh_item drawn;

	play::characters_drawn ( stage.game, one, drawn );
	models::model_deltas ( read.nodes, drawn.pose, deltas );
	graphics::skinning_joints ( read.skins, read.nodes, deltas, out );

}

bool tests::crowd_run ( check& report, int32_t characters, int32_t workers, crowd_timing& out ) {

	animator_stage stage;
	jobs::pool crew;

	if ( !animator_stage_open ( report, stage, crowd_machine, nullptr ) || !report.expect ( crew.start ( workers ), "the workers start" ) ) {

		crew.stop ( );
		animator_stage_close ( stage );

		return false;

	}

	stock::list < uint8_t > file;
	models::model read;
	stock::text why;
	stock::list < world::entity > crowd;
	stock::list < stock::list < stock::matrix4 > > joints;
	stock::list < int64_t > times;
	stock::list < int64_t > joint_times;

#if defined ( LATHE_CHECKS )
	int32_t ticks = CROWD_CHECKED_TICKS;
#else
	int32_t ticks = CROWD_TICKS;
#endif

	figure_humanoid ( file, true );
	os::file_replace ( stock::path_join ( stage.root, "hero.glb" ), file.data ( ), file.count ( ) );
	animation::shelf_forget ( "hero.glb" );
	models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, why );
	world::world_destroy ( stage.game, stage.hero );
	joints.resize ( characters );

	for ( int32_t i = 0; i < characters; i++ )
		crowd.push ( crowd_character ( stage, i ) );

	animator_ticks ( stage, 5 );

	for ( int32_t tick = 0; tick < ticks; tick++ ) {

		int64_t began = os::clock_now ( );

		world::schedule_run_phase ( stage.plan, stage.game, world::phase::TICK, nullptr );

		int64_t posed = os::clock_now ( );

		jobs::parallel_for ( crew, characters, CROWD_GRAIN, [ & ] ( const jobs::piece& part ) {

			for ( int64_t i = part.begin; i < part.end; i++ )
				crowd_joints ( stage, read, crowd [ static_cast < int32_t > ( i ) ], joints [ static_cast < int32_t > ( i ) ] );

		} );

		int64_t ended = os::clock_now ( );

		times.push ( ended - began );
		joint_times.push ( ended - posed );

	}

	auto sooner = [ ] ( int64_t a, int64_t b ) {

		return a < b;

	};

	stock::sort_stable ( times, sooner );
	stock::sort_stable ( joint_times, sooner );

	int32_t slow = stock::max ( ticks / 100, 1 );
	int64_t slowest = 0;

	for ( int32_t i = ticks - slow; i < ticks; i++ )
		slowest += times [ i ];

	out.median = static_cast < double > ( times [ ticks / 2 ] ) / 1.0e6;
	out.slowest = static_cast < double > ( slowest ) / slow / 1.0e6;
	out.joints = static_cast < double > ( joint_times [ ticks / 2 ] ) / 1.0e6;
	out.hash = 14695981039346656037ull;
	out.whole = true;

	for ( int32_t i = 0; i < characters; i++ ) {

		stage.hero = crowd [ i ];
		out.hash = ( out.hash ^ animator_hash ( stage ) ) * 1099511628211ull;
		out.whole = out.whole && joints [ i ].count ( ) == FIGURE_JOINTS;

	}

	crew.stop ( );
	animator_stage_close ( stage );

	return true;

}

void tests::crowd_poses_characters_within_budget ( check& report ) {

#if defined ( LATHE_CHECKS )
	const double budgets [ 2 ] = { CROWD_CHECKED_BUDGET, CROWD_LARGE_CHECKED_BUDGET };
#else
	const double budgets [ 2 ] = { CROWD_BUDGET, CROWD_LARGE_BUDGET };
#endif
	const int32_t sizes [ 2 ] = { CROWD_CHARACTERS, CROWD_LARGE };

	for ( int32_t s = 0; s < 2; s++ ) {

		crowd_timing alone;
		crowd_timing shared;

		if ( !crowd_run ( report, sizes [ s ], 1, alone ) || !crowd_run ( report, sizes [ s ], 0, shared ) )
			return;

		stock::writer line;
		stock::writer note;

		line.number ( sizes [ s ] ).add ( " characters of 60 joints, all of them turning at 30 keys a second, each blending a walk and a run with an additive aim layer and root motion, then skinned to 60 joint matrices, take under " ).fixed ( budgets [ s ], 1 ).add ( " ms a tick on one core: median " ).fixed ( alone.median, 2 ).add ( " ms, slowest 1% " ).fixed ( alone.slowest, 2 ).add ( " ms, " ).fixed ( alone.joints, 2 ).add ( " ms of the median for the joint matrices; on " ).number ( jobs::pool_default_size ( ) ).add ( " workers " ).fixed ( shared.median, 2 ).add ( " ms, " ).fixed ( shared.slowest, 2 ).add ( " ms and " ).fixed ( shared.joints, 2 ).add ( " ms" );
		note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
		os::console_write ( note.get ( ), note.size ( ) );
		report.expect ( alone.median < budgets [ s ] && alone.whole && shared.whole, line.get ( ) );
		report.expect ( alone.hash == shared.hash, "and every character has the same pose, state and place bits on one worker as on all of them" );

	}

}

void tests::crowd_tests ( suite& into ) {

	into.add ( "crowd_poses_characters_within_budget", crowd_poses_characters_within_budget );

}