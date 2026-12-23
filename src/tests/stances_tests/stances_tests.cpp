#include "tests/stances_tests/stances_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "os/files/files/files.h"
#include "play/characters/characters.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/shell/shell.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "world/store/store.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::stances_test_file =
	"{ \"stances\": [ "
	"{ \"name\": \"Nod\", \"joints\": [ { \"joint\": \"Head\", \"move\": [ 0, 0.5, 0 ], \"turn\": [ 1, 0, 0, 1 ], \"scale\": [ 3, 1, 1 ] } ], \"morphs\": [ { \"morph\": \"Smile\", \"weight\": 0.5 } ] }, "
	"{ \"name\": \"Still\", \"way\": \"hold\", \"joints\": [ { \"joint\": \"Head\" } ], \"morphs\": [ { \"morph\": \"Smile\", \"weight\": 0.75 } ] } ] }";

bool tests::stances_open ( check& report, const char* letters, animation::stance_set& made ) {

	stock::text why;
	bool read = animation::stances_read ( letters, stock::length ( letters ), made, why );

	return report.expect ( read, read ? "the stances read" : why.get ( ) );

}

void tests::stances_refused ( check& report, const char* letters, const char* wanted ) {

	animation::stance_set made;
	stock::text why;
	bool read = animation::stances_read ( letters, stock::length ( letters ), made, why );

	report.expect ( !read && why == wanted, read ? wanted : why.get ( ) );

}

void tests::stances_face ( animation::skeleton& out ) {

	animation::skeleton_joint neck;
	animation::skeleton_joint head;
	animation::skeleton_morph smile;

	neck.name = stock::text ( "Neck" );
	head.name = stock::text ( "Head" );
	head.parent = 0;
	head.rest.position = { 0.0f, 1.0f, 0.0f };
	smile.name = stock::text ( "Smile" );
	smile.key = animation::machines_key ( "Smile" );
	smile.rest = 0.25f;
	out.joints.push ( neck );
	out.joints.push ( head );
	out.morphs.push ( smile );
	out.weight_count = 1;

}

void tests::stances_read_write_and_refuse ( check& report ) {

	animation::stance_set made;
	animation::stance_set again;
	stock::text first;
	stock::text second;

	if ( !stances_open ( report, stances_test_file, made ) )
		return;

	animation::stances_write ( made, first );

	if ( !stances_open ( report, first.get ( ), again ) )
		return;

	animation::stances_write ( again, second );
	report.expect ( first == second && again.stances.count ( ) == 2 && again.stances [ 1 ].way == animation::stance_way::HOLD, "written and read again they are the same" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"\" } ] }", "a stance needs a name" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"A\" }, { \"name\": \"A\" } ] }", "there is already a stance named A" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"a.b\" } ] }", "a.b has a dot, which picks a part of a value" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"weight\" } ] }", "a stance cannot be named weight, which stances_3d has a field for" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"A\", \"way\": \"push\" } ] }", "stance A goes neither the way add nor hold" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"A\", \"joints\": [ { \"joint\": \"Head\", \"move\": [ 1, 2 ] } ] } ] }", "joint 1 of stance A needs a name of its own and finite numbers" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"A\", \"joints\": [ { \"joint\": \"Head\" }, { \"joint\": \"Head\" } ] } ] }", "joint 2 of stance A needs a name of its own and finite numbers" );
	stances_refused ( report, "{ \"stances\": [ { \"name\": \"A\", \"morphs\": [ { \"weight\": 1 } ] } ] }", "morph target 1 of stance A needs a name of its own and a finite weight" );
	stances_refused ( report, "stances", "the stances file is not JSON" );

}

void tests::stances_add_to_a_pose_or_hold_it ( check& report ) {

	const stock::quaternion quarter = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, stock::radians ( 90.0f ) );
	const stock::quaternion eighth = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, stock::radians ( 45.0f ) );
	animation::stance_set made;
	animation::skeleton bones;
	animation::pose start;
	animation::pose posed;
	stock::text why;

	stances_face ( bones );

	if ( !stances_open ( report, stances_test_file, made ) || !report.expect ( animation::stances_bind ( made, bones, why ), "its joints and morph targets are found" ) )
		return;

	animation::skeletons_rest ( bones, start );
	start.locals [ 1 ].position = { 2.0f, 1.0f, 0.0f };
	start.weights [ 0 ] = 0.1f;
	posed = start;
	animation::stances_lay ( made.stances [ 0 ], bones, 0.5f, posed );
	report.expect ( stock::length ( posed.locals [ 1 ].position - stock::vector3 { 2.0f, 1.25f, 0.0f } ) < 1.0e-6f && stock::near ( posed.locals [ 1 ].rotation, eighth, 1.0e-5f ), "half of an add stance moves and turns a joint half as far, on from where it was" );
	report.expect ( stock::abs ( posed.locals [ 1 ].scale.x - 2.0f ) < 1.0e-6f && stock::abs ( posed.weights [ 0 ] - 0.35f ) < 1.0e-6f, "and its size and morph targets too" );
	posed = start;
	animation::stances_lay ( made.stances [ 0 ], bones, 1.0f, posed );
	report.expect ( stock::near ( posed.locals [ 1 ].rotation, quarter, 1.0e-5f ), "all of it turns it all the way" );
	animation::stances_lay ( made.stances [ 1 ], bones, 1.0f, posed );
	report.expect ( stock::length ( posed.locals [ 1 ].position - stock::vector3 { 0.0f, 1.0f, 0.0f } ) < 1.0e-6f && stock::near ( posed.locals [ 1 ].rotation, stock::quaternion ( ), 1.0e-5f ), "a hold stance brings the joint to its own pose, whatever was below it" );
	report.expect ( stock::abs ( posed.weights [ 0 ] - 1.0f ) < 1.0e-6f, "and morph targets to theirs, from the weight at rest" );
	posed = start;
	animation::stances_lay ( made.stances [ 1 ], bones, 0.0f, posed );
	report.expect ( stock::length ( posed.locals [ 1 ].position - start.locals [ 1 ].position ) == 0.0f, "none of it changes nothing" );
	bones.joints [ 1 ].name = stock::text ( "Skull" );
	report.expect ( !animation::stances_bind ( made, bones, why ) && why == "stance Nod names a joint the model does not have: Head", why.get ( ) );

}

void tests::stances_taken_from_a_pose_give_it_back ( check& report ) {

	animation::skeleton bones;
	animation::pose rest;
	animation::pose wanted;
	animation::pose posed;
	animation::stance made;
	stock::list < stock::text > all;
	stock::list < stock::text > neck;

	stances_face ( bones );
	bones.joints [ 1 ].rest.rotation = stock::from_euler ( 0.3f, 0.2f, -0.1f );
	animation::skeletons_rest ( bones, rest );
	wanted = rest;
	wanted.locals [ 1 ].position = { 0.1f, 1.2f, -0.3f };
	wanted.locals [ 1 ].rotation = stock::from_euler ( -0.6f, 0.5f, 0.4f );
	wanted.locals [ 1 ].scale = { 1.5f, 0.5f, 2.0f };
	wanted.weights [ 0 ] = 0.8f;
	animation::stances_take ( bones, wanted, rest, all, made );
	report.expect ( made.joints.count ( ) == 1 && made.morphs.count ( ) == 1, "an add stance keeps only what moved" );
	posed = rest;
	animation::stances_lay ( made, bones, 1.0f, posed );
	report.expect ( figures_pose_gap ( posed, wanted ) < 1.0e-5f && stock::abs ( posed.weights [ 0 ] - 0.8f ) < 1.0e-6f, "put on the rest pose it is the pose it was taken from" );
	made.way = animation::stance_way::HOLD;
	neck.push ( stock::text ( "Neck" ) );
	animation::stances_take ( bones, wanted, rest, neck, made );
	report.expect ( made.joints.count ( ) == 2 && made.morphs.empty ( ), "a hold stance keeps the joints it is asked for and those below, moved or not" );
	posed = wanted;
	posed.locals [ 0 ].position = { 5.0f, 5.0f, 5.0f };
	animation::stances_lay ( made, bones, 1.0f, posed );
	report.expect ( figures_pose_gap ( posed, wanted ) < 1.0e-5f, "and holds them there" );

}

void tests::stances_pose_characters_on_the_tick_and_rewind ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::skeleton& bones = stage.model->bones;
	stock::text file = stock::writer ( ).add ( "{ \"stances\": [ { \"name\": \"Low\", \"joints\": [ { \"joint\": \"" ).add ( bones.joints [ FIGURE_HIPS ].name ).add ( "\", \"move\": [ 0, -0.2, 0 ] } ] } ] }" ).take ( );
	stock::text graph = stock::writer ( ).add ( "{ \"nodes\": [ { \"name\": \"hips\", \"kind\": \"move\", \"joint\": \"" ).add ( bones.joints [ FIGURE_HIPS ].name ).add ( "\", \"by\": [ 0, 0.05, 0 ] } ] }" ).take ( );
	animation::pose plain;
	animation::pose low;
	animation::pose posed;
	world::snapshot start;
	world::store_handle path;
	world::store_handle rigged;
	lathe::stances_3d kept;
	lathe::rig_3d rig;

	os::file_replace ( stock::path_join ( stage.root, "hero.stances" ), file.get ( ), file.size ( ) );
	os::file_replace ( stock::path_join ( stage.root, "hero.rig" ), graph.get ( ), graph.size ( ) );
	world::store_text_set ( stage.game.data, path, "hero.stances" );
	world::cells_hold ( kept.stances, path );
	world::cells_put ( stage.game, stage.hero, stage.game.types.stances_3d, kept );
	world::snapshot_take ( stage.game, start );
	animator_ticks ( stage, 12 );
	animator_pose ( stage, plain );
	world::snapshot_restore ( stage.game, start );
	world::cells_edit < lathe::stances_3d > ( stage.game, stage.hero, stage.game.types.stances_3d )->set ( "Low", 0.5f );
	animator_ticks ( stage, 12 );
	animator_pose ( stage, low );

	uint64_t first = world::snapshot_hash ( stage.game );
	stock::vector3 sunk = limbs_place ( bones, low, FIGURE_HIPS ) - limbs_place ( bones, plain, FIGURE_HIPS );

	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.1f, 0.0f } ) < 0.0001f, "half of a stance the game sets lowers a walking character's hips half as far" );
	world::snapshot_restore ( stage.game, start );
	world::cells_edit < lathe::stances_3d > ( stage.game, stage.hero, stage.game.types.stances_3d )->set ( "Low", 0.5f );
	animator_ticks ( stage, 12 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "going back 12 ticks and on again gives the same bits" );
	world::store_text_set ( stage.game.data, rigged, "hero.rig" );
	world::cells_hold ( rig.rig, rigged );
	world::cells_put ( stage.game, stage.hero, stage.game.types.rig_3d, rig );
	world::world_remove ( stage.game, stage.hero, stage.game.types.animator_3d );
	animator_ticks ( stage, 5 );
	animator_pose ( stage, posed );
	sunk = limbs_place ( bones, posed, FIGURE_HIPS ) - limbs_place ( bones, stage.model->rest, FIGURE_HIPS );
	report.expect ( stock::length ( sunk - stock::vector3 { 0.0f, -0.05f, 0.0f } ) < 0.0001f, "a rig goes on top of it, and without an animator neither adds up tick after tick" );
	animator_stage_close ( stage );

}

bool tests::stances_bench_open ( check& report, figures_bench& made ) {

	if ( !figures_bench_open ( report, made ) )
		return false;

	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );

	figures_act ( made, stock::writer ( ).add ( "character_create" ).add ( hero ).get ( ) );

	workshop::action_result file = figures_act ( made, stock::writer ( ).add ( "stances_create path=hero.stances" ).add ( hero ).get ( ) );

	if ( !report.expect ( file.fine, file.message.get ( ) ) )
		return false;

	workshop::action_result run = figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Stride clip=Run time=0.15" ).add ( hero ).get ( ) );

	return report.expect ( run.fine, run.message.get ( ) );

}

const animation::stance_set* tests::stances_kept ( ) {

	const animation::shelf_stances* kept = animation::shelf_stances_find ( nullptr, "hero.stances" );

	return kept && !kept->failed ? &kept->made : nullptr;

}

void tests::stance_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !stances_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );
	const animation::shelf_model* model = play::characters_model ( *made.bench.doc.in, world::scenes_find ( *made.bench.doc.in, made.hero ) );
	stock::text head = workshop::actions_quoted ( model->bones.joints [ FIGURE_HEAD ].name );
	animation::pose wanted;
	animation::pose posed = model->rest;
	os::file large;

	report.same ( figures_act ( made, "stance_add path=none.stances name=Lost" ).message, "there is no stances file at none.stances; stances_create makes one", "a missing file is said with the action that makes it" );
	report.expect ( large.open ( animation::shelf_full ( "long.stances" ), os::file_mode::WRITE ) == os::file_error::NONE && large.truncate ( STANCES_FILE_MOST * 2 ) == os::file_error::NONE, "a file of 8 MB with nothing in it is made" );
	large.close ( );
	report.same ( figures_act ( made, "stance_add path=long.stances name=Lost" ).message, "long.stances is 8.0 MB; a stances file is at most 4.0 MB", "a file past the limit is refused with its size and the limit" );
	report.same ( figures_act ( made, "stances_create path=long.stances" ).message, "there is already a file at long.stances", "and one that is there is not written over" );
	animator_expected ( *model, "Run", 0.15f, wanted );
	animation::stances_lay ( animation::shelf_stances_find ( model, "hero.stances" )->made.stances [ 0 ], model->bones, 1.0f, posed );
	report.expect ( figures_pose_gap ( posed, wanted ) < 1.0e-4f, "a stance taken from a clip is the clip's pose at that time" );
	figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Over clip=Run time=0.15 over=Walk" ).add ( hero ).get ( ) );
	animator_expected ( *model, "Walk", 0.0f, posed );
	animation::stances_lay ( animation::shelf_stances_find ( model, "hero.stances" )->made.stances [ 1 ], model->bones, 1.0f, posed );
	report.expect ( figures_pose_gap ( posed, wanted ) < 1.0e-4f, "one measured from another clip gives that pose over that clip" );
	report.expect ( !figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Same clip=Walk over=Walk" ).add ( hero ).get ( ) ).fine && !figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Same way=hold clip=Run over=Walk" ).add ( hero ).get ( ) ).fine, "a clip over itself has nothing to add, and a hold stance goes over none" );
	report.expect ( figures_act ( made, "stance_add path=hero.stances name=Blank" ).fine && stances_kept ( )->stances.back ( ).joints.empty ( ), "without a character a stance starts empty" );
	figures_act ( made, "stance_remove path=hero.stances stance=Blank" );
	figures_act ( made, "stance_remove path=hero.stances stance=Over" );
	report.expect ( !figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Rest" ).add ( hero ).get ( ) ).fine, "the model at rest gives an add stance nothing" );
	report.expect ( !figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Odd joints=Tail clip=Run" ).add ( hero ).get ( ) ).fine, "a joint the model does not have is refused" );
	figures_act ( made, stock::writer ( ).add ( "stance_add path=hero.stances name=Look way=hold clip=Run time=0.15 joints=" ).add ( head ).add ( hero ).get ( ) );
	report.expect ( stances_kept ( )->stances.count ( ) == 2 && stances_kept ( )->stances [ 1 ].way == animation::stance_way::HOLD && stances_kept ( )->stances [ 1 ].joints.count ( ) < 6, "one can take only a joint and what is below it" );
	figures_act ( made, "stance_set path=hero.stances stance=Look name=Glance way=add" );
	report.expect ( animation::stances_find ( *stances_kept ( ), "Glance" ) == 1 && stances_kept ( )->stances [ 1 ].way == animation::stance_way::ADD, "it is renamed and goes another way" );
	figures_act ( made, stock::writer ( ).add ( "stance_joint_set path=hero.stances stance=Glance yaw=90 y=0.1 joint=" ).add ( head ).get ( ) );

	int32_t at = animation::stances_joint_find ( stances_kept ( )->stances [ 1 ], model->bones.joints [ FIGURE_HEAD ].name.get ( ) );
	const animation::stance_joint* set = at >= 0 ? &stances_kept ( )->stances [ 1 ].joints [ at ] : nullptr;

	report.expect ( set && stock::abs ( set->by.position.y - 0.1f ) < 1.0e-6f && stock::near ( set->by.rotation, stock::from_euler ( stock::radians ( 90.0f ), 0.0f, 0.0f ), 1.0e-5f ), "a joint is set by numbers" );
	figures_act ( made, stock::writer ( ).add ( "stance_joint_set path=hero.stances stance=Glance joint=" ).add ( head ).get ( ) );
	report.expect ( animation::stances_joint_find ( stances_kept ( )->stances [ 1 ], model->bones.joints [ FIGURE_HEAD ].name.get ( ) ) < 0, "and taken out with none" );
	figures_act ( made, "stance_morph_set path=hero.stances stance=Glance morph=Smile weight=0.5" );
	report.expect ( stances_kept ( )->stances [ 1 ].morphs.count ( ) == 1 && !animation::shelf_stances_find ( model, "hero.stances" )->problem.empty ( ), "a morph target the model lacks is kept and said" );
	figures_act ( made, "stance_morph_set path=hero.stances stance=Glance morph=Smile" );
	report.expect ( stances_kept ( )->stances [ 1 ].morphs.empty ( ), "and taken out" );
	figures_act ( made, "stance_remove path=hero.stances stance=Glance" );
	report.expect ( stances_kept ( )->stances.count ( ) == 1, "a stance is removed" );
	report.expect ( workshop::journal_undo ( made.bench.doc ) && stances_kept ( )->stances.count ( ) == 2, "and undo brings it back" );
	figures_bench_close ( made );

}

void tests::stances_are_keyed_by_clips ( check& report ) {

	figures_bench made;
	workshop::animation_state view;
	workshop::dock_layout layout;
	lathe::stances_3d kept;

	if ( !stances_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	made.at.animation = &view;
	made.at.layout = &layout;

	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );
	workshop::action_result clip = figures_act ( made, stock::writer ( ).add ( "animation_clip_create name=Step length=1" ).add ( hero ).get ( ) );

	report.expect ( clip.fine, clip.message.get ( ) );
	figures_act ( made, stock::writer ( ).add ( "animation_edit id=" ).add ( clip.value ).get ( ) );
	figures_act ( made, "animation_record" );
	figures_act ( made, stock::writer ( ).add ( "stance_weigh name=Stride value=0" ).add ( hero ).get ( ) );
	figures_act ( made, "animation_time time=1" );

	workshop::action_result set = figures_act ( made, stock::writer ( ).add ( "stance_weigh name=Stride value=1" ).add ( hero ).get ( ) );

	report.expect ( set.fine && set.message == "keyed Stride", set.message.get ( ) );
	figures_act ( made, "animation_time time=0.5" );

	const world::world& in = *made.bench.doc.in;
	bool read = world::cells_read ( in, world::scenes_find ( in, made.hero ), in.types.stances_3d, kept );

	report.expect ( read && stock::abs ( kept.get ( "Stride" ) - 0.5f ) < 1.0e-5f, "a stance recorded at two times is half way between them" );
	figures_bench_close ( made );

}

void tests::stances_press ( workshop::shell& shell, const char* words ) {

	gui::pointer_state pointer;

	pointer.inside = true;

	for ( int32_t i = 0; i < 6; i++ ) {

		const gui::node* found = nullptr;

		for ( const gui::node& one : shell.ui.nodes )
			if ( i >= 2 && one.kind == gui::node_kind::BUTTON && one.words == words )
				found = &one;

		pointer.x = found ? found->x + found->width * 0.5f : 0.0f;
		pointer.y = found ? found->y + found->height * 0.5f : 0.0f;
		pointer.down = i == 3;
		workshop::shell_frame ( shell, 1920.0f, 1080.0f, pointer );

	}

}

void tests::stances_show_in_the_inspector ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > plain_bytes;
	fonts::face font;
	fonts::face plain;

	if ( !stances_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	const animation::shelf_model* model = play::characters_model ( *made.bench.doc.in, world::scenes_find ( *made.bench.doc.in, made.hero ) );
	animation::pose wanted;
	animation::pose posed;

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_act ( made, stock::writer ( ).add ( "stance_weigh name=Stride value=1 id=@" ).natural ( made.hero ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	figures_pose ( made, posed );
	animator_expected ( *model, "Run", 0.15f, wanted );
	report.expect ( figures_pose_gap ( posed, wanted ) < 1.0e-4f, "setting a stance poses the character while the game is stopped" );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Amounts" ) && shell_node ( shell, gui::node_kind::TEXT, "Stride" ), "and the inspector lists it by name" );

	const gui::node* amount = nullptr;
	const gui::node* file = nullptr;
	const gui::node* reset = nullptr;
	const gui::node* pick = nullptr;

	for ( const gui::node& one : shell.ui.nodes ) {

		if ( one.kind == gui::node_kind::FIELD && one.words == "1.0" )
			amount = &one;

		if ( one.kind == gui::node_kind::FIELD && one.words.find ( "hero.stances" ) >= 0 )
			file = &one;

		if ( one.kind == gui::node_kind::BUTTON && one.shape == gui::glyph::REPLAY )
			reset = &one;

		if ( one.kind == gui::node_kind::BUTTON && one.shape == gui::glyph::SEARCH )
			pick = &one;

	}

	report.expect ( amount && file && amount->x == file->x && amount->padding == file->padding, "an amount starts where the fields above it start" );
	report.expect ( reset && pick && reset->x == pick->x && reset->width == pick->width, "and its reset button stands below the button that picks the file" );
	shell.stance = stock::text ( "Stride" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	stances_press ( shell, "Add shown pose" );
	report.expect ( stances_kept ( )->stances.count ( ) == 2 && shell.stance == "Stance 2", "the shown pose becomes another stance, picked to be named" );

	stock::writer wide;
	int32_t notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, wide );

	report.expect ( notes == 0, notes == 0 ? "at 1920 by 1080 nothing it shows is cut off, even in the widest font" : wide.get ( ) );

	if ( fonts::system_text ( plain_bytes, plain ) ) {

		stock::writer small;

		shell.font = &plain;
		notes = shell_audit_notes ( shell, 1100.0f, 700.0f, small );
		report.expect ( notes == 0, notes == 0 ? "nor at 1100 by 700 in the font the editor uses" : small.get ( ) );
		shell.font = &font;

	}

	stances_press ( shell, "Remove" );
	report.expect ( stances_kept ( )->stances.count ( ) == 1, "and Remove takes it out" );
	figures_bench_close ( made );

}

void tests::stances_tests ( suite& into ) {

	into.add ( "stances_read_write_and_refuse", stances_read_write_and_refuse );
	into.add ( "stances_add_to_a_pose_or_hold_it", stances_add_to_a_pose_or_hold_it );
	into.add ( "stances_taken_from_a_pose_give_it_back", stances_taken_from_a_pose_give_it_back );
	into.add ( "stances_pose_characters_on_the_tick_and_rewind", stances_pose_characters_on_the_tick_and_rewind );
	into.add ( "stance_actions_edit_the_file_and_undo", stance_actions_edit_the_file_and_undo );
	into.add ( "stances_are_keyed_by_clips", stances_are_keyed_by_clips );
	into.add ( "stances_show_in_the_inspector", stances_show_in_the_inspector );

}