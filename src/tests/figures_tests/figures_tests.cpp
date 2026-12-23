#include "tests/figures_tests/figures_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/animator_tests/animator_tests.h"
#include "workshop/figures/figures.h"
#include "workshop/views/space/space.h"
#include "play/characters/characters.h"
#include "play/posture/posture.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::figures_bench_open ( check& report, figures_bench& made ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-figures", made.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	stock::list < uint8_t > file;

	figure_humanoid ( file );
	os::file_replace ( stock::path_join ( made.root, "hero.glb" ), file.data ( ), file.count ( ) );
	animation::shelf_open ( made.root );
	journal_bench_start ( made.bench );
	workshop::actions_builtin ( made.registry );
	made.at.doc = &made.bench.doc;
	made.hero = workshop::journal_create ( made.bench.doc );

	return report.expect ( workshop::journal_set ( made.bench.doc, made.hero, "model_3d.path", "\"hero.glb\"" ) && workshop::journal_set ( made.bench.doc, made.hero, "position.value", "2 0 -1" ), made.bench.doc.problem.empty ( ) ? "an entity is given the generated humanoid" : made.bench.doc.problem.get ( ) );

}

void tests::figures_bench_close ( figures_bench& made ) {

	animation::shelf_close ( );

	if ( !made.root.empty ( ) )
		os::folder_remove_tree ( made.root );

}

workshop::action_result tests::figures_act ( figures_bench& made, const char* line ) {

	return workshop::actions_command ( made.registry, made.at, line );

}

float tests::figures_pose_gap ( const animation::pose& a, const animation::pose& b ) {

	float most = a.locals.count ( ) == b.locals.count ( ) ? 0.0f : 1.0e9f;

	for ( int32_t i = 0; i < a.locals.count ( ) && i < b.locals.count ( ); i++ ) {

		stock::vector3 moved = a.locals [ i ].position - b.locals [ i ].position;
		float turned = stock::abs ( stock::abs ( a.locals [ i ].rotation.x * b.locals [ i ].rotation.x + a.locals [ i ].rotation.y * b.locals [ i ].rotation.y + a.locals [ i ].rotation.z * b.locals [ i ].rotation.z + a.locals [ i ].rotation.w * b.locals [ i ].rotation.w ) - 1.0f );

		most = stock::max ( most, stock::max ( stock::length ( moved ), turned ) );

	}

	return most;

}

bool tests::figures_pose ( figures_bench& made, animation::pose& out ) {

	world::entity one = world::scenes_find ( made.bench.game, made.hero );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	return model && play::characters_pose_read ( made.bench.game, one, model->bones, out );

}

void tests::character_actions_animate_preview_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	stock::text before = journal_text ( made.bench );
	int32_t steps = made.bench.doc.at;
	stock::writer line;

	line.add ( "character_create id=@" ).natural ( made.hero ).add ( " clip=Walk" );

	workshop::action_result animated = figures_act ( made, line.get ( ) );
	world::entity hero = world::scenes_find ( game, made.hero );

	if ( !report.expect ( animated.fine, animated.message.get ( ) ) ) {

		figures_bench_close ( made );

		return;

	}

	world::store_handle clip;

	stock::bytes_copy ( &clip, world::world_read ( game, hero, game.types.animator_3d ) + 8, 8 );
	report.expect ( world::world_has ( game, hero, game.types.skeleton_3d ) && stock::text ( world::store_text ( game.data, clip ) ) == "Walk" && made.bench.doc.at == steps + 1, "character_create gives a skeleton_3d and an animator_3d playing Walk in one step" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "undo takes the character back off in one step" );
	report.expect ( figures_act ( made, "edit_redo" ).fine && world::world_has ( game, hero, game.types.animator_3d ), "redo animates it again" );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	animation::pose expected;
	animation::pose posed;
	int32_t kept = made.bench.doc.at;
	stock::writer preview;

	preview.add ( "animation_preview_3d id=@" ).natural ( made.hero ).add ( " clip=Run time=0.45" );
	animator_expected ( *model, "Run", 0.45f, expected );
	report.expect ( figures_act ( made, preview.get ( ) ).fine && figures_pose ( made, posed ) && figures_pose_gap ( posed, expected ) < FIGURES_TEST_CLOSE && made.bench.doc.at == kept, "previewing Run at 0.45 s poses the character as the clip has it there, and is not a step" );

	stock::writer looped;

	looped.add ( "animation_preview_3d id=@" ).natural ( made.hero ).add ( " clip=Run time=1.05" );
	report.expect ( figures_act ( made, looped.get ( ) ).fine && figures_pose ( made, posed ) && figures_pose_gap ( posed, expected ) < FIGURES_TEST_CLOSE, "a time past the clip's end wraps around it" );

	stock::writer rest;
	animation::pose resting;

	rest.add ( "animation_preview_3d id=@" ).natural ( made.hero );
	animation::skeletons_rest ( model->bones, resting );
	report.expect ( figures_act ( made, rest.get ( ) ).fine && figures_pose ( made, posed ) && figures_pose_gap ( posed, resting ) < FIGURES_TEST_CLOSE, "with neither a clip nor a state it goes back to rest" );

	stock::writer unknown;

	unknown.add ( "animation_preview_3d id=@" ).natural ( made.hero ).add ( " clip=Swim" );
	report.expect ( !figures_act ( made, unknown.get ( ) ).fine, "a clip the model does not have is refused" );

	uint64_t plain = workshop::journal_create ( made.bench.doc );
	stock::writer bare;

	bare.add ( "character_create id=@" ).natural ( plain );
	report.expect ( !figures_act ( made, bare.get ( ) ).fine, "an entity without a model is refused" );
	figures_bench_close ( made );

}

void tests::ragdoll_and_machine_actions_write_their_files ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	world::entity hero = world::scenes_find ( game, made.hero );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	stock::writer animate;

	animate.add ( "character_create id=@" ).natural ( made.hero );
	figures_act ( made, animate.get ( ) );

	stock::text before = journal_text ( made.bench );
	stock::writer doll;

	doll.add ( "ragdoll_create id=@" ).natural ( made.hero ).add ( " mass=80" );

	workshop::action_result planned = figures_act ( made, doll.get ( ) );
	stock::list < uint8_t > bytes;
	animation::ragdoll_plan read;
	animation::ragdoll_plan fresh;
	stock::text why;
	world::store_handle named;

	if ( !report.expect ( planned.fine && planned.value == "hero.ragdoll", planned.message.get ( ) ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::bytes_copy ( &named, world::world_read ( game, hero, game.types.ragdoll_3d ) + 32, 8 );
	animation::ragdolls_plan_make ( *model, 80.0f, fresh );
	report.expect ( os::file_load ( stock::path_join ( made.root, "hero.ragdoll" ), bytes ) == os::file_error::NONE && animation::ragdolls_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), *model, read, why ) && read.parts.count ( ) == fresh.parts.count ( ) && read.parts.count ( ) > 10 && stock::abs ( read.mass - 80.0f ) < 0.01f, why.empty ( ) ? "ragdoll_create writes a ragdoll file of 80 kg with a body for each long bone" : why.get ( ) );
	report.expect ( stock::text ( world::store_text ( game.data, named ) ) == "hero.ragdoll", "the character's ragdoll_3d names the file" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before && !world::world_has ( game, hero, game.types.ragdoll_3d ), "undo takes the ragdoll_3d away" );

	stock::writer machine;

	machine.add ( "machine_create path=hero.machine id=@" ).natural ( made.hero );

	workshop::action_result written = figures_act ( made, machine.get ( ) );
	const animation::shelf_machine* kept = animation::shelf_machine_find ( "hero.machine" );
	world::store_handle machine_path;

	report.expect ( written.fine && kept && !kept->failed && kept->made.layers.count ( ) == 1 && kept->made.layers [ 0 ].states.count ( ) == model->clips.count ( ) && kept->made.layers [ 0 ].states [ 0 ].name == model->clips [ 0 ].name, written.fine ? "machine_create writes a machine with a state for each clip" : written.message.get ( ) );
	stock::bytes_copy ( &machine_path, world::world_read ( game, hero, game.types.animator_3d ), 8 );
	report.expect ( stock::text ( world::store_text ( game.data, machine_path ) ) == "hero.machine","the character's animator now uses the machine" );

	stock::writer state;
	animation::pose expected;
	animation::pose posed;
	float length = model->clips [ animation::shelf_clip_find ( *model, "Walk" ) ].length;

	state.add ( "animation_preview_3d id=@" ).natural ( made.hero ).add ( " state=Walk time=0.3" );
	animator_expected ( *model, "Walk", stock::wrap ( 0.3f / length, 0.0f, 1.0f ) * length, expected );
	report.expect ( figures_act ( made, state.get ( ) ).fine && figures_pose ( made, posed ) && figures_pose_gap ( posed, expected ) < FIGURES_TEST_CLOSE, "previewing the Walk state poses the character as Walk plays" );
	report.expect ( !figures_act ( made, "machine_create path=" ).fine, "a machine needs a path" );
	figures_bench_close ( made );

}

void tests::selected_characters_draw_their_skeleton ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	world::entity hero = world::scenes_find ( game, made.hero );
	const double eye [ 3 ] = { 0.0, 1.0, 5.0 };
	const float color [ 4 ] = { 1.0f, 0.5f, 0.0f, 1.0f };
	stock::list < graphics::mesh_line > lines;

	workshop::figures_skeleton_lines ( game, hero, eye, color, lines );
	report.expect ( lines.empty ( ), "an entity without a skeleton_3d draws no skeleton" );

	stock::writer animate;

	animate.add ( "character_create id=@" ).natural ( made.hero );
	figures_act ( made, animate.get ( ) );
	workshop::figures_skeleton_lines ( game, hero, eye, color, lines );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	animation::pose rest;
	stock::list < stock::transform > places;
	bool head = false;

	animation::skeletons_rest ( model->bones, rest );
	animation::skeletons_places ( model->bones, rest, places );

	stock::vector3 neck = places [ FIGURE_HEAD ].position;
	stock::vector3 wanted = { static_cast < float > ( neck.x + 2.0 - eye [ 0 ] ), static_cast < float > ( neck.y - eye [ 1 ] ), static_cast < float > ( neck.z - 1.0 - eye [ 2 ] ) };

	for ( const graphics::mesh_line& one : lines )
		head = head || stock::length ( stock::vector3 { one.to [ 0 ], one.to [ 1 ], one.to [ 2 ] } - wanted ) < 0.0001f;

	report.expect ( lines.count ( ) == FIGURE_JOINTS - 1 && lines [ 0 ].color [ 1 ] == 0.5f, "a character draws a line from each of its 59 jointed bones to its parent, in the given color" );
	report.expect ( head, "the lines sit at the joints, moved by the entity's place and seen from the eye" );

	stock::writer preview;
	stock::list < graphics::mesh_line > posed;

	preview.add ( "animation_preview_3d id=@" ).natural ( made.hero ).add ( " clip=Die time=0.9" );
	figures_act ( made, preview.get ( ) );
	workshop::figures_skeleton_lines ( game, hero, eye, color, posed );

	float moved = 0.0f;

	for ( int32_t i = 0; i < posed.count ( ) && i < lines.count ( ); i++ )
		moved = stock::max ( moved, stock::abs ( posed [ i ].to [ 1 ] - lines [ i ].to [ 1 ] ) );

	report.expect ( moved > 0.2f, "the skeleton follows a previewed pose" );
	figures_bench_close ( made );

}

void tests::characters_are_picked_and_framed_by_their_body ( check& report ) {

	figures_bench made;
	workshop::shell shell;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	const double chest [ 3 ] = { 2.0, 1.3, 4.0 };
	const double over [ 3 ] = { 2.0, 2.3, 4.0 };
	const float ahead [ 3 ] = { 0.0f, 0.0f, -1.0f };
	float distance = 0.0f;

	shell.doc = &made.bench.doc;
	shell.selected = made.hero;
	report.expect ( workshop::views_space_pick ( shell, game, chest, ahead, distance ) == 0, "a plain model is picked by a box of its scale at its feet, below this ray" );
	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	report.expect ( workshop::views_space_pick ( shell, game, chest, ahead, distance ) == made.hero && distance > 4.0f && distance < 5.0f, "a character is picked by a ray at its chest, between 4 and 5 m away" );
	report.expect ( workshop::views_space_pick ( shell, game, over, ahead, distance ) == 0, "and not by one over its head" );
	workshop::views_space_focus ( shell, game );
	report.expect ( stock::abs ( shell.scene.orbit.pivot [ 0 ] - 2.0 ) < 0.05 && shell.scene.orbit.pivot [ 1 ] > 0.7 && shell.scene.orbit.pivot [ 1 ] < 1.1 && shell.scene.orbit.distance > 3.0f, "Frame turns about its middle, far enough away to show it whole" );
	figures_bench_close ( made );

}

void tests::swaying_joints_are_added_under_a_character ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	stock::text who = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );
	stock::text wanted = stock::writer ( ).add ( "sway_create" ).add ( who ).add ( " joint=Head" ).take ( );

	report.expect ( !figures_act ( made, wanted.get ( ) ).fine, "a model that is not an animated character yet has nothing to sway" );
	figures_act ( made, stock::writer ( ).add ( "character_create" ).add ( who ).get ( ) );

	stock::text before = journal_text ( made.bench );
	workshop::action_result lost = figures_act ( made, stock::writer ( ).add ( "sway_create" ).add ( who ).add ( " joint=Tail" ).get ( ) );

	report.expect ( !lost.fine && lost.message == "the model has no joint named Tail" && journal_text ( made.bench ) == before, "a joint the model does not have is named and nothing is added" );

	workshop::action_result added = figures_act ( made, wanted.get ( ) );
	world::entity holder = world::scenes_find ( game, workshop::actions_id ( added.value.get ( ) ) );

	if ( report.expect ( added.fine && holder.valid ( ) && world::world_has ( game, holder, game.types.sway_3d ), added.message.get ( ) ) ) {

		world::store_handle joint;

		stock::bytes_copy ( &joint, world::world_read ( game, holder, game.types.sway_3d ), 8 );
		report.expect ( world::hierarchy_parent ( game, holder ) == world::scenes_find ( game, made.hero ) && stock::text ( world::store_text ( game.data, joint ) ) == "Head", "sway_create adds a sway_3d for the head under the character" );

	}

	report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "and one undo takes it away" );
	lost = figures_act ( made, stock::writer ( ).add ( "tie_create" ).add ( who ).add ( " joint=Head source=Tail" ).get ( ) );
	report.expect ( !lost.fine && lost.message == "the model has no joint named Tail" && journal_text ( made.bench ) == before, "a tie to a joint the model does not have is refused and nothing is added" );
	added = figures_act ( made, stock::writer ( ).add ( "tie_create" ).add ( who ).add ( " joint=Head kind=point target=@" ).natural ( made.hero ).get ( ) );
	holder = world::scenes_find ( game, workshop::actions_id ( added.value.get ( ) ) );

	lathe::tie_3d tie;

	if ( report.expect ( added.fine && holder.valid ( ) && world::cells_read ( game, holder, game.types.tie_3d, tie ), added.message.get ( ) ) )
		report.expect ( tie.kind == lathe::TIE_3D_POINT && stock::text ( world::cells_text ( game, tie.joint ) ) == "Head" && world::hierarchy_parent ( game, holder ) == world::scenes_find ( game, made.hero ), "tie_create adds a tie_3d that points the head" );

	report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "in one step" );
	lost = figures_act ( made, stock::writer ( ).add ( "legs_create" ).add ( who ).add ( " feet=\"Foot L, Tail\"" ).get ( ) );
	report.expect ( !lost.fine && lost.message == "the model does not have all of these joints: Foot L, Tail" && journal_text ( made.bench ) == before, "legs with a foot the model does not have are refused and nothing is added" );
	added = figures_act ( made, stock::writer ( ).add ( "legs_create" ).add ( who ).get ( ) );

	lathe::legs_3d legs;

	if ( report.expect ( added.fine && world::cells_read ( game, world::scenes_find ( game, made.hero ), game.types.legs_3d, legs ), added.message.get ( ) ) )
		report.expect ( stock::text ( world::cells_text ( game, legs.feet ) ) == "Foot L, Foot R", "legs_create finds the feet of the body and gives the character a legs_3d naming them" );

	report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "and one undo takes the walk away" );
	figures_bench_close ( made );

}

void tests::goals_and_feet_are_added_to_a_character ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	stock::text who = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );

	figures_act ( made, stock::writer ( ).add ( "character_create" ).add ( who ).get ( ) );

	const char* kinds [ 5 ] = { "two_bone", "aim", "look", "body", "hold" };
	stock::text before = journal_text ( made.bench );
	workshop::action_result lost = figures_act ( made, stock::writer ( ).add ( "ik_create_3d" ).add ( who ).add ( " joint=Tail" ).get ( ) );
	const animation::shelf_model* model = play::characters_model ( game, world::scenes_find ( game, made.hero ) );
	animation::pose stood;
	animation::pose posed;

	report.expect ( !lost.fine && lost.message == "the model has no joint named Tail" && journal_text ( made.bench ) == before, "a goal for a joint the model does not have is refused and nothing is added" );

	if ( !report.expect ( model != nullptr, "the character has a model" ) ) {

		figures_bench_close ( made );

		return;

	}

	stood = model->rest;
	play::characters_pose_write ( game, world::scenes_find ( game, made.hero ), stood );
	before = journal_text ( made.bench );

	for ( uint32_t k = 0; k < 5; k++ ) {

		workshop::action_result added = figures_act ( made, stock::writer ( ).add ( "ik_create_3d" ).add ( who ).add ( " kind=" ).add ( kinds [ k ] ).get ( ) );
		world::entity holder = world::scenes_find ( game, workshop::actions_id ( added.value.get ( ) ) );
		lathe::ik_3d goal;

		if ( !report.expect ( added.fine && holder.valid ( ) && world::cells_read ( game, holder, game.types.ik_3d, goal ), added.message.get ( ) ) )
			continue;

		world::entity target = { goal.target.index, goal.target.generation };

		report.expect ( goal.kind == k && stock::text ( world::cells_text ( game, goal.joint ) ) == ( k == lathe::IK_3D_LOOK ? "Head" : "Hand R" ) && world::hierarchy_parent ( game, holder ) == world::scenes_find ( game, made.hero ), kinds [ k ] );
		report.expect ( target.valid ( ) == ( k != lathe::IK_3D_HOLD ), "all but hold get a target" );
		play::characters_pose_write ( game, world::scenes_find ( game, made.hero ), stood );
		play::posture_tick ( game );
		figures_pose ( made, posed );
		report.expect ( figures_pose_gap ( stood, posed ) < 0.001f, "which leaves the character standing as it stood" );
		play::characters_pose_write ( game, world::scenes_find ( game, made.hero ), stood );
		report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "and one undo takes both away" );

	}

	workshop::action_result kept = figures_act ( made, stock::writer ( ).add ( "ik_create_3d kind=body joint=\"Hand L\" target=@" ).natural ( made.hero ).add ( who ).get ( ) );

	report.expect ( kept.fine && figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "a given target is used instead" );
	lost = figures_act ( made, stock::writer ( ).add ( "feet_create_3d" ).add ( who ).add ( " left=Tail" ).get ( ) );
	report.expect ( !lost.fine && lost.message == "the model has no joint named Tail" && journal_text ( made.bench ) == before, "a foot the model does not have is refused" );

	workshop::action_result stands = figures_act ( made, stock::writer ( ).add ( "feet_create_3d" ).add ( who ).get ( ) );
	lathe::feet_3d feet;

	if ( report.expect ( stands.fine && world::cells_read ( game, world::scenes_find ( game, made.hero ), game.types.feet_3d, feet ), stands.message.get ( ) ) )
		report.expect ( stock::text ( world::cells_text ( game, feet.left ) ) == "Foot L" && stock::text ( world::cells_text ( game, feet.right ) ) == "Foot R", "feet_create_3d finds the feet of the body" );

	report.expect ( figures_act ( made, "edit_undo" ).fine && journal_text ( made.bench ) == before, "in one step" );
	figures_bench_close ( made );

}

void tests::figures_tests ( suite& into ) {

	into.add ( "character_actions_animate_preview_and_undo", character_actions_animate_preview_and_undo );
	into.add ( "ragdoll_and_machine_actions_write_their_files", ragdoll_and_machine_actions_write_their_files );
	into.add ( "selected_characters_draw_their_skeleton", selected_characters_draw_their_skeleton );
	into.add ( "characters_are_picked_and_framed_by_their_body", characters_are_picked_and_framed_by_their_body );
	into.add ( "swaying_joints_are_added_under_a_character", swaying_joints_are_added_under_a_character );
	into.add ( "goals_and_feet_are_added_to_a_character", goals_and_feet_are_added_to_a_character );

}