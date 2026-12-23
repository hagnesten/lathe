#include "tests/composing_tests/composing_tests.h"
#include "tests/rehearsing_tests/rehearsing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/wiring_tests/wiring_tests.h"
#include "animation/skeletal/poses/poses.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "workshop/composing/composing.h"
#include "workshop/journal/journal.h"
#include "workshop/views/composing/composing.h"
#include "workshop/views/wiring/wiring.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::composing_machine =
	"{ \"parameters\": [ { \"name\": \"aim\", \"value\": 0 }, { \"name\": \"which\", \"value\": 0 } ], "
	"\"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ] } ], \"result\": \"Pick\", \"poses\": [ "
	"{ \"name\": \"Pick\", \"kind\": \"among\", \"inputs\": { \"first\": \"Base\", \"second\": \"Hold\", \"third\": \"Turned\" }, \"parameter\": \"which\" }, "
	"{ \"name\": \"Base\", \"kind\": \"layer\", \"layer\": \"Base\" }, "
	"{ \"name\": \"Hold\", \"kind\": \"clip\", \"clip\": \"Aim\", \"amount\": 0.25 }, "
	"{ \"name\": \"Turned\", \"kind\": \"mirror\", \"inputs\": { \"pose\": \"Hold\" } }, "
	"{ \"name\": \"Twice\", \"kind\": \"mirror\", \"inputs\": { \"pose\": \"Turned\" } }, "
	"{ \"name\": \"Change\", \"kind\": \"difference\", \"inputs\": { \"pose\": \"Hold\", \"without\": \"Base\" } }, "
	"{ \"name\": \"Back\", \"kind\": \"add\", \"inputs\": { \"pose\": \"Base\", \"added\": \"Change\" } }, "
	"{ \"name\": \"Upper\", \"kind\": \"blend\", \"inputs\": { \"from\": \"Base\", \"to\": \"Hold\" }, \"parameter\": \"aim\", \"mask\": [ \"Spine\" ] }, "
	"{ \"name\": \"Still\", \"kind\": \"rest\" } ] }";

bool tests::composing_shown ( const animation::shelf_model& model, animation::machine& made, const char* pose, const animation::animator_input& input, animation::pose& out ) {

	animation::animator_run run;
	animation::animator_scratch scratch;

	made.result = animation::composing_find ( made, pose );

	if ( made.result < 0 )
		return false;

	animation::animators_reset ( made, run );
	animation::composing_pose ( model, made, input, run, scratch, out );

	return out.locals.count ( ) == model.rest.locals.count ( );

}

bool tests::composing_same ( const animation::pose& a, const animation::pose& b ) {

	return a.locals.count ( ) == b.locals.count ( ) && stock::bytes_equal ( a.locals.data ( ), b.locals.data ( ), static_cast < int64_t > ( a.locals.count ( ) ) * SKELETONS_TRANSFORM_BYTES );

}

float tests::composing_turned ( const animation::pose& a, const animation::pose& b ) {

	float most = 0.0f;

	for ( int32_t j = 0; j < a.locals.count ( ) && j < b.locals.count ( ); j++ )
		most = stock::max ( most, animator_turn_gap ( a.locals [ j ].rotation, b.locals [ j ].rotation ) );

	return most;

}

bool tests::composing_refused ( const char* poses, const char* says ) {

	animation::machine made;
	stock::text why;
	stock::text file = stock::writer ( ).add ( "{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ] } ], " ).add ( poses ).add ( " }" ).take ( );

	return !animation::machines_read ( file.get ( ), file.size ( ), made, why ) && why.find ( says ) >= 0;

}

void tests::pose_graphs_wired_from_layers_pose_the_same ( check& report ) {

	animation::machine made;
	animation::pose layered;
	animation::pose wired;
	stock::text why;
	stock::text file ( animator_layered_machine );

	if ( !report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.get ( ) ) )
		return;

	workshop::composing_from_layers ( made );
	report.expect ( made.nodes.count ( ) == 3 && made.result == 2 && made.nodes [ 2 ].kind == animation::pose_kind::BLEND && made.nodes [ 2 ].mask.count ( ) == 1, "two layers become two poses and the blend that joins them, on the joints of the second" );
	animation::machines_write ( made, file );

	const char* files [ 2 ] = { animator_layered_machine, file.get ( ) };
	animation::pose* poses [ 2 ] = { &layered, &wired };

	for ( int32_t i = 0; i < 2; i++ ) {

		animator_stage stage;

		if ( animator_stage_open ( report, stage, files [ i ], nullptr ) ) {

			animator_set ( stage, "aim", 0.6f );
			animator_ticks ( stage, 20 );
			animator_pose ( stage, *poses [ i ] );

		}

		animator_stage_close ( stage );

	}

	report.expect ( layered.locals.count ( ) > 0 && composing_same ( layered, wired ), "and the character stands the same to the last bit" );

}

void tests::pose_graphs_blend_add_pick_and_mirror ( check& report ) {

	animator_stage stage;
	animation::machine made;
	animation::animator_input input;
	animation::pose base;
	animation::pose hold;
	animation::pose turned;
	animation::pose shown;
	stock::text why;
	stock::text file ( composing_machine );

	if ( !animator_stage_open ( report, stage, nullptr, "Idle" ) || !report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.get ( ) ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::shelf_model& model = *stage.model;
	uint32_t aim = animation::machines_key ( "aim" );
	uint32_t which = animation::machines_key ( "which" );

	animator_expected ( model, "Aim", 0.25f, shown );
	report.expect ( composing_shown ( model, made, "Base", input, base ) && composing_shown ( model, made, "Hold", input, hold ) && composing_turned ( hold, shown ) < 0.002f && composing_turned ( base, hold ) > 0.1f, "a clip pose holds its clip at the second it is given" );
	report.expect ( composing_shown ( model, made, "Turned", input, turned ) && composing_turned ( hold, turned ) > 0.1f && composing_shown ( model, made, "Twice", input, shown ) && composing_turned ( hold, shown ) < 0.002f, "mirrored it is another pose, mirrored twice the same" );
	report.expect ( composing_shown ( model, made, "Back", input, shown ) && composing_turned ( hold, shown ) < 0.002f, "the difference of two poses added to the second gives the first" );
	report.expect ( composing_shown ( model, made, "Still", input, shown ) && composing_same ( model.rest, shown ), "rest is the model at rest" );

	animation::pose expected;
	stock::list < float > mask;

	animation::animators_value_set ( input, aim, 0.5f );
	animation::poses_copy ( base, expected );
	animation::poses_mask ( model.bones, made.nodes [ animation::composing_find ( made, "Upper" ) ].mask, mask );
	animation::poses_blend ( expected, hold, 0.5f, &mask );
	report.expect ( composing_shown ( model, made, "Upper", input, shown ) && composing_same ( expected, shown ) && composing_turned ( base, shown ) > 0.1f, "a blend goes as far as its parameter says, on its joints" );

	const float values [ 4 ] = { 0.0f, 1.0f, 2.0f, 9.0f };
	const animation::pose* picks [ 4 ] = { &base, &hold, &turned, &turned };

	for ( int32_t i = 0; i < 4; i++ ) {

		animation::animators_value_set ( input, which, values [ i ] );
		report.expect ( composing_shown ( model, made, "Pick", input, shown ) && composing_same ( *picks [ i ], shown ), stock::writer ( ).add ( "at " ).real ( values [ i ] ).add ( " an among shows its pose of that number, the last past the end" ).get ( ) );

	}

	animation::animators_value_set ( input, which, 1.5f );
	animation::poses_copy ( hold, expected );
	animation::poses_blend ( expected, turned, 0.5f, nullptr );
	report.expect ( composing_shown ( model, made, "Pick", input, shown ) && composing_same ( expected, shown ), "and halfway between two it blends them" );
	animation::animators_value_set ( input, which, stock::float_nan );
	report.expect ( composing_shown ( model, made, "Pick", input, shown ) && composing_same ( base, shown ), "a parameter that is no number shows the pose of the machine's own value" );
	animator_stage_close ( stage );

}

void tests::pose_graphs_work_out_only_what_shows ( check& report ) {

	animation::machine made;
	animation::animator_input input;
	stock::text why;
	stock::text file ( composing_machine );

	if ( !report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.get ( ) ) )
		return;

	const float values [ 3 ] = { 0.0f, 0.5f, 2.0f };
	const int32_t counts [ 3 ] = { 2, 3, 3 };

	for ( int32_t i = 0; i < 3; i++ ) {

		uint8_t needed [ MACHINES_POSES_MOST ] = { };
		int32_t count = 0;

		animation::animators_value_set ( input, animation::machines_key ( "which" ), values [ i ] );
		animation::composing_needs ( made, input, needed );

		for ( uint8_t one : needed )
			count += one;

		report.expect ( count == counts [ i ], stock::writer ( ).add ( "with " ).real ( values [ i ] ).add ( " picked, " ).number ( count ).add ( " of 9 poses are worked out" ).get ( ) );

	}

}

void tests::pose_graphs_read_write_and_refuse ( check& report ) {

	animation::machine made;
	animation::machine again;
	stock::text why;
	stock::text first;
	stock::text second;
	stock::text file ( composing_machine );

	if ( !report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.get ( ) ) )
		return;

	animation::machines_write ( made, first );

	bool read = animation::machines_read ( first.get ( ), first.size ( ), again, why );

	report.expect ( read && again.nodes.count ( ) == 9 && again.nodes [ again.result ].name == "Pick", "a graph is written and read back" );
	animation::machines_write ( again, second );
	report.expect ( first == second, "to the same file" );

	bool ordered = true;

	for ( int32_t n = 0; n < made.nodes.count ( ); n++ )
		for ( int32_t from : made.nodes [ n ].inputs )
			ordered = ordered && from < n;

	report.expect ( ordered, "every pose comes after those it is made from, whatever the order in the file" );
	report.expect ( composing_refused ( "\"poses\": [ { \"name\": \"A\", \"kind\": \"mirror\", \"inputs\": { \"pose\": \"B\" } }, { \"name\": \"B\", \"kind\": \"mirror\", \"inputs\": { \"pose\": \"A\" } } ]", "circle" ), "poses cannot go around in a circle" );
	report.expect ( composing_refused ( "\"poses\": [ { \"name\": \"A\", \"kind\": \"mirror\", \"inputs\": { \"pose\": \"B\" } } ]", "takes B" ), "nor be made from one that is not there" );
	report.expect ( composing_refused ( "\"result\": \"B\", \"poses\": [ { \"name\": \"A\", \"kind\": \"rest\" } ]", "shows pose B" ), "nor show one that is not there" );
	report.expect ( composing_refused ( "\"poses\": [ { \"name\": \"A\", \"kind\": \"layer\", \"layer\": \"Top\" } ]", "names a layer" ), "nor play a layer that is not there" );
	report.expect ( composing_refused ( "\"poses\": [ { \"name\": \"A\", \"kind\": \"rest\" }, { \"name\": \"A\", \"kind\": \"rest\" } ]", "two poses are named A" ), "and two cannot share a name" );

}

void tests::pose_graph_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	figures_act ( made, stock::writer ( ).add ( "machine_create path=hero.machine id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=spare" );
	figures_act ( made, "machine_parameter_add path=hero.machine name=aim" );
	figures_act ( made, "machine_layer_add path=hero.machine name=Upper clip=Aim mask=Spine weight_parameter=aim" );

	stock::text before = machining_file ( made );
	int32_t steps = made.bench.doc.at;

	bool started = figures_act ( made, "machine_poses_start path=hero.machine" ).fine;
	const animation::machine* kept = machining_kept ( );

	if ( !report.expect ( started && kept && kept->nodes.count ( ) == 3 && kept->result == 2 && kept->nodes [ 2 ].name == "With Upper" && kept->nodes [ 2 ].parameter == 1, "Wire poses gives a pose for each layer and what joins them" ) ) {

		figures_bench_close ( made );

		return;

	}

	report.expect ( !figures_act ( made, "machine_poses_start path=hero.machine" ).fine, "a second time there is nothing to wire" );

	bool added = figures_act ( made, "machine_pose_add path=hero.machine name=Turned kind=mirror" ).fine;
	bool joined = figures_act ( made, "machine_pose_set path=hero.machine pose=Turned input=pose value=\"With Upper\" shown=true" ).fine;

	kept = machining_kept ( );
	report.expect ( added && joined && kept->nodes [ kept->result ].name == "Turned" && kept->nodes [ kept->nodes [ kept->result ].inputs [ 0 ] ].name == "With Upper", "a mirror is added, connected and shown" );

	workshop::action_result circle = figures_act ( made, "machine_pose_set path=hero.machine pose=\"With Upper\" input=from value=Turned" );

	report.expect ( !circle.fine && circle.message.find ( "circle" ) >= 0, "a circle is refused with the reason" );
	report.expect ( !figures_act ( made, "machine_pose_set path=hero.machine pose=Turned input=added value=Base" ).fine, "and so is an input the pose does not have" );
	report.expect ( !figures_act ( made, "machine_pose_remove path=hero.machine pose=Turned" ).fine, "the pose that shows is kept" );
	report.expect ( !figures_act ( made, "machine_parameter_remove path=hero.machine name=aim" ).fine, "a parameter a pose reads cannot be removed" );
	figures_act ( made, "machine_parameter_remove path=hero.machine name=spare" );
	kept = machining_kept ( );
	report.expect ( kept->nodes [ animation::composing_find ( *kept, "With Upper" ) ].parameter == 0, "and it is followed when one before it goes" );
	figures_act ( made, "machine_layer_remove path=hero.machine layer=Base" );
	kept = machining_kept ( );
	report.expect ( kept->layers.count ( ) == 1 && kept->nodes [ animation::composing_find ( *kept, "Base" ) ].layer == MACHINES_NONE && kept->nodes [ animation::composing_find ( *kept, "Upper" ) ].layer == 0, "without its layer a pose plays none, and the others keep theirs" );
	figures_act ( made, "machine_pose_remove path=hero.machine pose=Base" );
	kept = machining_kept ( );
	report.expect ( kept->nodes.count ( ) == 3 && kept->nodes [ animation::composing_find ( *kept, "With Upper" ) ].inputs [ 0 ] == MACHINES_NONE, "removing a pose leaves the input it fed open" );
	report.expect ( figures_act ( made, "machine_poses_stop path=hero.machine" ).fine && machining_kept ( )->nodes.empty ( ) && machining_kept ( )->result == MACHINES_NONE, "and the graph can be dropped" );

	while ( made.bench.doc.at > steps && workshop::journal_undo ( made.bench.doc ) )
		continue;

	report.expect ( machining_file ( made ) == before, "undoing every step gives the file back" );
	figures_bench_close ( made );

}

void tests::pose_graph_view_connects_and_moves_poses ( check& report ) {

	rehearsing_bench bench;
	workshop::shell& shell = bench.shell;

	if ( !rehearsing_bench_open ( report, bench ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::shell_act ( shell, "machine_parameter_remove path=hero.machine name=jump" );
	workshop::shell_act ( shell, "machine_layer_add path=hero.machine name=Upper clip=Aim mask=Spine weight_parameter=pace" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Poses" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Wire poses" );
	workshop::shell_act ( shell, "machine_pose_add path=hero.machine name=Turned kind=mirror x=600 y=0" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* view = rehearsing_view ( shell, workshop::views_composing_draw );

	if ( !report.expect ( view && machining_kept ( )->nodes.count ( ) == 4, "Poses shows the graph, and Wire poses fills it from the layers" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	const float x = view->x;
	const float y = view->y;
	float from [ 2 ] = { };
	float to [ 2 ] = { };
	const animation::machine* kept = machining_kept ( );
	int32_t turned = animation::composing_find ( *kept, "Turned" );

	workshop::views_composing_pin ( shell, *kept, { animation::composing_find ( *kept, "With Upper" ), -1, true }, x, y, from );
	workshop::views_composing_pin ( shell, *kept, { turned, 0, false }, x, y, to );
	wiring_drag ( shell, from, to );
	kept = machining_kept ( );
	turned = animation::composing_find ( *kept, "Turned" );
	report.expect ( kept->nodes [ turned ].inputs [ 0 ] == animation::composing_find ( *kept, "With Upper" ), "dragging from one pose to an input of another connects them" );
	workshop::views_composing_pin ( shell, *kept, { turned, -1, true }, x, y, from );
	workshop::views_composing_pin ( shell, *kept, { kept->nodes.count ( ), 0, false }, x, y, to );
	wiring_drag ( shell, from, to );
	kept = machining_kept ( );
	report.expect ( kept->nodes [ kept->result ].name == "Turned", "and dragging one to the character shows it" );

	float box [ 4 ] = { };

	workshop::views_composing_box ( shell, *kept, animation::composing_find ( *kept, "Upper" ), x, y, box );
	from [ 0 ] = box [ 0 ] + box [ 2 ] * 0.5f;
	from [ 1 ] = box [ 1 ] + RIG_BOX_TITLE * 0.5f;
	to [ 0 ] = from [ 0 ] + 50.0f;
	to [ 1 ] = from [ 1 ] + 30.0f;

	float across = kept->nodes [ animation::composing_find ( *kept, "Upper" ) ].place [ 0 ];

	wiring_drag ( shell, from, to );
	kept = machining_kept ( );
	report.expect ( kept->nodes [ animation::composing_find ( *kept, "Upper" ) ].place [ 0 ] == across + 50.0f && shell.machine.pose == "Upper", "dragging a box moves it and picks it" );
	workshop::shell_act ( shell, "machine_edit path=hero.machine pose=\"With Upper\"" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::FIELD, "With Upper" ) && shell_node ( shell, gui::node_kind::FIELD, "Spine" ) && shell_node ( shell, gui::node_kind::BUTTON, "Show this" ), "the side edits the picked pose" );
	shell_click ( shell, gui::node_kind::BUTTON, "Show this" );
	kept = machining_kept ( );
	report.expect ( kept->nodes [ kept->result ].name == "With Upper", "and Show this makes it the one that shows" );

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
		shell.font = &bench.font;

	}

	figures_bench_close ( bench.made );

}

void tests::composing_tests ( suite& into ) {

	into.add ( "pose_graphs_wired_from_layers_pose_the_same", pose_graphs_wired_from_layers_pose_the_same );
	into.add ( "pose_graphs_blend_add_pick_and_mirror", pose_graphs_blend_add_pick_and_mirror );
	into.add ( "pose_graphs_work_out_only_what_shows", pose_graphs_work_out_only_what_shows );
	into.add ( "pose_graphs_read_write_and_refuse", pose_graphs_read_write_and_refuse );
	into.add ( "pose_graph_actions_edit_the_file_and_undo", pose_graph_actions_edit_the_file_and_undo );
	into.add ( "pose_graph_view_connects_and_moves_poses", pose_graph_view_connects_and_moves_poses );

}