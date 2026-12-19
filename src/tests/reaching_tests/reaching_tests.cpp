#include "tests/reaching_tests/reaching_tests.h"
#include "tests/skeleton_tests/skeleton_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/reaching/reaching.h"
#include "play/animating/animating.h"
#include "workshop/naming/naming.h"
#include "fonts/builtin/pixel/pixel.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::reaching_target ( world::world& game, double x, double y ) {

	world::entity one = world::world_create ( game );
	double at [ 3 ] = { x, y, 0.0 };

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );

	return one;

}

void tests::reaching_aim ( world::world& game, world::entity bone, world::entity target, uint32_t kind, uint32_t chain, float weight, bool flip ) {

	uint8_t* cell = world::world_has ( game, bone, game.types.ik_2d ) ? world::world_write ( game, bone, game.types.ik_2d ) : world::world_add ( game, bone, game.types.ik_2d );

	stock::bytes_copy ( cell, &target, 8 );
	stock::bytes_copy ( cell + 8, &kind, 4 );
	stock::bytes_copy ( cell + 12, &chain, 4 );
	stock::bytes_copy ( cell + 20, &weight, 4 );
	cell [ 28 ] = flip ? 1 : 0;

}

void tests::reaching_two_bone_lands_on_reachable_targets ( check& report ) {

	world::world game;
	double x = 0.0;
	double y = 0.0;
	float upper_angle = 0.0f;

	world::world_start ( game );

	world::entity upper = skeleton_bone ( game, world::entity ( ), 0.0, 0.0, 0.0f, 1.0f );
	world::entity lower = skeleton_bone ( game, upper, 1.0, 0.0, 0.0f, 1.0f );
	world::entity target = reaching_target ( game, 1.0, 1.0 );

	reaching_aim ( game, lower, target, TYPES_IK_TWO_BONE, 2, 1.0f, false );
	report.expect ( animation::reaching_solve_all ( game ) == 1, "one goal is solved" );
	animation::bones_tip ( game, lower, x, y );
	animation::channels_get ( game, upper, CHANNELS_ANGLE, upper_angle );
	report.expect ( stock::abs ( x - 1.0 ) < 1.0e-5 && stock::abs ( y - 1.0 ) < 1.0e-5 && stock::abs ( upper_angle - 1.5707964f ) < 1.0e-5f, "a target the limb can reach is reached exactly, the elbow bent to the left of the line to it" );

	reaching_aim ( game, lower, target, TYPES_IK_TWO_BONE, 2, 1.0f, true );
	animation::reaching_solve_all ( game );
	animation::bones_tip ( game, lower, x, y );
	animation::channels_get ( game, upper, CHANNELS_ANGLE, upper_angle );
	report.expect ( stock::abs ( x - 1.0 ) < 1.0e-5 && stock::abs ( y - 1.0 ) < 1.0e-5 && stock::abs ( upper_angle ) < 1.0e-5f, "flip bends it the other way to the same place" );

	animation::channels_set ( game, target, CHANNELS_X, 5.0f );
	animation::channels_set ( game, target, CHANNELS_Y, 0.0f );
	animation::reaching_solve_all ( game );
	animation::bones_tip ( game, lower, x, y );
	report.expect ( stock::abs ( x - 2.0 ) < 1.0e-4 && stock::abs ( y ) < 1.0e-3, "a target out of reach gets the limb straight toward it" );

	animation::channels_set ( game, upper, CHANNELS_ANGLE, 0.0f );
	animation::channels_set ( game, lower, CHANNELS_ANGLE, 0.0f );
	animation::channels_set ( game, target, CHANNELS_X, 0.0f );
	animation::channels_set ( game, target, CHANNELS_Y, 2.0f );
	reaching_aim ( game, lower, target, TYPES_IK_TWO_BONE, 2, 0.5f, false );
	animation::reaching_solve_all ( game );
	animation::channels_get ( game, upper, CHANNELS_ANGLE, upper_angle );
	report.expect ( stock::abs ( upper_angle - 0.7853982f ) < 1.0e-4f, "with weight one half the bones turn half way to the solution" );

	world::entity loose = skeleton_bone ( game, world::entity ( ), 10.0, 0.0, 0.0f, 2.0f );

	reaching_aim ( game, loose, target, TYPES_IK_TWO_BONE, 2, 1.0f, false );
	animation::reaching_solve_all ( game );
	animation::bones_tip ( game, loose, x, y );
	double span = stock::sqrt ( 104.0 );

	report.expect ( stock::abs ( x - ( 10.0 - 20.0 / span ) ) < 1.0e-4 && stock::abs ( y - 4.0 / span ) < 1.0e-4, "a bone with no parent just points at its target" );

	world::world_destroy ( game, target );
	report.expect ( animation::reaching_solve_all ( game ) == 0, "a goal whose target is gone is passed over" );

}

void tests::reaching_ccd_turns_a_chain_to_its_target ( check& report ) {

	world::world game;
	world::entity bones [ 4 ];
	double x = 0.0;
	double y = 0.0;

	world::world_start ( game );

	for ( int32_t i = 0; i < 4; i++ )
		bones [ i ] = skeleton_bone ( game, i == 0 ? world::entity ( ) : bones [ i - 1 ], i == 0 ? 0.0 : 1.0, 0.0, 0.0f, 1.0f );

	world::entity target = reaching_target ( game, 1.5, 2.0 );
	world::entity chain [ REACHING_CHAIN_MOST ];

	report.expect ( animation::reaching_chain ( game, bones [ 3 ], 3, chain ) == 3 && chain [ 0 ] == bones [ 3 ] && chain [ 2 ] == bones [ 1 ] && animation::reaching_chain ( game, bones [ 3 ], 9, chain ) == 4, "a chain runs from the reaching bone up its parents, as long as asked or as there are bones" );

	reaching_aim ( game, bones [ 3 ], target, TYPES_IK_CCD, 4, 1.0f, false );
	animation::reaching_solve_all ( game );
	animation::bones_tip ( game, bones [ 3 ], x, y );

	stock::writer said;

	said.add ( "ten rounds of CCD bring a four-bone chain's tip onto a target it can reach: " ).real ( x ).letter ( ' ' ).real ( y );
	report.expect ( stock::abs ( x - 1.5 ) < 0.01 && stock::abs ( y - 2.0 ) < 0.01, said.get ( ) );

	float root_angle = 0.0f;

	animation::channels_get ( game, bones [ 0 ], CHANNELS_ANGLE, root_angle );
	reaching_aim ( game, bones [ 3 ], target, TYPES_IK_CCD, 2, 1.0f, false );
	animation::channels_set ( game, target, CHANNELS_X, 3.0f );
	animation::channels_set ( game, target, CHANNELS_Y, -1.0f );
	animation::reaching_solve_all ( game );

	float after = 0.0f;

	animation::channels_get ( game, bones [ 0 ], CHANNELS_ANGLE, after );
	report.expect ( after == root_angle, "only the bones in the chain turn" );

}

void tests::reaching_solves_in_order_on_the_tick ( check& report ) {

	world::world game;
	world::schedule plan;
	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };
	stock::list < animation::reach_goal > goals;

	world::world_start ( game );
	play::animating_add ( plan );
	world::schedule_build ( plan );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), step, 16 );

	world::entity upper = skeleton_bone ( game, world::entity ( ), 0.0, 0.0, 0.0f, 1.0f );
	world::entity lower = skeleton_bone ( game, upper, 1.0, 0.0, 0.0f, 1.0f );
	world::entity hand = skeleton_bone ( game, lower, 1.0, 0.0, 0.0f, 0.5f );
	world::entity reach = reaching_target ( game, 1.2, 0.8 );
	world::entity point = reaching_target ( game, 3.0, 3.0 );
	int32_t late = 5;

	reaching_aim ( game, lower, reach, TYPES_IK_TWO_BONE, 2, 1.0f, false );
	reaching_aim ( game, hand, point, TYPES_IK_CCD, 1, 1.0f, false );
	stock::bytes_copy ( world::world_write ( game, lower, game.types.ik_2d ) + 24, &late, 4 );
	animation::reaching_gather ( game, goals );
	report.expect ( goals.count ( ) == 2 && goals [ 0 ].effector == hand && goals [ 1 ].effector == lower, "goals are solved by their order, so the arm placed later by its higher order goes last" );

	uint64_t hash = 0;

	for ( int32_t tick = 0; tick < REACHING_TESTS_TICKS; tick++ ) {

		float sweep = 0.05f * static_cast < float > ( tick );
		double tips [ 4 ] = { };

		animation::channels_set ( game, reach, CHANNELS_X, 1.0f + 0.5f * stock::cos ( sweep ) );
		animation::channels_set ( game, reach, CHANNELS_Y, 0.5f + 0.5f * stock::sin ( sweep ) );
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );
		animation::bones_tip ( game, lower, tips [ 0 ], tips [ 1 ] );
		animation::bones_tip ( game, hand, tips [ 2 ], tips [ 3 ] );
		hash = stock::hash_bytes ( tips, 32, hash );

	}

	double x = 0.0;
	double y = 0.0;
	world::placed_transform aimed = world::transforms_world ( game, reach );

	animation::bones_tip ( game, lower, x, y );
	report.expect ( stock::abs ( x - aimed.position.x ) < 1.0e-4 && stock::abs ( y - aimed.position.y ) < 1.0e-4, "the engine's tick solves the limb onto its moving target" );

	stock::writer said;

	said.add ( "90 ticks of a moving target give the same bits on every system and build: " ).hex ( hash, 16 );
	report.expect ( hash == REACHING_TESTS_HASH, said.get ( ) );

}

void tests::reaching_action_makes_a_target_and_the_editor_follows_it ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t holder = workshop::journal_create ( bench.doc );
	workshop::action_result upper = workshop::actions_command ( registry, at, stock::writer ( ).add ( "bone_create name=Upper length=1 parent=@" ).natural ( holder ).get ( ) );
	workshop::action_result lower = workshop::actions_command ( registry, at, stock::writer ( ).add ( "bone_create name=Lower x=1 length=1 parent=" ).add ( upper.value ).get ( ) );
	stock::text before = journal_text ( bench );
	int32_t steps = bench.doc.at;
	workshop::action_result made_ik = workshop::actions_command ( registry, at, stock::writer ( ).add ( "ik_create id=" ).add ( lower.value ).get ( ) );
	world::entity target = world::scenes_find ( bench.game, workshop::actions_id ( made_ik.value.get ( ) ) );
	animation::reach_goal goal;

	report.expect ( made_ik.fine && bench.doc.at == steps + 1 && target.valid ( ) && workshop::naming_title ( bench.game, target ) == "Lower target" && world::scene_key ( bench.game, world::hierarchy_parent ( bench.game, target ) ) == holder, made_ik.message.get ( ) );
	report.expect ( animation::reaching_read ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( lower.value.get ( ) ) ), goal ) && goal.target == target && goal.kind == TYPES_IK_TWO_BONE, "the lower bone reaches for a target made beside the chain" );

	world::placed_transform placed = world::transforms_world ( bench.game, target );

	report.expect ( stock::abs ( placed.position.x - 2.0 ) < 1.0e-6 && stock::abs ( placed.position.y ) < 1.0e-6, "at the bone's tip, so nothing moves yet" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "ik_create id=@" ).natural ( holder ).get ( ) ).fine, "an entity that is not a bone is refused" );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_act ( made, stock::writer ( ).add ( "field_set id=" ).add ( made_ik.value ).add ( " field=position.value values=\"1 1 0\"" ).get ( ) );
	shell_frame_at ( made, nullptr, false );

	double x = 0.0;
	double y = 0.0;

	animation::bones_tip ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( lower.value.get ( ) ) ), x, y );
	report.expect ( stock::abs ( x - 1.0 ) < 1.0e-5 && stock::abs ( y - 1.0 ) < 1.0e-5, "the editor solves the chain as its target moves, without playing" );

	workshop::shell_act ( made, "edit_undo" );
	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( !world::entities_alive ( bench.game.entities, target ) && !world::world_has ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( lower.value.get ( ) ) ), bench.game.types.ik_2d ) && bench.doc.at == steps, "undo takes the solver and its target away in one step" );
	report.expect ( !before.empty ( ), "the scene was there before" );

}

void tests::reaching_tests ( suite& into ) {

	into.add ( "reaching_two_bone_lands_on_reachable_targets", reaching_two_bone_lands_on_reachable_targets );
	into.add ( "reaching_ccd_turns_a_chain_to_its_target", reaching_ccd_turns_a_chain_to_its_target );
	into.add ( "reaching_solves_in_order_on_the_tick", reaching_solves_in_order_on_the_tick );
	into.add ( "reaching_action_makes_a_target_and_the_editor_follows_it", reaching_action_makes_a_target_and_the_editor_follows_it );

}