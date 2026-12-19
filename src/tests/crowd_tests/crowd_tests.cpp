#include "tests/crowd_tests/crowd_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "graphics/meshes/meshes.h"
#include "graphics/skinning/skinning.h"
#include "models/gltf/gltf.h"
#include "world/store/store.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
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

void tests::crowd_poses_200_characters_within_budget ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, crowd_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	stock::list < uint8_t > file;
	models::model read;
	stock::text why;
	stock::list < world::entity > crowd;

	figure_humanoid ( file );
	models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), read, why );
	world::world_destroy ( stage.game, stage.hero );

	for ( int32_t i = 0; i < CROWD_CHARACTERS; i++ )
		crowd.push ( crowd_character ( stage, i ) );

	animator_ticks ( stage, 5 );

	stock::list < int64_t > times;
	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	int32_t skinned = 0;

	for ( int32_t tick = 0; tick < CROWD_TICKS; tick++ ) {

		int64_t began = os::clock_now ( );

		world::schedule_run_phase ( stage.plan, stage.game, world::phase::TICK, nullptr );

		for ( world::entity one : crowd ) {

			graphics::mesh_item drawn;

			play::characters_drawn ( stage.game, one, drawn );
			models::model_deltas ( read.nodes, drawn.pose, deltas );
			graphics::skinning_joints ( read.skins, read.nodes, deltas, joints );
			skinned += joints.count ( );

		}

		times.push ( os::clock_now ( ) - began );

	}

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

	double middle = static_cast < double > ( times [ times.count ( ) / 2 ] ) / 1.0e6;

#if defined ( LATHE_CHECKS )
	double budget = CROWD_CHECKED_BUDGET;
#else
	double budget = CROWD_BUDGET;
#endif

	stock::writer line;
	stock::writer note;

	line.add ( "200 characters of 60 joints, each blending a walk and a run with an additive aim layer and root motion, then skinned to 60 joint matrices, take under " ).fixed ( budget, 1 ).add ( " ms a tick; the median tick took " ).fixed ( middle, 2 ).add ( " ms" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( middle < budget && skinned == CROWD_CHARACTERS * CROWD_TICKS * FIGURE_JOINTS, line.get ( ) );
	animator_stage_close ( stage );

}

void tests::crowd_tests ( suite& into ) {

	into.add ( "crowd_poses_200_characters_within_budget", crowd_poses_200_characters_within_budget );

}