#include "tests/choices_tests/choices_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "world/snapshots/snapshots.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "workshop/views/machine/machine.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::choices_machine =
	"{ \"parameters\": [ { \"name\": \"fall\", \"value\": 0 }, { \"name\": \"hurt\", \"value\": 0 }, { \"name\": \"land\", \"value\": 0 } ], \"layers\": [ { \"name\": \"Base\", \"states\": [ "
	"{ \"name\": \"Air\", \"clip\": \"Idle\" }, { \"name\": \"Land\", \"choices\": [ "
	"{ \"clip\": \"Aim\", \"when\": [ { \"parameter\": \"fall\", \"test\": \"above\", \"value\": 8 }, { \"parameter\": \"hurt\", \"test\": \"set\" } ] }, "
	"{ \"clip\": \"Run\", \"when\": [ { \"parameter\": \"fall\", \"test\": \"above\", \"value\": 8 } ] }, "
	"{ \"clip\": \"Walk\" } ] } ], \"transitions\": [ "
	"{ \"from\": \"Air\", \"to\": \"Land\", \"when\": [ { \"parameter\": \"land\", \"test\": \"set\" } ], \"blend\": 0 }, "
	"{ \"from\": \"Land\", \"to\": \"Air\", \"when\": [ { \"parameter\": \"land\", \"test\": \"unset\" } ], \"blend\": 0.25 } ] } ] }";

void tests::choices_land ( animator_stage& stage, float fall, float hurt ) {

	animator_set ( stage, "land", 0.0f );
	animator_ticks ( stage, 20 );
	animator_set ( stage, "fall", fall );
	animator_set ( stage, "hurt", hurt );
	animator_set ( stage, "land", 1.0f );
	animator_ticks ( stage, 7 );

}

int32_t tests::choices_now ( animator_stage& stage ) {

	animation::animator_layer now;

	return animator_layer ( stage, 0, now ) && now.state == 1 ? now.choice : -1;

}

bool tests::choices_refused ( const char* state, const char* says ) {

	animation::machine made;
	stock::text why;
	stock::text file = stock::writer ( ).add ( "{ \"parameters\": [ { \"name\": \"fall\", \"value\": 0 } ], \"layers\": [ { \"name\": \"Base\", \"states\": [ " ).add ( state ).add ( " ] } ] }" ).take ( );

	return !animation::machines_read ( file.get ( ), file.size ( ), made, why ) && why.find ( says ) >= 0;

}

void tests::clip_choices_play_the_first_that_holds ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, choices_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	const char* clips [ 3 ] = { "Aim", "Run", "Walk" };
	const float falls [ 3 ] = { 12.0f, 12.0f, 3.0f };
	const float hurts [ 3 ] = { 1.0f, 0.0f, 1.0f };

	for ( int32_t i = 0; i < 3; i++ ) {

		animation::pose posed;
		animation::pose expected;
		float gap = 0.0f;

		choices_land ( stage, falls [ i ], hurts [ i ] );
		animator_pose ( stage, posed );
		animator_expected ( *stage.model, clips [ i ], 7.0f * static_cast < float > ( ANIMATOR_TEST_STEP ), expected );

		for ( int32_t j = 0; j < posed.locals.count ( ); j++ )
			gap += animator_turn_gap ( posed.locals [ j ].rotation, expected.locals [ j ].rotation );

		report.expect ( choices_now ( stage ) == i, stock::writer ( ).add ( "landing from " ).real ( falls [ i ] ).add ( " picks choice " ).number ( i ).get ( ) );
		report.expect ( gap < 0.001f, stock::writer ( ).add ( "and every joint is where " ).add ( clips [ i ] ).add ( " has it" ).get ( ) );

	}

	animator_stage_close ( stage );

}

void tests::clip_choices_stay_until_the_state_is_left ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, choices_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	choices_land ( stage, 12.0f, 0.0f );
	animator_set ( stage, "fall", 0.0f );
	animator_ticks ( stage, 5 );
	report.expect ( choices_now ( stage ) == 1, "the fall is over but the landing it began goes on" );

	animation::animator_layer now;

	animator_set ( stage, "land", 0.0f );
	animator_ticks ( stage, 3 );
	report.expect ( animator_layer ( stage, 0, now ) && now.state == 0 && now.choice == MACHINES_NONE && now.previous == 1 && now.previous_choice == 1, "and it is still the one fading out when the state is left" );
	choices_land ( stage, 3.0f, 0.0f );
	report.expect ( choices_now ( stage ) == 2, "the next landing is picked anew" );
	animator_stage_close ( stage );

}

void tests::clip_choices_rewind_and_are_sent ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, choices_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::snapshot kept;

	choices_land ( stage, 12.0f, 0.0f );
	animator_set ( stage, "fall", 0.0f );
	world::snapshot_take ( stage.game, kept );
	animator_ticks ( stage, 12 );

	uint64_t first = world::snapshot_hash ( stage.game );
	stock::pack_writer state;

	report.expect ( world::snapshot_restore ( stage.game, kept ), "the world goes back to the landing" );
	animator_ticks ( stage, 12 );
	report.expect ( world::snapshot_hash ( stage.game ) == first && choices_now ( stage ) == 1, "and lands the same way again" );
	report.expect ( play::characters_state_write ( stage.game, stage.hero, state ), "its state is packed" );
	state.finish ( );
	choices_land ( stage, 3.0f, 0.0f );

	int32_t taken = 0;

	for ( int32_t size = 0; size < state.byte_count ( ); size++ ) {

		stock::pack_reader cut ( state.bytes.data ( ), size );

		taken += play::characters_state_read ( stage.game, stage.hero, cut );

	}

	report.expect ( taken == 0 && choices_now ( stage ) == 2, "cut short anywhere it is refused" );

	stock::pack_reader reader ( state.bytes.data ( ), state.byte_count ( ) );

	report.expect ( play::characters_state_read ( stage.game, stage.hero, reader ) && choices_now ( stage ) == 1, "whole it brings the picked landing with it, though its parameters would pick another by now" );
	animator_stage_close ( stage );

}

void tests::clip_choices_read_write_and_refuse ( check& report ) {

	animation::machine made;
	animation::machine again;
	stock::text why;
	stock::text first;
	stock::text second;
	stock::text file ( choices_machine );

	if ( !report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.get ( ) ) )
		return;

	animation::machines_write ( made, first );
	report.expect ( animation::machines_read ( first.get ( ), first.size ( ), again, why ) && again.layers [ 0 ].states [ 1 ].picks && again.layers [ 0 ].states [ 1 ].points [ 0 ].conditions.count ( ) == 2, "choices and their conditions are written and read back" );
	animation::machines_write ( again, second );
	report.expect ( first == second, "to the same file" );
	report.expect ( choices_refused ( "{ \"name\": \"Land\", \"clip\": \"Walk\", \"choices\": [ { \"clip\": \"Run\" } ] }", "has choices" ), "a state cannot have a clip of its own beside choices" );
	report.expect ( choices_refused ( "{ \"name\": \"Land\", \"choices\": [ ] }", "plays no clip" ), "nor choose from nothing" );
	report.expect ( choices_refused ( "{ \"name\": \"Land\", \"choices\": [ { \"clip\": \"Run\", \"when\": [ { \"parameter\": \"speed\" } ] } ] }", "a condition in state Land names no parameter" ), "nor ask for a parameter the machine does not have" );

}

void tests::clip_choice_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	figures_act ( made, stock::writer ( ).add ( "machine_create path=hero.machine id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=spare" );
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace" );

	stock::text before = machining_file ( made );
	int32_t steps = made.bench.doc.at;

	report.expect ( figures_act ( made, "machine_choice_add path=hero.machine state=Walk clip=Run when=\"pace above 3\"" ).value == "0", "a choice with conditions goes before the clip that always plays" );
	report.expect ( figures_act ( made, "machine_choice_add path=hero.machine state=Walk clip=Aim when=\"pace below 0\" mirror=true" ).value == "1", "the next one after it" );

	const animation::machine* kept = machining_kept ( );
	const animation::machine_state* walk = kept ? &kept->layers [ 0 ].states [ 1 ] : nullptr;

	report.expect ( walk && walk->picks && walk->points.count ( ) == 3 && walk->points [ 2 ].clip == "Walk" && walk->points [ 1 ].mirror, "Walk now chooses from Run, Aim mirrored and Walk" );
	report.expect ( figures_act ( made, "machine_choice_set path=hero.machine state=Walk index=1 place=0" ).fine && machining_kept ( )->layers [ 0 ].states [ 1 ].points [ 0 ].clip == "Aim", "machine_choice_set moves one to the front" );
	report.expect ( figures_act ( made, "machine_parameter_remove path=hero.machine name=spare" ).fine && machining_kept ( )->layers [ 0 ].states [ 1 ].points [ 1 ].conditions [ 0 ].parameter == 0, "conditions follow their parameter when one before it is removed" );
	report.expect ( !figures_act ( made, "machine_parameter_remove path=hero.machine name=pace" ).fine, "and the parameter they read cannot be" );
	report.expect ( !figures_act ( made, "machine_point_add path=hero.machine state=Walk clip=Run" ).fine && !figures_act ( made, "machine_state_set path=hero.machine state=Walk blend_x=pace" ).fine, "a state that chooses takes no blend points and no blend parameter" );
	report.expect ( figures_act ( made, "machine_choice_remove path=hero.machine state=Walk index=0" ).fine && figures_act ( made, "machine_choice_remove path=hero.machine state=Walk index=0" ).fine && !machining_kept ( )->layers [ 0 ].states [ 1 ].picks, "with one clip left it just plays it" );

	while ( made.bench.doc.at > steps && workshop::journal_undo ( made.bench.doc ) )
		continue;

	report.expect ( machining_file ( made ) == before, "undoing every step gives the file back" );
	figures_bench_close ( made );

}

void tests::state_machine_view_edits_clip_choices ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "machine_create path=hero.machine id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	workshop::shell_act ( shell, "machine_edit path=hero.machine state=Walk" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* add = shell_node ( shell, gui::node_kind::BUTTON, "Add choice" );

	if ( !report.expect ( add != nullptr, "a state with one clip offers Add choice" ) ) {

		figures_bench_close ( made );

		return;

	}

	gui::node button = *add;
	float x = button.x + button.width * 0.5f;
	float y = button.y + button.height * 0.5f;

	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, true, false );
	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( machining_kept ( )->layers [ 0 ].states [ 1 ].picks && shell.log.back ( ).starts ( "machine_choice_add" ), "clicking it lets the state choose" );
	workshop::shell_act ( shell, "machine_choice_set path=hero.machine state=Walk index=0 clip=Run when=\"pace above 3.25, pace below 1000.5\"" );
	workshop::shell_act ( shell, "machine_edit path=hero.machine state=Walk choice=0" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* first = shell_node ( shell, gui::node_kind::TEXT, "when pace above 3.25" );
	const gui::node* second = shell_node ( shell, gui::node_kind::TEXT, "and pace below 1000.5" );
	const gui::node* last = shell_node ( shell, gui::node_kind::TEXT, "otherwise" );

	report.expect ( first && second && last && first->y < second->y && second->y < last->y, "the side lists the choices in order, with each thing one waits for on a line of its own" );
	report.expect ( shell_node ( shell, gui::node_kind::FIELD, "pace above 3.25, pace below 1000.5" ) && shell_node ( shell, gui::node_kind::BUTTON, "Move down" ) && !shell_node ( shell, gui::node_kind::BUTTON, "Move up" ) && !shell_node ( shell, gui::node_kind::BUTTON, "Spread clips" ), "the selected one can be edited and moved, and the state has no spread to show" );

	stock::list < uint8_t > plain_bytes;
	fonts::face plain;
	stock::writer wide;
	int32_t notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, wide );

	report.expect ( notes == 0, notes == 0 ? "at 1920 by 1080 nothing it shows is cut off, even in the widest font" : wide.get ( ) );

	if ( fonts::system_text ( plain_bytes, plain ) ) {

		stock::writer small;

		shell.font = &plain;
		notes = shell_audit_notes ( shell, 1100.0f, 700.0f, small );
		report.expect ( notes == 0, notes == 0 ? "nor at 1100 by 700 in the font the editor uses" : small.get ( ) );

		const gui::node* graph = machining_view ( shell );

		report.expect ( graph && graph->width >= MACHINE_MARGIN + MACHINE_BOX_WIDTH, "where the graph still has room for a whole state" );
		shell.font = &font;

	}

	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	last = shell_node ( shell, gui::node_kind::TEXT, "otherwise" );

	if ( report.expect ( last != nullptr, "the last choice is still listed" ) ) {

		x = last->x + last->width * 0.5f;
		y = last->y + last->height * 0.5f;
		machining_pointer ( shell, x, y, false, false );
		machining_pointer ( shell, x, y, true, false );
		machining_pointer ( shell, x, y, false, false );
		report.expect ( shell.machine.point == 1, "and a click anywhere on it picks it" );

	}

	figures_bench_close ( made );

}

void tests::choices_tests ( suite& into ) {

	into.add ( "clip_choices_play_the_first_that_holds", clip_choices_play_the_first_that_holds );
	into.add ( "clip_choices_stay_until_the_state_is_left", clip_choices_stay_until_the_state_is_left );
	into.add ( "clip_choices_rewind_and_are_sent", clip_choices_rewind_and_are_sent );
	into.add ( "clip_choices_read_write_and_refuse", clip_choices_read_write_and_refuse );
	into.add ( "clip_choice_actions_edit_the_file_and_undo", clip_choice_actions_edit_the_file_and_undo );
	into.add ( "state_machine_view_edits_clip_choices", state_machine_view_edits_clip_choices );

}