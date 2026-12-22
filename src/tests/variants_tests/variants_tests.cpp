#include "tests/variants_tests/variants_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "workshop/figures/figures.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constexpr const char* const tests::variants_base =
	"{ \"parameters\": [ { \"name\": \"speed\", \"value\": 1 } ], \"root\": \"Hips\", \"layers\": [ { \"name\": \"Base\", \"start\": \"Move\", \"states\": [ "
	"{ \"name\": \"Idle\", \"clip\": \"Idle\" }, { \"name\": \"Move\", \"clip\": \"Walk\" } ], \"transitions\": [ "
	"{ \"from\": \"Move\", \"to\": \"Idle\", \"when\": [ { \"parameter\": \"speed\", \"test\": \"below\", \"value\": 0.5 } ] } ] } ], "
	"\"events\": [ { \"clip\": \"Walk\", \"time\": 0.5, \"name\": \"step\" }, { \"clip\": \"Idle\", \"time\": 0.1, \"name\": \"breath\" } ] }";

constexpr const char* const tests::variants_arms =
	"{ \"parameters\": [ { \"name\": \"tired\", \"value\": 0 }, { \"name\": \"speed\", \"value\": 9 } ], \"layers\": [ { \"name\": \"Arms\", \"states\": [ "
	"{ \"name\": \"Ready\", \"clip\": \"Aim\" }, { \"name\": \"Down\", \"clip\": \"Idle\", \"speed_parameter\": \"speed\" } ], \"transitions\": [ "
	"{ \"from\": \"Ready\", \"to\": \"Down\", \"when\": [ { \"parameter\": \"tired\", \"test\": \"above\", \"value\": 0.5 } ], \"blend\": 0 } ] } ], "
	"\"events\": [ { \"clip\": \"Aim\", \"time\": 0.1, \"name\": \"click\" }, { \"clip\": \"Run\", \"time\": 0.1, \"name\": \"pant\" } ] }";

void tests::variants_file ( const stock::text& root, const char* name, const char* words ) {

	stock::text all ( words );

	os::file_replace ( stock::path_join ( root, name ), all.get ( ), all.size ( ) );

}

stock::text tests::variants_read ( const stock::text& root, const char* name ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( root, name ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

const animation::machine* tests::variants_kept ( const char* path ) {

	const animation::shelf_machine* kept = animation::shelf_machine_find ( path );

	return kept && !kept->failed ? &kept->made : nullptr;

}

void tests::machines_share_states_and_swap_clips ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, "{ \"from\": \"base.machine\", \"clips\": [ { \"clip\": \"Walk\", \"to\": \"Run\" } ], \"events\": [ { \"clip\": \"Run\", \"time\": 0.2, \"name\": \"thud\" } ] }", nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	variants_file ( stage.root, "base.machine", variants_base );

	const animation::machine* base = variants_kept ( "base.machine" );
	const animation::machine* made = variants_kept ( "hero.machine" );

	if ( !report.expect ( base && made && made->layers.count ( ) == 1, "a machine made from another reads with its layer" ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::machine_layer& layer = made->layers [ 0 ];

	report.expect ( layer.states.count ( ) == 2 && layer.start == 1 && layer.transitions.count ( ) == 1 && made->parameters.count ( ) == 1 && made->root == "Hips", "it has the other's states, start, transitions, parameters and root" );
	report.expect ( layer.states [ 1 ].points [ 0 ].clip == "Run" && layer.states [ 0 ].points [ 0 ].clip == "Idle" && base->layers [ 0 ].states [ 1 ].points [ 0 ].clip == "Walk", "Move plays Run in it and still Walk in the other" );
	report.expect ( made->own_events == 1 && made->events.count ( ) == 2 && made->events [ 0 ].name == "thud" && made->events [ 1 ].name == "breath", "the swapped clip has the events given here, and the others keep theirs" );
	animator_ticks ( stage, 9 );

	animation::pose posed;
	animation::pose expected;

	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Run", 9.0f * static_cast < float > ( ANIMATOR_TEST_STEP ), expected );
	report.expect ( animator_turn_gap ( posed.locals [ FIGURE_THIGH_L ].rotation, expected.locals [ FIGURE_THIGH_L ].rotation ) < 0.0001f, "a character with it runs" );
	animator_ticks ( stage, 6 );
	report.expect ( stage.heard == 1 && stage.last_key == animation::machines_key ( "thud" ), "and its run sends the event given here" );
	animator_set ( stage, "speed", 0.0f );
	animator_ticks ( stage, 1 );

	animation::animator_layer now;

	animator_layer ( stage, 0, now );
	report.expect ( now.state == 0, "the other's transitions run it" );
	animator_stage_close ( stage );

}

void tests::layers_are_taken_from_another_machine ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage,
		"{ \"parameters\": [ { \"name\": \"speed\", \"value\": 2 } ], \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Move\", \"clip\": \"Walk\" } ] }, "
		"{ \"name\": \"Upper\", \"mask\": [ \"Spine\" ], \"weight\": 0.5, \"from\": \"arms.machine\" } ] }", nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	variants_file ( stage.root, "arms.machine", variants_arms );

	const animation::machine* made = variants_kept ( "hero.machine" );

	if ( !report.expect ( made && made->layers.count ( ) == 2 && made->layers [ 1 ].states.count ( ) == 2, "a layer takes the states of another machine" ) ) {

		animator_stage_close ( stage );

		return;

	}

	const animation::machine_layer& upper = made->layers [ 1 ];

	report.expect ( upper.name == "Upper" && upper.weight == 0.5f && upper.mask.count ( ) == 1, "it keeps its own name, weight and mask" );
	report.expect ( made->parameters.count ( ) == 2 && made->parameters [ 0 ].value == 2.0f && made->parameters [ 1 ].name == "tired", "parameters of one name are one, starting as this machine says, and the rest are added" );
	report.expect ( upper.states [ 1 ].speed_parameter == 0 && upper.transitions [ 0 ].conditions [ 0 ].parameter == 1, "its states and conditions read them where they are here" );
	report.expect ( made->events.count ( ) == 1 && made->events [ 0 ].name == "click" && made->own_events == 0, "it brings the events of the clips it plays" );
	animator_ticks ( stage, 2 );
	animator_set ( stage, "tired", 1.0f );
	animator_ticks ( stage, 1 );

	animation::animator_layer now;

	animator_layer ( stage, 1, now );
	report.expect ( now.state == 1, "setting the added parameter moves the taken layer to its next state" );
	animator_stage_close ( stage );

}

void tests::shared_machines_follow_their_source ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, "{ \"from\": \"middle.machine\", \"clips\": [ { \"clip\": \"Idle\", \"to\": \"Aim\" } ] }", nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	variants_file ( stage.root, "middle.machine", "{ \"from\": \"base.machine\", \"clips\": [ { \"clip\": \"Walk\", \"to\": \"Run\" } ] }" );
	variants_file ( stage.root, "base.machine", variants_base );

	const animation::machine* made = variants_kept ( "hero.machine" );
	uint64_t before = made ? made->stamp : 0;

	report.expect ( made && made->layers [ 0 ].states [ 0 ].points [ 0 ].clip == "Aim" && made->layers [ 0 ].states [ 1 ].points [ 0 ].clip == "Run", "a machine made from one made from a third has the swaps of both" );
	report.expect ( !animation::shelf_refresh ( "base.machine" ), "nothing is read again while the third is as it was" );
	variants_file ( stage.root, "base.machine", variants_arms );
	report.expect ( animation::shelf_refresh ( "base.machine" ), "a change to the third is noticed" );
	made = variants_kept ( "hero.machine" );
	report.expect ( made && made->layers [ 0 ].name == "Arms" && made->stamp != before, "and reaches the first, whose characters start over" );
	animator_stage_close ( stage );

}

void tests::shared_machines_refuse_what_cannot_be ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, "{ \"from\": \"other.machine\" }", nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	variants_file ( stage.root, "other.machine", "{ \"from\": \"hero.machine\" }" );
	variants_file ( stage.root, "ring.machine", "{ \"layers\": [ { \"name\": \"A\", \"from\": \"ring.machine\" }, { \"name\": \"B\", \"from\": \"ring.machine\" } ] }" );
	variants_file ( stage.root, "lost.machine", "{ \"from\": \"nowhere.machine\" }" );
	variants_file ( stage.root, "both.machine", "{ \"from\": \"base.machine\", \"layers\": [ { \"name\": \"A\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ] } ] }" );
	variants_file ( stage.root, "twice.machine", "{ \"from\": \"base.machine\", \"clips\": [ { \"clip\": \"Walk\", \"to\": \"Run\" }, { \"clip\": \"Walk\", \"to\": \"Aim\" } ] }" );
	variants_file ( stage.root, "kinds.machine", "{ \"parameters\": [ { \"name\": \"tired\", \"kind\": \"trigger\" } ], \"layers\": [ { \"name\": \"A\", \"from\": \"arms.machine\" } ] }" );
	variants_file ( stage.root, "base.machine", variants_base );
	variants_file ( stage.root, "arms.machine", variants_arms );

	const char* paths [ 7 ] = { "hero.machine", "ring.machine", "lost.machine", "both.machine", "twice.machine", "kinds.machine", "none.machine" };
	const char* said [ 7 ] = { "in a circle", "in a circle", "cannot read", "takes its states from", "swapped twice", "a number in one machine", "cannot read" };

	for ( int32_t i = 0; i < 7; i++ ) {

		const animation::shelf_machine* kept = animation::shelf_machine_find ( paths [ i ] );

		report.expect ( kept && kept->failed && kept->problem.find ( said [ i ] ) >= 0, stock::writer ( ).add ( paths [ i ] ).add ( " is refused: " ).add ( kept ? kept->problem.get ( ) : "nothing" ).get ( ) );

	}

	animator_stage_close ( stage );

}

void tests::swapped_clips_are_written_and_undone ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	variants_file ( made.root, "base.machine", variants_base );
	variants_file ( made.root, "arms.machine", variants_arms );

	workshop::action_result created = figures_act ( made, stock::writer ( ).add ( "machine_create path=guard.machine from=base.machine id=@" ).natural ( made.hero ).get ( ) );
	stock::text swap = stock::writer ( ).add ( "machine_clip_swap path=guard.machine clip=Walk to=Run id=@" ).natural ( made.hero ).take ( );
	stock::text before = variants_read ( made.root, "guard.machine" );
	workshop::action_result swapped = figures_act ( made, swap.get ( ) );
	const animation::machine* kept = variants_kept ( "guard.machine" );

	report.expect ( created.fine, created.message.get ( ) );
	report.expect ( swapped.fine && kept && kept->layers [ 0 ].states [ 1 ].points [ 0 ].clip == "Run", swapped.message.get ( ) );
	report.expect ( kept && kept->events.count ( ) == 2 && kept->events [ 0 ].clip == "Run" && stock::abs ( kept->events [ 0 ].time - 0.5f * FIGURE_RUN_LENGTH / FIGURE_WALK_LENGTH ) < 0.0001f, "the walk's step is carried over to the same share of the run" );
	report.expect ( figures_act ( made, "machine_event_set path=guard.machine index=0 time=0.1" ).fine && !figures_act ( made, "machine_event_set path=guard.machine index=1 time=0.1" ).fine, "it can be moved here, and the other machine's own cannot" );
	report.expect ( figures_act ( made, "machine_clip_swap path=guard.machine clip=Walk" ).fine && variants_read ( made.root, "guard.machine" ) == before, "without a clip to play the other's is back, and nothing is left of the swap" );

	const char* refused [ 6 ] = {
		"machine_clip_swap path=guard.machine clip=Jump to=Run",
		"machine_clip_swap path=base.machine clip=Walk to=Run",
		"machine_state_add path=guard.machine name=Jump clip=Jump",
		"machine_parameter_add path=guard.machine name=heat",
		"machine_create path=guard.machine from=guard.machine",
		"machine_layer_add path=base.machine name=Upper"
	};
	int32_t stopped = 0;

	for ( const char* line : refused )
		stopped += figures_act ( made, line ).fine ? 0 : 1;

	report.same ( stopped, 6, "clips it does not play, machines with their own states, and changes to states that are not its own are refused" );
	report.expect ( variants_read ( made.root, "guard.machine" ) == before, "and leave the file as it was" );

	stock::text whole = variants_read ( made.root, "base.machine" );
	workshop::action_result taken = figures_act ( made, "machine_layer_add path=base.machine name=Upper from=arms.machine mask=Spine" );

	kept = variants_kept ( "guard.machine" );
	report.expect ( taken.fine && kept && kept->layers.count ( ) == 2 && kept->layers [ 1 ].states.count ( ) == 2, taken.fine ? "a layer taken from a third machine reaches the one made from it" : taken.message.get ( ) );
	report.expect ( !figures_act ( made, "machine_state_add path=base.machine layer=Upper name=Jump clip=Jump" ).fine, "states are not added to a taken layer" );
	report.expect ( workshop::journal_undo ( made.bench.doc ) && variants_read ( made.root, "base.machine" ) == whole, "undo puts the file back" );
	figures_bench_close ( made );

}

void tests::variants_tests ( suite& into ) {

	into.add ( "machines_share_states_and_swap_clips", machines_share_states_and_swap_clips );
	into.add ( "layers_are_taken_from_another_machine", layers_are_taken_from_another_machine );
	into.add ( "shared_machines_follow_their_source", shared_machines_follow_their_source );
	into.add ( "shared_machines_refuse_what_cannot_be", shared_machines_refuse_what_cannot_be );
	into.add ( "swapped_clips_are_written_and_undone", swapped_clips_are_written_and_undone );

}