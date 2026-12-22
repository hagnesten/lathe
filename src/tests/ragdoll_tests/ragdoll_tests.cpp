#include "tests/ragdoll_tests/ragdoll_tests.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "play/ragdolling/ragdolling.h"
#include "play/hitting/hitting.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/hitboxes/hitboxes.h"
#include "world/store/store.h"
#include "world/events/events.h"
#include "world/snapshots/snapshots.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::ragdoll_ground ( animator_stage& stage ) {

	limbs_box ( stage.game, 0.0f, -0.5f, 0.0f, 20.0f, 1.0f, 20.0f );

}

uint64_t tests::ragdoll_hash ( animator_stage& stage ) {

	const uint8_t* doll = world::world_read ( stage.game, stage.hero, stage.game.types.ragdoll_3d );
	const uint8_t* skeleton = world::world_read ( stage.game, stage.hero, stage.game.types.skeleton_3d );
	world::store_handle state;
	world::store_handle pose;
	uint64_t hash = 14695981039346656037ull;
	stock::list < uint8_t > bytes;

	stock::bytes_copy ( &state, doll + 40, 8 );
	stock::bytes_copy ( &pose, skeleton, 8 );
	bytes.add ( world::store_bytes ( stage.game.data, state ), world::store_size ( stage.game.data, state ) );
	bytes.add ( world::store_bytes ( stage.game.data, pose ), world::store_size ( stage.game.data, pose ) );

	for ( uint8_t one : bytes ) {

		hash ^= one;
		hash *= 1099511628211ull;

	}

	return hash;

}

void tests::hit_boxes_follow_the_pose ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	stock::list < animation::hit_capsule > rest;
	stock::list < animation::hit_capsule > aimed;
	stock::list < animation::bone_capsule > bones;
	animation::pose posed;
	animation::hit_found hit;

	animation::hitboxes_bones ( *stage.model, bones );
	animation::skeletons_rest ( stage.model->bones, posed );
	animation::hitboxes_place ( *stage.model, bones, posed, stock::transform ( ), rest );
	report.expect ( bones.count ( ) == FIGURE_JOINTS - 1, "every joint the mesh leans on has a hit capsule, and the root, which holds no points, none" );

	bool struck = animation::hitboxes_ray ( rest, { 0.0f, 1.27f, 2.0f }, { 0.0f, 0.0f, -1.0f }, 10.0f, hit );
	stock::writer said;

	said.add ( "a ray from two units in front at chest height hits the chest's capsule on its front: joint " ).number ( hit.joint ).add ( " at " ).fixed ( hit.distance, 4 );
	report.expect ( struck && hit.joint == FIGURE_CHEST && hit.distance > 1.9f && hit.distance < 1.98f && hit.normal.z > 0.9f, said.get ( ) );
	report.expect ( !animation::hitboxes_ray ( rest, { 0.0f, 1.27f, 2.0f }, { 0.0f, 0.0f, 1.0f }, 10.0f, hit ), "and one going the other way hits nothing" );

	animator_ticks ( stage, 1 );
	play::hitting_boxes ( stage.game, stage.hero, aimed );

	int32_t arm = -1;

	for ( int32_t i = 0; i < aimed.count ( ); i++ )
		if ( aimed [ i ].joint == FIGURE_FOREARM_L )
			arm = i;

	report.expect ( arm >= 0 && aimed [ arm ].b.y > rest [ arm ].b.y + 0.05f, "posed by the aim clip, the left forearm's capsule rises with the raised arm" );

	const double place [ 3 ] = { 10.0, 0.0, 0.0 };
	world::snapshot then;

	world::snapshot_take ( stage.game, then );
	stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
	play::hitting_boxes ( stage.game, stage.hero, rest );
	report.expect ( arm >= 0 && stock::abs ( rest [ arm ].b.x - aimed [ arm ].b.x - 10.0f ) < 0.0001f, "and every capsule moves with its entity" );
	world::snapshot_restore ( stage.game, then );
	play::hitting_boxes ( stage.game, stage.hero, rest );
	report.expect ( arm >= 0 && stock::near ( rest [ arm ].b, aimed [ arm ].b, 0.0f ), "a world put back to an earlier tick gives that tick's capsules, for rewinding shots" );

	world::entity who;

	report.expect ( play::hitting_ray ( stage.game, { 0.0f, 1.27f, 2.0f }, { 0.0f, 0.0f, -1.0f }, 10.0f, who, hit ) && who == stage.hero && hit.joint == FIGURE_CHEST, "a ray cast through the scene names the character and the bone it hits" );
	animator_stage_close ( stage );

}

void tests::ragdoll_descriptions_write_and_read ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::ragdoll_plan made;
	animation::ragdoll_plan again;
	stock::text written;
	stock::text why;
	float total = 0.0f;
	bool parented = true;

	report.expect ( animation::ragdolls_plan_make ( *stage.model, 80.0f, made ), "a ragdoll is planned from the skeleton" );

	for ( const animation::ragdoll_part& part : made.parts ) {

		total += part.mass;
		parented = parented && ( part.parent >= 0 || part.joint == FIGURE_HIPS );

	}

	stock::writer said;

	said.add ( "one capsule body a bone at least 8 cm long, " ).number ( made.parts.count ( ) ).add ( " of them, weighing 80 kg in all, every one hung from the nearest body above it but the hips" );
	report.expect ( made.parts.count ( ) == 17 && stock::abs ( total - 80.0f ) < 0.01f && parented, said.get ( ) );
	animation::ragdolls_write ( made, *stage.model, written );
	report.expect ( animation::ragdolls_read ( written.get ( ), written.size ( ), *stage.model, again, why ) && again.parts.count ( ) == made.parts.count ( ) && again.parts [ 5 ].joint == made.parts [ 5 ].joint && stock::abs ( again.parts [ 5 ].mass - made.parts [ 5 ].mass ) < 0.001f, why.empty ( ) ? "written as a description file and read back it is the same ragdoll" : why.get ( ) );
	stock::text tail = stock::text ( "{ \"parts\": [ { \"joint\": \"Tail\" } ] }" );

	report.expect ( !animation::ragdolls_read ( tail.get ( ), tail.size ( ), *stage.model, again, why ) && why.find ( "joint" ) >= 0, "a part naming a joint the model does not have is refused" );
	animator_stage_close ( stage );

}

void tests::ragdoll_files_are_read_once_until_they_change ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	stock::text file = stock::path_join ( stage.root, "hero.ragdoll" );
	stock::text heavy = stock::text ( "{ \"mass\": 90, \"parts\": [ { \"joint\": \"Hips\", \"b\": [ 0, 0.2, 0 ] } ] }" );
	stock::text light = stock::text ( "{ \"mass\": 50, \"parts\": [ { \"joint\": \"Hips\", \"b\": [ 0, 0.2, 0 ] } ] }" );
	stock::text torn = stock::text ( "{ \"mass\": 50, \"parts\": [" );

	os::file_replace ( file, heavy.get ( ), heavy.size ( ) );

	const animation::shelf_ragdoll* kept = animation::shelf_ragdoll_find ( *stage.model, "hero.ragdoll" );

	report.expect ( kept && !kept->failed && kept->plan.mass == 90.0f, "a ragdoll file is read when a character first needs it" );
	os::file_replace ( file, light.get ( ), light.size ( ) );
	report.expect ( animation::shelf_ragdoll_find ( *stage.model, "hero.ragdoll" ) == kept, "asked for again it is the same plan, without reading the file" );
	report.expect ( animation::shelf_refresh ( "hero.ragdoll" ) && !animation::shelf_refresh ( "hero.ragdoll" ), "told the file changed, the shelf drops the plan it held, once" );
	kept = animation::shelf_ragdoll_find ( *stage.model, "hero.ragdoll" );
	report.expect ( kept && kept->plan.mass == 50.0f && !animation::shelf_refresh ( "hero.ragdoll" ), "and reads the new one, which stays while the file does" );
	os::file_replace ( file, torn.get ( ), torn.size ( ) );
	animation::shelf_refresh ( "hero.ragdoll" );
	kept = animation::shelf_ragdoll_find ( *stage.model, "hero.ragdoll" );
	report.expect ( kept && kept->failed && kept->problem == "the ragdoll cannot be read", "a file cut short is kept as failed with its reason" );
	animator_stage_close ( stage );

}

void tests::ragdolls_fall_and_rest_on_the_ground ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	ragdoll_ground ( stage );
	world::world_add ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 0 ] = 1;
	animator_ticks ( stage, 300 );

	animation::pose posed;
	stock::list < stock::transform > places;
	animation::pose rest;
	stock::list < stock::transform > rest_places;

	animator_pose ( stage, posed );
	animation::skeletons_places ( stage.model->bones, posed, places );
	animation::skeletons_rest ( stage.model->bones, rest );
	animation::skeletons_places ( stage.model->bones, rest, rest_places );

	float lowest = 10.0f;
	float stretched = 0.0f;
	const int32_t limbs [ 6 ] = { FIGURE_SHIN_L, FIGURE_FOOT_L, FIGURE_FOREARM_R, FIGURE_HAND_R, FIGURE_CHEST, FIGURE_HEAD };

	for ( int32_t joint : limbs ) {

		int32_t parent = stage.model->bones.joints [ joint ].parent;

		lowest = stock::min ( lowest, places [ joint ].position.y );
		stretched = stock::max ( stretched, stock::abs ( stock::length ( places [ joint ].position - places [ parent ].position ) - stock::length ( rest_places [ joint ].position - rest_places [ parent ].position ) ) );

	}

	stock::writer said;

	said.add ( "five seconds after it goes limp the ragdoll lies on the ground: hips at " ).fixed ( places [ FIGURE_HIPS ].position.y, 3 ).add ( ", lowest joint at " ).fixed ( lowest, 3 ).add ( ", bones stretched at most " ).fixed ( stretched * 1000.0f, 1 ).add ( " mm" );
	report.expect ( places [ FIGURE_HIPS ].position.y < 0.4f && lowest > -0.02f && stretched < 0.02f, said.get ( ) );
	report.expect ( world::world_read ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 1 ] == 1, "and says it is ragdolled" );
	animator_stage_close ( stage );

}

void tests::ragdolls_give_the_same_bits_after_600_ticks ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		animator_stage stage;

		if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

			animator_stage_close ( stage );

			return;

		}

		ragdoll_ground ( stage );
		animator_ticks ( stage, 20 );
		world::world_add ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 0 ] = 1;

		uint8_t record [ TYPES_HIT_3D_SIZE ] = { };
		const float point [ 3 ] = { 0.0f, 1.25f, 0.05f };
		const float push [ 3 ] = { 0.0f, 0.0f, -40.0f };

		stock::bytes_copy ( record, &stage.hero, 8 );
		stock::bytes_copy ( record + 8, point, 12 );
		stock::bytes_copy ( record + 20, push, 12 );
		animator_ticks ( stage, 1 );
		world::events_post ( stage.game, stage.game.types.hit_3d, record, TYPES_HIT_3D_SIZE );
		animator_ticks ( stage, 599 );
		hashes [ round ] = ragdoll_hash ( stage );
		animator_stage_close ( stage );

	}

	stock::writer said;

	said.add ( "a walking character shot in the chest and ragdolled for 600 ticks ends in the same bits each run: " ).hex ( hashes [ 0 ], 16 );
	report.expect ( hashes [ 0 ] == hashes [ 1 ], said.get ( ) );
	said.clear ( );
	said.add ( "and on every system and build, " ).hex ( hashes [ 0 ], 16 );
	report.expect ( hashes [ 0 ] == RAGDOLL_TEST_HASH, said.get ( ) );

}

void tests::ragdolls_blend_back_to_animation ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose limp;
	animation::pose halfway;
	animation::pose back;
	animation::pose wanted;

	ragdoll_ground ( stage );
	world::world_add ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 0 ] = 1;
	animator_ticks ( stage, 60 );
	animator_pose ( stage, limp );
	world::world_write ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 0 ] = 0;
	animator_ticks ( stage, 15 );
	animator_pose ( stage, halfway );
	animator_ticks ( stage, 20 );
	animator_pose ( stage, back );
	animator_expected ( *stage.model, "Aim", 0.0f, wanted );

	float early = animator_turn_gap ( halfway.locals [ FIGURE_SPINE ].rotation, wanted.locals [ FIGURE_SPINE ].rotation );
	float limp_gap = animator_turn_gap ( limp.locals [ FIGURE_SPINE ].rotation, wanted.locals [ FIGURE_SPINE ].rotation );
	stock::writer said;

	said.add ( "switched off, the ragdoll blends back to the clip over half a second: the spine " ).fixed ( limp_gap, 3 ).add ( " radians off the clip when limp, " ).fixed ( early, 3 ).add ( " a quarter second later, " ).fixed ( animator_turn_gap ( back.locals [ FIGURE_SPINE ].rotation, wanted.locals [ FIGURE_SPINE ].rotation ), 5 ).add ( " once done" );
	report.expect ( limp_gap > 0.05f && early < limp_gap && early > 0.0f && animator_turn_gap ( back.locals [ FIGURE_SPINE ].rotation, wanted.locals [ FIGURE_SPINE ].rotation ) < 0.0001f, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::hit_reactions_push_bones_and_settle ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	uint8_t record [ TYPES_HIT_3D_SIZE ] = { };
	const float point [ 3 ] = { 0.0f, 1.3f, 0.06f };
	const float push [ 3 ] = { 0.0f, 0.0f, -4.0f };
	animation::pose hit;
	animation::pose settled;
	animation::pose wanted;

	world::world_add ( stage.game, stage.hero, stage.game.types.ragdoll_3d );
	animator_ticks ( stage, 2 );
	stock::bytes_copy ( record, &stage.hero, 8 );
	stock::bytes_copy ( record + 8, point, 12 );
	stock::bytes_copy ( record + 20, push, 12 );
	world::events_post ( stage.game, stage.game.types.hit_3d, record, TYPES_HIT_3D_SIZE );
	animator_ticks ( stage, 4 );
	animator_pose ( stage, hit );
	animator_expected ( *stage.model, "Aim", 0.0f, wanted );

	stock::vector3 chest = limbs_place ( stage.model->bones, hit, FIGURE_HEAD );
	stock::vector3 calm = limbs_place ( stage.model->bones, wanted, FIGURE_HEAD );
	float pushed = calm.z - chest.z;
	world::store_handle reacting;

	stock::bytes_copy ( &reacting, world::world_read ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) + 56, 8 );

	int32_t moving = world::store_size ( stage.game.data, reacting ) / RAGDOLLS_REACTION_BYTES;

	animator_ticks ( stage, 120 );
	animator_pose ( stage, settled );

	float left = animator_turn_gap ( settled.locals [ FIGURE_CHEST ].rotation, wanted.locals [ FIGURE_CHEST ].rotation );
	stock::writer said;

	said.add ( "a shot from the front at the chest throws the head back " ).fixed ( pushed * 100.0f, 2 ).add ( " cm within a few ticks, turning " ).number ( moving ).add ( " joints, and two seconds later the chest is " ).fixed ( left, 5 ).add ( " radians off the clip" );
	report.expect ( pushed > 0.01f && left < 0.001f, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::ragdoll_tests ( suite& into ) {

	into.add ( "hit_boxes_follow_the_pose", hit_boxes_follow_the_pose );
	into.add ( "ragdoll_descriptions_write_and_read", ragdoll_descriptions_write_and_read );
	into.add ( "ragdoll_files_are_read_once_until_they_change", ragdoll_files_are_read_once_until_they_change );
	into.add ( "ragdolls_fall_and_rest_on_the_ground", ragdolls_fall_and_rest_on_the_ground );
	into.add ( "ragdolls_give_the_same_bits_after_600_ticks", ragdolls_give_the_same_bits_after_600_ticks );
	into.add ( "ragdolls_blend_back_to_animation", ragdolls_blend_back_to_animation );
	into.add ( "hit_reactions_push_bones_and_settle", hit_reactions_push_bones_and_settle );

}