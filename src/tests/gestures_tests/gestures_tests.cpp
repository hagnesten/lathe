#include "tests/gestures_tests/gestures_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/variants_tests/variants_tests.h"
#include "animation/skeletal/gestures/gestures.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

stock::text tests::gestures_machine ( const char* gestures ) {

	return stock::writer ( ).add ( "{ \"root\": \"Hips\", \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ] } ], \"events\": [ { \"clip\": \"Walk\", \"time\": 0.3, \"name\": \"click\" } ], \"gestures\": [ " ).add ( gestures ).add ( " ] }" ).take ( );

}

lathe::gesture_3d tests::gestures_run ( const animator_stage& stage ) {

	lathe::gesture_3d run;

	world::cells_read ( stage.game, stage.hero, stage.game.types.gesture_3d, run );

	return run;

}

void tests::gestures_begin ( animator_stage& stage, const char* gesture, const char* section ) {

	lathe::gesture_3d run = gestures_run ( stage );

	run.play ( gesture, section );
	world::cells_put ( stage.game, stage.hero, stage.game.types.gesture_3d, run );

}

void tests::gestures_play_once_over_the_states ( check& report ) {

	animator_stage stage;
	stock::text file = gestures_machine ( "{ \"name\": \"Swing\", \"mask\": [ \"Spine\" ], \"blend_in\": 0.1, \"blend_out\": 0.2, \"sections\": [ { \"name\": \"All\", \"clip\": \"Walk\" } ] }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose posed;
	animation::pose idle;
	animation::pose walk;

	animator_ticks ( stage, 1 );
	gestures_begin ( stage, "Swing", "" );
	animator_ticks ( stage, 3 );
	report.expect ( stock::abs ( gestures_run ( stage ).weight - 0.5f ) < GESTURES_TEST_CLOSE, "half way through a blend of 0.1 s it is half in" );
	animator_ticks ( stage, 9 );
	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Idle", 13.0f / 60.0f, idle );
	animator_expected ( *stage.model, "Walk", 12.0f / 60.0f, walk );
	report.expect ( animator_turn_gap ( posed.locals [ FIGURE_ARM_L ].rotation, walk.locals [ FIGURE_ARM_L ].rotation ) < GESTURES_TEST_CLOSE, "once in, the arm is where the gesture's clip has it" );
	report.expect ( animator_turn_gap ( posed.locals [ FIGURE_THIGH_L ].rotation, idle.locals [ FIGURE_THIGH_L ].rotation ) < GESTURES_TEST_CLOSE, "and the leg, outside its mask, where the state has it" );
	animator_ticks ( stage, 8 );
	report.expect ( stage.heard == 1 && stage.last_key == animation::machines_key ( "click" ), "its clip sends its event" );
	report.expect ( gestures_run ( stage ).playing, "it plays until its end nears" );
	animator_ticks ( stage, 34 );
	report.expect ( !gestures_run ( stage ).playing && gestures_run ( stage ).weight > 0.0f, "then goes, blending out before its clip runs out" );
	animator_ticks ( stage, 8 );
	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Idle", 63.0f / 60.0f, idle );
	report.expect ( gestures_run ( stage ).weight == 0.0f && animator_turn_gap ( posed.locals [ FIGURE_ARM_L ].rotation, idle.locals [ FIGURE_ARM_L ].rotation ) < GESTURES_TEST_CLOSE, "and leaves the state's pose as it was" );
	gestures_begin ( stage, "Gone", "" );
	animator_ticks ( stage, 1 );
	report.expect ( !gestures_run ( stage ).playing && gestures_run ( stage ).now_gesture == 0, "a gesture the machine does not have does not play" );
	animator_stage_close ( stage );

}

void tests::gestures_go_through_their_sections ( check& report ) {

	animator_stage stage;
	stock::text file = gestures_machine (
		"{ \"name\": \"Reload\", \"blend_in\": 0, \"blend_out\": 0, \"blend\": 0.1, \"sections\": [ "
		"{ \"name\": \"Open\", \"clip\": \"Walk\", \"to\": 0.2, \"next\": \"Load\" }, "
		"{ \"name\": \"Load\", \"clip\": \"Walk\", \"from\": 0.2, \"to\": 0.4, \"next\": \"Load\" }, "
		"{ \"name\": \"Close\", \"clip\": \"Run\", \"speed\": 2 } ] }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	uint32_t load = animation::machines_key ( "Load" );
	uint32_t close = animation::machines_key ( "Close" );

	gestures_begin ( stage, "Reload", "" );
	animator_ticks ( stage, 15 );

	lathe::gesture_3d run = gestures_run ( stage );

	report.expect ( run.now_section == load && stock::abs ( run.time - 0.25f ) < GESTURES_TEST_CLOSE && run.left_gesture == 0, "0.25 s in, it has carried straight on into the second section" );
	animator_ticks ( stage, 15 );
	run = gestures_run ( stage );
	report.expect ( run.now_section == load && stock::abs ( run.time - 0.3f ) < GESTURES_TEST_CLOSE && run.playing, "0.5 s in, the second section repeats" );
	run.then ( "Close" );
	world::cells_write ( stage.game, stage.hero, stage.game.types.gesture_3d, run );
	animator_ticks ( stage, 5 );
	report.expect ( gestures_run ( stage ).now_section == load, "asked to close next, it plays the section out first" );
	animator_ticks ( stage, 4 );
	run = gestures_run ( stage );
	report.expect ( run.now_section == close && run.left_section == load && run.next == 0, "then goes to the close, blending from where it was" );
	report.expect ( stock::abs ( run.time - 0.1f ) < GESTURES_TEST_CLOSE, "at twice the speed, its first 0.05 s are 0.1 s of the clip" );
	animator_ticks ( stage, 16 );
	report.expect ( gestures_run ( stage ).now_gesture == 0, "and ends with it" );
	gestures_begin ( stage, "Reload", "Close" );
	animator_ticks ( stage, 1 );
	report.expect ( gestures_run ( stage ).now_section == close, "a gesture starts from the section asked for" );
	run = gestures_run ( stage );
	run.stop ( );
	world::cells_write ( stage.game, stage.hero, stage.game.types.gesture_3d, run );
	animator_ticks ( stage, 1 );
	report.expect ( gestures_run ( stage ).now_gesture == 0, "and stops when told to" );
	animator_stage_close ( stage );

}

void tests::gestures_blend_into_one_another ( check& report ) {

	animator_stage stage;
	stock::text file = gestures_machine (
		"{ \"name\": \"One\", \"blend_in\": 0, \"blend\": 0.2, \"sections\": [ { \"name\": \"All\", \"clip\": \"Aim\" } ] }, "
		"{ \"name\": \"Two\", \"blend_in\": 0, \"blend\": 0.2, \"sections\": [ { \"name\": \"All\", \"clip\": \"Run\" } ] }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose aimed;
	animation::pose running;
	animation::pose posed;

	gestures_begin ( stage, "One", "" );
	animator_ticks ( stage, 2 );
	gestures_begin ( stage, "Two", "" );
	animator_ticks ( stage, 6 );
	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Aim", 2.0f / 60.0f, aimed );
	animator_expected ( *stage.model, "Run", 6.0f / 60.0f, running );

	float whole = animator_turn_gap ( aimed.locals [ FIGURE_ARM_L ].rotation, running.locals [ FIGURE_ARM_L ].rotation );
	float left = animator_turn_gap ( posed.locals [ FIGURE_ARM_L ].rotation, aimed.locals [ FIGURE_ARM_L ].rotation );
	float right = animator_turn_gap ( posed.locals [ FIGURE_ARM_L ].rotation, running.locals [ FIGURE_ARM_L ].rotation );

	report.expect ( whole > 0.1f && stock::abs ( left - right ) < 0.02f * whole && left + right < whole * 1.05f, "half way from one gesture to the next the arm is half way between them, without the state showing through" );
	report.expect ( gestures_run ( stage ).weight == 1.0f, "the second takes over all the first had" );
	animator_stage_close ( stage );

}

void tests::gestures_move_the_character_with_their_clips ( check& report ) {

	animator_stage stage;
	stock::text file = gestures_machine ( "{ \"name\": \"Lunge\", \"blend_in\": 0, \"blend_out\": 0, \"root_motion\": true, \"sections\": [ { \"name\": \"All\", \"clip\": \"Walk\" } ] }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	double place [ 3 ] = { };
	animation::pose posed;

	gestures_begin ( stage, "Lunge", "" );
	animator_ticks ( stage, 30 );
	animator_pose ( stage, posed );
	stock::bytes_copy ( place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
	report.expect ( stock::abs ( place [ 2 ] - static_cast < double > ( FIGURE_WALK_SPEED ) * 0.5 ) < 0.001 && stock::abs ( place [ 0 ] ) < 0.001, stock::writer ( ).add ( "half a second of a walk at 1.4 m/s carries the character " ).fixed ( place [ 2 ], 4 ).add ( " m" ).get ( ) );
	report.expect ( stock::abs ( posed.locals [ FIGURE_HIPS ].position.z - stage.model->bones.joints [ FIGURE_HIPS ].rest.position.z ) < GESTURES_TEST_CLOSE, "and its hips stay over it" );
	animator_ticks ( stage, 40 );
	stock::bytes_copy ( place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
	report.expect ( stock::abs ( place [ 2 ] - static_cast < double > ( FIGURE_WALK_SPEED ) ) < 0.03, "once it is over the character stands where it ended" );
	animator_stage_close ( stage );

}

void tests::gestures_are_rewound_with_the_world ( check& report ) {

	animator_stage stage;
	stock::text file = gestures_machine ( "{ \"name\": \"Swing\", \"sections\": [ { \"name\": \"A\", \"clip\": \"Walk\", \"to\": 0.3, \"next\": \"B\" }, { \"name\": \"B\", \"clip\": \"Run\" } ] }" );
	world::snapshot kept;

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	gestures_begin ( stage, "Swing", "" );
	animator_ticks ( stage, 20 );
	world::snapshot_take ( stage.game, kept );
	animator_ticks ( stage, 25 );

	uint64_t first = world::snapshot_hash ( stage.game );

	report.expect ( world::snapshot_restore ( stage.game, kept ), "the world goes back to the middle of a gesture" );
	animator_ticks ( stage, 25 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "and plays the rest of it to the same bits" );
	animator_stage_close ( stage );

}

void tests::gesture_files_read_write_and_refuse ( check& report ) {

	const char* wrong [ 6 ] = {
		"{ \"name\": \"A\", \"sections\": [ ] }",
		"{ \"name\": \"A\", \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\", \"next\": \"T\" } ] }",
		"{ \"name\": \"A\", \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\", \"from\": 0.5, \"to\": 0.2 } ] }",
		"{ \"name\": \"A\", \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\", \"speed\": 0 } ] }",
		"{ \"name\": \"A\", \"blend_in\": -1, \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\" } ] }",
		"{ \"name\": \"A\", \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\" }, { \"name\": \"S\", \"clip\": \"Run\" } ] }"
	};
	const char* said [ 6 ] = { "has no sections", "not one of its sections", "ends before it starts", "not above zero", "a blend below zero", "there twice" };

	for ( int32_t i = 0; i < 6; i++ ) {

		animation::machine made;
		stock::text why;
		stock::text file = gestures_machine ( wrong [ i ] );

		report.expect ( !animation::machines_read ( file.get ( ), file.size ( ), made, why ) && why.find ( said [ i ] ) >= 0, stock::writer ( ).add ( "refused: " ).add ( why ).get ( ) );

	}

	animation::machine made;
	animation::machine again;
	stock::text why;
	stock::text once;
	stock::text twice;
	stock::text file = gestures_machine ( "{ \"name\": \"A\", \"mask\": [ \"Spine\", \"Head\" ], \"additive\": true, \"root_motion\": true, \"blend_in\": 0.5, \"sections\": [ { \"name\": \"S\", \"clip\": \"Walk\", \"to\": 0.25, \"next\": \"S\" }, { \"name\": \"T\", \"clip\": \"Run\", \"from\": 0.25, \"speed\": 1.5, \"next\": \"S\" } ] }" );

	animation::machines_read ( file.get ( ), file.size ( ), made, why );
	animation::machines_write ( made, once );
	report.expect ( animation::machines_read ( once.get ( ), once.size ( ), again, why ) && again.gestures.count ( ) == 1, why.empty ( ) ? "a written gesture is read back" : why.get ( ) );
	animation::machines_write ( again, twice );
	report.expect ( once == twice && again.gestures [ 0 ].layer.mask.count ( ) == 2 && again.gestures [ 0 ].layer.additive && again.gestures [ 0 ].root_motion && again.gestures [ 0 ].in == 0.5f && again.gestures [ 0 ].sections [ 1 ].next == 0 && again.gestures [ 0 ].sections [ 1 ].speed == 1.5f, "with all it had" );

}

void tests::gesture_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	variants_file ( made.root, "hero.machine", variants_base );
	variants_file ( made.root, "guard.machine", "{ \"from\": \"hero.machine\", \"clips\": [ { \"clip\": \"Aim\", \"to\": \"Run\" } ] }" );

	const char* lines [ 7 ] = {
		"machine_gesture_add path=hero.machine name=Reload clip=Aim mask=Spine blend_in=0.1",
		"machine_section_set path=hero.machine gesture=Reload section=Aim name=Open to=0.2",
		"machine_section_add path=hero.machine gesture=Reload name=Load clip=Walk from=0.1 to=0.4 next=none",
		"machine_section_set path=hero.machine gesture=Reload section=Load next=Load",
		"machine_section_add path=hero.machine gesture=Reload name=Close clip=Run",
		"machine_gesture_set path=hero.machine gesture=Reload name=Refill additive=true blend=0.05",
		"machine_section_remove path=hero.machine gesture=Refill section=Load"
	};
	stock::text before = variants_read ( made.root, "hero.machine" );
	int32_t start = made.bench.doc.at;
	int32_t fine = 0;
	stock::text failed;

	for ( const char* line : lines ) {

		workshop::action_result done = figures_act ( made, line );

		fine += done.fine ? 1 : 0;

		if ( !done.fine && failed.empty ( ) )
			failed = stock::writer ( ).add ( line ).add ( ": " ).add ( done.message ).take ( );

	}

	const animation::machine* kept = variants_kept ( "hero.machine" );

	report.same ( fine, 7, failed.empty ( ) ? "seven edits of a gesture are written" : failed.get ( ) );

	if ( report.expect ( kept && kept->gestures.count ( ) == 1 && kept->gestures [ 0 ].sections.count ( ) == 2, "the file has the gesture with two of its three sections left" ) ) {

		const animation::machine_gesture& one = kept->gestures [ 0 ];

		report.expect ( one.layer.name == "Refill" && one.layer.additive && one.in == 0.1f && one.between == 0.05f && one.layer.mask.count ( ) == 1, "its name, mask and blends are those given" );
		report.expect ( one.sections [ 0 ].name == "Open" && one.sections [ 0 ].to == 0.2f && one.sections [ 0 ].next < 0 && one.sections [ 1 ].name == "Close", "the section that led to a repeating one now ends the gesture" );

	}

	kept = variants_kept ( "guard.machine" );
	report.expect ( kept && kept->gestures.count ( ) == 1 && kept->gestures [ 0 ].sections [ 0 ].clip == "Run", "a machine made from this one has the gesture, with its own clip in it" );
	report.expect ( !figures_act ( made, "machine_gesture_add path=hero.machine name=Refill clip=Aim" ).fine && !figures_act ( made, "machine_section_set path=hero.machine gesture=Refill section=Open next=Nowhere" ).fine && !figures_act ( made, "machine_gesture_add path=guard.machine name=Wave clip=Aim" ).fine, "names in use, sections it does not have and machines with another's states are refused" );

	while ( made.bench.doc.at > start && workshop::journal_undo ( made.bench.doc ) ) { }

	report.expect ( variants_read ( made.root, "hero.machine" ) == before, "undoing them all gives the file back byte for byte" );
	figures_bench_close ( made );

}

void tests::gestures_tests ( suite& into ) {

	into.add ( "gestures_play_once_over_the_states", gestures_play_once_over_the_states );
	into.add ( "gestures_go_through_their_sections", gestures_go_through_their_sections );
	into.add ( "gestures_blend_into_one_another", gestures_blend_into_one_another );
	into.add ( "gestures_move_the_character_with_their_clips", gestures_move_the_character_with_their_clips );
	into.add ( "gestures_are_rewound_with_the_world", gestures_are_rewound_with_the_world );
	into.add ( "gesture_files_read_write_and_refuse", gesture_files_read_write_and_refuse );
	into.add ( "gesture_actions_edit_the_file_and_undo", gesture_actions_edit_the_file_and_undo );

}