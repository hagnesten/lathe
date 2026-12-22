#include "tests/marks_tests/marks_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/marks/marks.h"
#include "animation/skeletal/poses/poses.h"
#include "world/world/world.h"
#include "stock/math/positions/positions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "sdk/lathe/lathe.h"

stock::text tests::marks_machine ( const char* states, const char* transitions, const char* marks ) {

	stock::writer out;

	out.add ( "{ \"parameters\": [ { \"name\": \"speed\", \"value\": 4 }, { \"name\": \"go\", \"kind\": \"trigger\" } ], \"root\": \"Hips\", \"layers\": [ { \"name\": \"Base\", \"states\": [ " ).add ( states ).add ( " ], \"transitions\": [ " ).add ( transitions ).add ( " ] } ], \"marks\": [ " ).add ( marks ).add ( " ] }" );

	return out.take ( );

}

void tests::marks_keep_feet_in_step ( check& report ) {

	animator_stage stage;
	stock::text file = marks_machine (
		"{ \"name\": \"Move\", \"x\": \"speed\", \"points\": [ { \"clip\": \"Walk\", \"x\": 1.4 }, { \"clip\": \"Run\", \"x\": 4 } ] }", "",
		"{ \"clip\": \"Run\", \"time\": 0.3, \"name\": \"right\" }, { \"clip\": \"Run\", \"time\": 0.15, \"name\": \"left\" }, { \"clip\": \"Walk\", \"time\": 0, \"name\": \"left\" }, { \"clip\": \"Walk\", \"time\": 0.5, \"name\": \"right\" }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::machine made;
	stock::text why;
	animation::mark_table table;
	const float phases [ 4 ] = { 0.0f, 0.25f, 0.5f, 0.75f };
	const float wanted [ 4 ] = { 0.25f, 0.375f, 0.5f, 0.875f };
	bool met = true;

	animation::machines_read ( file.get ( ), file.size ( ), made, why );
	animation::marks_table ( *stage.model, made, made.layers [ 0 ].states [ 0 ], table );

	for ( int32_t i = 0; i < 4; i++ )
		met = met && stock::abs ( animation::marks_share ( table, 1, phases [ i ] ) - wanted [ i ] ) < MARKS_TEST_CLOSE && stock::abs ( animation::marks_share ( table, 0, phases [ i ] ) - phases [ i ] ) < MARKS_TEST_CLOSE;

	report.expect ( table.lead == 0 && met, "a run whose left foot lands a quarter in and right foot half way in is there when the walk's land at its start and half way, and evenly between" );

	float half [ MACHINES_POINTS_MOST ] = { 0.5f, 0.5f };
	animation::animator_layer layer;
	animation::pose posed;
	animation::pose expected;
	animation::pose running;
	const animation::machine_state& move = made.layers [ 0 ].states [ 0 ];

	animator_set ( stage, "speed", ( FIGURE_WALK_SPEED + FIGURE_RUN_SPEED ) * 0.5f );
	animator_ticks ( stage, 17 );
	animator_layer ( stage, 0, layer );
	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Walk", layer.phase * FIGURE_WALK_LENGTH, expected );
	animator_expected ( *stage.model, "Run", animation::marks_share ( table, 1, layer.phase ) * FIGURE_RUN_LENGTH, running );
	animation::poses_blend ( expected, running, 0.5f, nullptr );

	float gap = animator_turn_gap ( posed.locals [ FIGURE_THIGH_L ].rotation, expected.locals [ FIGURE_THIGH_L ].rotation );
	float seconds = animation::animators_seconds ( *stage.model, made, move, half, layer.phase );

	report.expect ( gap < 0.0001f, stock::writer ( ).add ( "half and half the character stands in the walk and the run at those two places: the left thigh is " ).fixed ( gap, 6 ).add ( " off" ).get ( ) );
	report.expect ( stock::abs ( animation::animators_length ( *stage.model, made, move, half ) - 0.8f ) < MARKS_TEST_CLOSE && stock::abs ( seconds - 17.0f * static_cast < float > ( ANIMATOR_TEST_STEP ) ) < 0.0001f, "a cycle still takes their mean, 0.8 s, and 17 ticks are 17 ticks into it" );

	bool back = true;

	for ( int32_t i = 0; i <= 20; i++ ) {

		float phase = static_cast < float > ( i ) / 20.0f;

		back = back && stock::abs ( animation::animators_phase ( *stage.model, made, move, half, animation::animators_seconds ( *stage.model, made, move, half, phase ) ) - phase ) < MARKS_TEST_CLOSE;

	}

	report.expect ( back, "seconds into the cycle and back give the same place all along it" );
	animator_stage_close ( stage );

}

void tests::marked_clips_keep_their_own_pace ( check& report ) {

	animator_stage stage;
	stock::text file = marks_machine (
		"{ \"name\": \"Move\", \"x\": \"speed\", \"points\": [ { \"clip\": \"Walk\", \"x\": 1.4 }, { \"clip\": \"Run\", \"x\": 4 } ] }", "",
		"{ \"clip\": \"Walk\", \"time\": 0.1, \"name\": \"left\" }, { \"clip\": \"Walk\", \"time\": 0.4, \"name\": \"right\" }, { \"clip\": \"Run\", \"time\": 0.15, \"name\": \"left\" }, { \"clip\": \"Run\", \"time\": 0.5, \"name\": \"right\" }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::machine made;
	animation::mark_table table;
	stock::text why;

	animation::machines_read ( file.get ( ), file.size ( ), made, why );
	animation::marks_table ( *stage.model, made, made.layers [ 0 ].states [ 0 ], table );
	world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 1;

	float start = animation::marks_share ( table, 1, 0.0f );
	float worst = 0.0f;
	stock::vector3d place;

	for ( int32_t tick = 1; tick <= 60; tick++ ) {

		animation::animator_layer layer;

		animator_ticks ( stage, 1 );
		animator_layer ( stage, 0, layer );

		float wanted = stock::wrap ( start + static_cast < float > ( tick ) * static_cast < float > ( ANIMATOR_TEST_STEP ) / FIGURE_RUN_LENGTH, 0.0f, 1.0f );
		float gap = stock::abs ( animation::marks_share ( table, 1, layer.phase ) - wanted );

		worst = stock::max ( worst, stock::min ( gap, 1.0f - gap ) );

	}

	stock::bytes_copy ( &place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
	report.expect ( worst < 0.0001f, stock::writer ( ).add ( "a run alone in its spread plays as it was made though the walk beside it has its marks elsewhere: at most " ).fixed ( worst, 6 ).add ( " of a cycle off in 60 ticks" ).get ( ) );
	report.expect ( stock::abs ( place.z - 4.0 ) < 0.02, stock::writer ( ).add ( "and its root motion is still 4 m in a second: " ).fixed ( place.z, 4 ).get ( ) );
	animator_stage_close ( stage );

}

void tests::marks_carry_over_transitions ( check& report ) {

	animator_stage stage;
	stock::text file = marks_machine (
		"{ \"name\": \"Walk\", \"clip\": \"Walk\" }, { \"name\": \"Run\", \"clip\": \"Run\" }",
		"{ \"from\": \"Walk\", \"to\": \"Run\", \"when\": [ { \"parameter\": \"go\", \"test\": \"set\" } ], \"blend\": 0.5, \"sync\": true }",
		"{ \"clip\": \"Walk\", \"time\": 0.2, \"name\": \"left\" }, { \"clip\": \"Walk\", \"time\": 0.7, \"name\": \"right\" }, { \"clip\": \"Run\", \"time\": 0.0, \"name\": \"right\" }, { \"clip\": \"Run\", \"time\": 0.3, \"name\": \"left\" }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	const float step = static_cast < float > ( ANIMATOR_TEST_STEP );
	animation::animator_layer before;
	animation::animator_layer after;

	animator_ticks ( stage, 27 );
	animator_layer ( stage, 0, before );
	animator_set ( stage, "go", 1.0f );
	animator_ticks ( stage, 1 );
	animator_layer ( stage, 0, after );

	float share = ( before.phase - 0.2f ) / 0.5f;
	float wanted = stock::wrap ( 0.5f + share * 0.5f + step / FIGURE_RUN_LENGTH, 0.0f, 1.0f );

	report.expect ( after.state == 1 && stock::abs ( after.phase - wanted ) < 0.0001f, stock::writer ( ).add ( "a transition kept in step leaves the walk " ).fixed ( share * 100.0f, 1 ).add ( "% of the way from the left foot to the right and enters the run as far between its own: " ).fixed ( after.phase, 5 ).add ( " against " ).fixed ( wanted, 5 ).get ( ) );
	animator_stage_close ( stage );

}

void tests::marks_repeat_mirror_and_give_way ( check& report ) {

	animator_stage stage;
	stock::text file = marks_machine (
		"{ \"name\": \"Long\", \"points\": [ { \"clip\": \"Idle\", \"x\": 0 }, { \"clip\": \"Walk\", \"x\": 1 }, { \"clip\": \"Walk\", \"x\": 2, \"mirror\": true }, { \"clip\": \"Run\", \"x\": 3 }, { \"clip\": \"Back\", \"x\": 4 } ] }, "
		"{ \"name\": \"Once\", \"loop\": false, \"points\": [ { \"clip\": \"Strafe Left\", \"x\": 0 }, { \"clip\": \"Walk\", \"x\": 1 } ] }", "",
		"{ \"clip\": \"Idle\", \"time\": 0, \"name\": \"foot_l\" }, { \"clip\": \"Idle\", \"time\": 0.5, \"name\": \"foot_r\" }, { \"clip\": \"Idle\", \"time\": 1, \"name\": \"foot_l\" }, { \"clip\": \"Idle\", \"time\": 1.5, \"name\": \"foot_r\" }, "
		"{ \"clip\": \"Walk\", \"time\": 0, \"name\": \"foot_l\" }, { \"clip\": \"Walk\", \"time\": 0.5, \"name\": \"foot_r\" }, { \"clip\": \"Run\", \"time\": 0.2, \"name\": \"hop\" }, "
		"{ \"clip\": \"Strafe Left\", \"time\": 0.25, \"name\": \"foot_l\" }, { \"clip\": \"Strafe Left\", \"time\": 0.5, \"name\": \"foot_r\" }" );

	if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::machine made;
	animation::machine again;
	animation::mark_table table;
	stock::text why;
	stock::text written;
	stock::list < float > found;

	if ( !report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.empty ( ) ? "the marks are read" : why.get ( ) ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::machines_write ( made, written );
	report.expect ( animation::machines_read ( written.get ( ), written.size ( ), again, why ) && again.marks.count ( ) == 9 && again.marks [ 3 ].name == "foot_r" && again.marks [ 3 ].time == 1.5f, "and written back the same" );
	animation::marks_table ( *stage.model, made, made.layers [ 0 ].states [ 0 ], table );
	report.expect ( table.lead == 0 && table.points [ 1 ].loops == 2 && stock::abs ( animation::marks_turns ( table, 1, 0.75f ) - 1.5f ) < MARKS_TEST_CLOSE && stock::abs ( animation::marks_share ( table, 1, 0.75f ) - 0.5f ) < MARKS_TEST_CLOSE, "a clip of one stride plays twice beside one of two strides" );
	report.expect ( stock::abs ( animation::marks_share ( table, 2, 0.0f ) - 0.5f ) < MARKS_TEST_CLOSE, "played mirrored, its left foot is the clip's right, so it starts half a stride in" );
	report.expect ( animation::marks_share ( table, 3, 0.3f ) == 0.3f && animation::marks_share ( table, 4, 0.3f ) == 0.3f, "a clip with other marks, or none, plays evenly along" );
	animation::marks_phases ( table, 1, 0.5f, found );
	report.expect ( found.count ( ) == 2 && stock::abs ( found [ 0 ] - 0.25f ) < MARKS_TEST_CLOSE && stock::abs ( found [ 1 ] - 0.75f ) < MARKS_TEST_CLOSE, "and the middle of the short clip is found at both places it plays" );
	animation::marks_table ( *stage.model, made, made.layers [ 0 ].states [ 1 ], table );
	report.expect ( animation::marks_share ( table, 1, 0.0f ) == 0.0f && animation::marks_share ( table, 1, 1.0f ) == 1.0f && stock::abs ( animation::marks_share ( table, 1, 0.75f ) - 0.75f ) < MARKS_TEST_CLOSE && stock::abs ( animation::marks_share ( table, 1, 0.375f ) - 0.25f ) < MARKS_TEST_CLOSE, "clips of a state that plays once start and end together and meet at their marks between" );

	const char* names [ 5 ] = { "step_left", "RightFoot", "FOOT_L", "leftover", "heel" };
	const char* across [ 5 ] = { "step_right", "LeftFoot", "FOOT_R", "leftover", "heel" };

	for ( int32_t i = 0; i < 5; i++ )
		report.expect ( animation::anatomy_across ( stock::text ( names [ i ] ) ) == across [ i ], stock::writer ( ).add ( names [ i ] ).add ( " across the body is " ).add ( across [ i ] ).get ( ) );

	stock::writer many;

	for ( int32_t i = 0; i <= MACHINES_MARKS_MOST; i++ )
		many.add ( i > 0 ? ", " : "" ).add ( "{ \"clip\": \"Walk\", \"time\": 0.1, \"name\": \"foot\" }" );

	stock::text crowded = marks_machine ( "{ \"name\": \"Walk\", \"clip\": \"Walk\" }", "", many.get ( ) );

	report.expect ( !animation::machines_read ( crowded.get ( ), crowded.size ( ), again, why ) && why.find ( "more than the 16 marks" ) >= 0, "a seventeenth mark on one clip is refused with the reason" );
	animator_stage_close ( stage );

}

void tests::mirrored_clips_send_events_of_the_other_side ( check& report ) {

	for ( int32_t round = 0; round < 2; round++ ) {

		animator_stage stage;
		stock::writer file;

		file.add ( "{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Walk\", \"clip\": \"Walk\"" ).add ( round == 1 ? ", \"mirror\": true" : "" ).add ( " } ] } ], \"events\": [ { \"clip\": \"Walk\", \"time\": 0.1, \"name\": \"step_left\" } ] }" );

		if ( !animator_stage_open ( report, stage, file.get ( ), nullptr ) ) {

			animator_stage_close ( stage );

			return;

		}

		animator_ticks ( stage, 12 );
		report.expect ( stage.heard == 1 && stage.last_key == lathe::event_key ( round == 0 ? "step_left" : "step_right" ), round == 0 ? "a walk sends its left step" : "and mirrored sends it as the right one" );
		animator_stage_close ( stage );

	}

}

void tests::marks_tests ( suite& into ) {

	into.add ( "marks_keep_feet_in_step", marks_keep_feet_in_step );
	into.add ( "marked_clips_keep_their_own_pace", marked_clips_keep_their_own_pace );
	into.add ( "marks_carry_over_transitions", marks_carry_over_transitions );
	into.add ( "marks_repeat_mirror_and_give_way", marks_repeat_mirror_and_give_way );
	into.add ( "mirrored_clips_send_events_of_the_other_side", mirrored_clips_send_events_of_the_other_side );

}