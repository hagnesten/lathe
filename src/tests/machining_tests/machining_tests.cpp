#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/cues/cues.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/spread/spread.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/machining/machining.h"
#include "animation/skeletal/poses/poses.h"
#include "animation/skeletal/shelf/shelf.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text tests::machining_file ( const figures_bench& made ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::path_join ( made.root, "hero.machine" ), bytes ) != os::file_error::NONE )
		return stock::text ( );

	return stock::text ( stock::writer ( ).add ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ).get ( ) );

}

const animation::machine* tests::machining_kept ( ) {

	const animation::shelf_machine* kept = animation::shelf_machine_find ( "hero.machine" );

	return kept && !kept->failed ? &kept->made : nullptr;

}

void tests::machining_pointer ( workshop::shell& made, float x, float y, bool down, bool shift ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;
	pointer.shift = shift;
	workshop::shell_frame ( made, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, pointer );

}

const gui::node* tests::machining_view ( const workshop::shell& made ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_machine_draw )
			return &one;

	return nullptr;

}

void tests::machine_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::writer create;

	create.add ( "machine_create path=hero.machine id=@" ).natural ( made.hero );

	if ( !report.expect ( figures_act ( made, create.get ( ) ).fine, "a machine with a state for each clip is written" ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::text before = machining_file ( made );
	int32_t start = made.bench.doc.at;
	const char* lines [ 12 ] = {
		"machine_parameter_add path=hero.machine name=speed value=1",
		"machine_state_add path=hero.machine name=Move clip=Walk x=100 y=200",
		"machine_point_add path=hero.machine state=Move clip=Run x=4",
		"machine_state_set path=hero.machine state=Move blend_x=speed speed=1.5 loop=false",
		"machine_transition_add path=hero.machine from=Idle to=Move when=\"speed above 0.5\" blend=0.3",
		"machine_parameter_add path=hero.machine name=dead kind=trigger",
		"machine_transition_add path=hero.machine from=any to=Die when=dead exit=0.5",
		"machine_transition_set path=hero.machine index=0 when=\"speed above 1, dead unset\" sync=true",
		"machine_layer_add path=hero.machine name=Upper clip=Aim mask=Spine additive=true",
		"machine_layer_set path=hero.machine layer=Upper weight=0.5",
		"machine_start path=hero.machine state=Walk",
		"machine_parameter_set path=hero.machine name=speed rename=pace value=2"
	};
	int32_t fine = 0;
	stock::text failed;

	for ( const char* line : lines ) {

		workshop::action_result done = figures_act ( made, line );

		fine += done.fine ? 1 : 0;

		if ( !done.fine && failed.empty ( ) )
			failed = stock::text ( stock::writer ( ).add ( line ).add ( ": " ).add ( done.message ).get ( ) );

	}

	report.expect ( fine == 12 && made.bench.doc.at == start + 12, failed.empty ( ) ? "twelve machine edits each run as one step" : failed.get ( ) );

	const animation::machine* kept = machining_kept ( );

	if ( !report.expect ( kept && kept->layers.count ( ) == 2, "the machine reads back with two layers" ) ) {

		figures_bench_close ( made );

		return;

	}

	const animation::machine_layer& base = kept->layers [ 0 ];
	int32_t move = animation::machines_state_find ( base, "Move" );
	int32_t pace = animation::machines_parameter_find ( *kept, "pace" );
	int32_t dead = animation::machines_parameter_find ( *kept, "dead" );
	int32_t die = animation::machines_state_find ( base, "Die" );

	report.expect ( move == 8 && base.states [ move ].points.count ( ) == 2 && base.states [ move ].x == pace && base.states [ move ].speed == 1.5f && !base.states [ move ].loop && base.states [ move ].place [ 0 ] == 100.0f && base.states [ move ].place [ 1 ] == 200.0f, "the Move state blends Walk and Run by pace at 1.5 times speed, once, where it was put" );
	report.expect ( base.start == animation::machines_state_find ( base, "Walk" ) && pace == 0 && kept->parameters [ pace ].value == 2.0f && dead == 1 && kept->parameters [ dead ].kind == animation::machine_value::TRIGGER, "the layer starts in Walk, speed is renamed pace starting at 2, and dead is a trigger" );
	report.expect ( base.transitions.count ( ) == 2 && base.transitions [ 0 ].from == 0 && base.transitions [ 0 ].to == move && base.transitions [ 0 ].conditions.count ( ) == 2 && base.transitions [ 0 ].conditions [ 0 ].test == animation::machine_test::ABOVE && base.transitions [ 0 ].conditions [ 0 ].value == 1.0f && base.transitions [ 0 ].conditions [ 1 ].test == animation::machine_test::UNSET && base.transitions [ 0 ].sync && base.transitions [ 0 ].blend == 0.3f, "Idle goes to Move when pace is above 1 and dead is unset, in step, over 0.3 s" );
	report.expect ( base.transitions [ 1 ].from == MACHINES_ANY && base.transitions [ 1 ].to == die && base.transitions [ 1 ].conditions.count ( ) == 1 && base.transitions [ 1 ].conditions [ 0 ].test == animation::machine_test::SET && base.transitions [ 1 ].exit == 0.5f, "from anywhere it goes to Die when dead is set, at half its cycle" );
	report.expect ( kept->layers [ 1 ].name == "Upper" && kept->layers [ 1 ].mask.count ( ) == 1 && kept->layers [ 1 ].mask [ 0 ] == "Spine" && kept->layers [ 1 ].additive && kept->layers [ 1 ].weight == 0.5f, "the Upper layer adds over the spine at half weight" );

	workshop::action_result removed = figures_act ( made, "machine_state_remove path=hero.machine state=Idle" );

	kept = machining_kept ( );
	report.expect ( removed.fine && kept && kept->layers [ 0 ].states.count ( ) == 8 && kept->layers [ 0 ].transitions.count ( ) == 1 && kept->layers [ 0 ].transitions [ 0 ].to == die - 1 && kept->layers [ 0 ].start == 0, "removing Idle drops its transition and keeps the others pointing at the same states" );

	stock::text after = machining_file ( made );
	int32_t undone = 0;

	while ( made.bench.doc.at > start && figures_act ( made, "edit_undo" ).fine )
		undone++;

	kept = machining_kept ( );
	report.expect ( undone == 13 && machining_file ( made ) == before && kept && kept->layers.count ( ) == 1 && kept->layers [ 0 ].states.count ( ) == 8 && kept->parameters.empty ( ), "undoing the thirteen steps puts the file back byte for byte, and the animators read it fresh" );

	int32_t redone = 0;

	while ( figures_act ( made, "edit_redo" ).fine )
		redone++;

	kept = machining_kept ( );
	report.expect ( redone == 13 && machining_file ( made ) == after && kept && kept->layers.count ( ) == 2, "redoing them writes every change again" );
	figures_bench_close ( made );

}

void tests::machine_actions_refuse_what_would_break_it ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::writer create;

	create.add ( "machine_create path=hero.machine id=@" ).natural ( made.hero );
	figures_act ( made, create.get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace" );
	figures_act ( made, "machine_state_set path=hero.machine state=Walk blend_x=pace" );
	figures_act ( made, "machine_layer_add path=hero.machine name=Upper clip=Aim" );

	stock::text before = machining_file ( made );
	int32_t steps = made.bench.doc.at;
	const char* lines [ 11 ] = {
		"machine_parameter_remove path=hero.machine name=pace",
		"machine_parameter_add path=hero.machine name=pace",
		"machine_transition_add path=hero.machine from=Idle to=Walk when=\"jump set\"",
		"machine_transition_add path=hero.machine from=Idle to=Walk when=\"pace sideways 2\"",
		"machine_transition_add path=hero.machine from=Idle to=Swim",
		"machine_state_add path=hero.machine name=Walk",
		"machine_state_remove path=hero.machine layer=Upper state=Aim",
		"machine_point_remove path=hero.machine state=Run index=0",
		"machine_transition_set path=hero.machine index=99 blend=1",
		"machine_state_set path=hero.machine layer=Lower state=Walk x=1",
		"machine_state_add path=missing.machine name=Swim"
	};
	int32_t refused = 0;

	for ( const char* line : lines )
		refused += figures_act ( made, line ).fine ? 0 : 1;

	report.expect ( refused == 11 && machining_file ( made ) == before && made.bench.doc.at == steps, "a parameter in use, an unknown parameter, test or state, a taken name, a layer's last state or a state's last clip, a missing transition, layer or file are refused, and nothing changes" );

	workshop::action_result said = figures_act ( made, "machine_parameter_remove path=hero.machine name=pace" );

	report.expect ( said.message.find ( "still reads" ) >= 0, "removing a parameter in use says something still reads it" );
	report.expect ( figures_act ( made, "machine_state_add path=hero.machine name=\"\"" ).message.find ( "needs a name" ) >= 0 && figures_act ( made, "machine_parameter_add path=hero.machine name=\"\"" ).message.find ( "needs a name" ) >= 0 && figures_act ( made, "machine_layer_add path=hero.machine name=\"\" clip=Aim" ).message.find ( "needs a name" ) >= 0, "an empty name for a state, parameter or layer is refused as a missing name, not as a taken one" );
	report.expect ( figures_act ( made, "machine_layer_remove path=hero.machine layer=Upper" ).fine && !figures_act ( made, "machine_layer_remove path=hero.machine layer=Base" ).fine, "a layer can go, but a machine keeps its last one" );
	figures_bench_close ( made );

}

void tests::state_machine_view_moves_and_connects_states ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::writer create;

	create.add ( "machine_create path=hero.machine id=@" ).natural ( made.hero );
	figures_act ( made, create.get ( ) );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	workshop::shell_act ( shell, "machine_edit path=hero.machine" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* found = machining_view ( shell );

	if ( !report.expect ( found != nullptr && shell.machine.path == "hero.machine", "machine_edit shows the machine in the State Machine view" ) ) {

		figures_bench_close ( made );

		return;

	}

	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Parameters" ) != nullptr && shell_node ( shell, gui::node_kind::TEXT, "hero.machine" ) != nullptr, "the view names the file and lists the parameters beside the graph" );

	gui::node view = *found;
	const animation::machine* kept = machining_kept ( );
	float left = 0.0f;
	float top = 0.0f;
	float place_x = kept->layers [ 0 ].states [ 1 ].place [ 0 ];
	float place_y = kept->layers [ 0 ].states [ 1 ].place [ 1 ];
	int32_t steps = made.bench.doc.at;

	workshop::views_machine_box ( shell, kept->layers [ 0 ], 1, view.x, view.y, left, top );
	machining_pointer ( shell, left + 10.0f, top + 10.0f, false, false );
	machining_pointer ( shell, left + 10.0f, top + 10.0f, true, false );
	machining_pointer ( shell, left + 72.0f, top + 49.0f, true, false );
	machining_pointer ( shell, left + 72.0f, top + 49.0f, false, false );
	kept = machining_kept ( );
	report.expect ( shell.machine.state == 1 && kept && kept->layers [ 0 ].states [ 1 ].place [ 0 ] == place_x + 60.0f && kept->layers [ 0 ].states [ 1 ].place [ 1 ] == place_y + 40.0f && made.bench.doc.at == steps + 1 && shell.log.back ( ).starts ( "machine_state_set" ), "dragging a state selects it and moves it, snapped to the grid, through machine_state_set as one step" );

	float from_left = 0.0f;
	float from_top = 0.0f;

	workshop::views_machine_box ( shell, kept->layers [ 0 ], 0, view.x, view.y, from_left, from_top );
	workshop::views_machine_box ( shell, kept->layers [ 0 ], 1, view.x, view.y, left, top );
	machining_pointer ( shell, from_left + 10.0f, from_top + 10.0f, false, true );
	machining_pointer ( shell, from_left + 10.0f, from_top + 10.0f, true, true );
	machining_pointer ( shell, left + 20.0f, top + 20.0f, true, true );
	machining_pointer ( shell, left + 20.0f, top + 20.0f, false, true );
	kept = machining_kept ( );
	if ( !report.expect ( kept && kept->layers [ 0 ].transitions.count ( ) == 1 && kept->layers [ 0 ].transitions [ 0 ].from == 0 && kept->layers [ 0 ].transitions [ 0 ].to == 1 && shell.log.back ( ).starts ( "machine_transition_add" ), "Shift+dragging from Idle to Walk connects them through machine_transition_add" ) ) {

		figures_bench_close ( made );

		return;

	}

	float ends [ 4 ] = { };

	workshop::views_machine_ends ( shell, kept->layers [ 0 ], kept->layers [ 0 ].transitions [ 0 ], view.x, view.y, ends );
	machining_pointer ( shell, ( ends [ 0 ] + ends [ 2 ] ) * 0.5f, ( ends [ 1 ] + ends [ 3 ] ) * 0.5f, false, false );
	machining_pointer ( shell, ( ends [ 0 ] + ends [ 2 ] ) * 0.5f, ( ends [ 1 ] + ends [ 3 ] ) * 0.5f, true, false );
	machining_pointer ( shell, ( ends [ 0 ] + ends [ 2 ] ) * 0.5f, ( ends [ 1 ] + ends [ 3 ] ) * 0.5f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell.machine.transition == 0 && shell.machine.state == -1 && shell_node ( shell, gui::node_kind::TEXT, "Transition" ) != nullptr && shell_node ( shell, gui::node_kind::TEXT, "Idle to Walk" ) != nullptr, "clicking the arrow selects the transition and the side shows where it goes" );

	workshop::shell_act ( shell, "edit_undo" );
	kept = machining_kept ( );
	report.expect ( kept && kept->layers [ 0 ].transitions.empty ( ), "undo takes the new transition away" );
	workshop::shell_act ( shell, "edit_undo" );
	kept = machining_kept ( );
	report.expect ( kept && kept->layers [ 0 ].states [ 1 ].place [ 0 ] == place_x && kept->layers [ 0 ].states [ 1 ].place [ 1 ] == place_y, "and the next undo puts Walk back" );

	workshop::shell_act ( shell, "machine_state_set path=hero.machine state=Walk name=\"Walk \\\"slow\\\" layer=Upper\"" );
	kept = machining_kept ( );
	workshop::views_machine_box ( shell, kept->layers [ 0 ], 1, view.x, view.y, left, top );
	machining_pointer ( shell, left + 10.0f, top + 10.0f, false, false );
	machining_pointer ( shell, left + 10.0f, top + 10.0f, true, false );
	machining_pointer ( shell, left + 70.0f, top + 10.0f, true, false );
	machining_pointer ( shell, left + 70.0f, top + 10.0f, false, false );
	kept = machining_kept ( );
	report.expect ( kept && kept->layers [ 0 ].states [ 1 ].name == "Walk \"slow\" layer=Upper" && kept->layers [ 0 ].states [ 1 ].place [ 0 ] == place_x + 60.0f, "a state whose name holds quotes, spaces and an equals sign drags like any other" );

	report.expect ( workshop::shell_leave_project ( shell ) && shell.machine.path.empty ( ) && shell.machine.state == -1 && shell.animation.figure.id == 0, "leaving the project clears its machine and clip from the views" );
	figures_bench_close ( made );

}

void tests::animation_view_shows_3d_clips_and_scrubs ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::writer animate;
	stock::writer edit;

	animate.add ( "character_create id=@" ).natural ( made.hero ).add ( " clip=Walk" );
	figures_act ( made, animate.get ( ) );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	edit.add ( "animation_edit_3d id=@" ).natural ( made.hero ).add ( " clip=Run" );
	workshop::shell_act ( shell, edit.get ( ) );
	shell_frame_at ( shell, nullptr, false );
	shell_frame_at ( shell, nullptr, false );

	const gui::node* found = nullptr;

	for ( const gui::node& one : shell.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_motion_draw )
			found = &one;

	if ( !report.expect ( found != nullptr && shell.animation.figure.id == made.hero && shell.animation.figure.clip == "Run", "animation_edit_3d shows the character's Run clip in the Animation view" ) ) {

		figures_bench_close ( made );

		return;

	}

	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "0.00 s / 0.60 s" ) != nullptr, "its bar shows the playhead and the clip's length" );

	gui::node view = *found;
	world::entity hero = world::scenes_find ( made.bench.game, made.hero );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	stock::list < workshop::motion_row > rows;

	workshop::views_motion_rows ( shell, hero, *model, rows );
	report.expect ( rows.count ( ) == 7 && rows [ 0 ].label == "Hips" && rows [ 0 ].times.count ( ) == 7, "each of the seven joints Run moves is a row, the hips first, with a mark at each of its seven keys" );

	workshop::motion_box box = workshop::views_motion_box ( shell, view.x, view.y, view.width, view.height, 0.6f, 0 );
	float x = workshop::views_motion_x ( box, 0.3f );
	int32_t steps = made.bench.doc.at;
	animation::pose posed;
	animation::pose expected;

	shell_pointer_held ( shell, x, view.y + 40.0f, false, false );
	shell_pointer_held ( shell, x, view.y + 40.0f, true, false );
	shell_pointer_held ( shell, x, view.y + 40.0f, false, false );
	animator_expected ( *model, "Run", shell.animation.figure.time, expected );
	report.expect ( stock::abs ( shell.animation.figure.time - 0.3f ) < 2.0f / box.scale && shell.log.back ( ).starts ( "animation_edit_3d" ) && made.bench.doc.at == steps, "clicking the rows moves the playhead there through animation_edit_3d, and is not a step" );
	report.expect ( figures_pose ( made, posed ) && figures_pose_gap ( posed, expected ) < FIGURES_TEST_CLOSE, "and poses the character as Run has it there" );

	stock::writer stateless;

	stateless.add ( "animation_edit_3d id=@" ).natural ( made.hero ).add ( " state=Walk" );
	report.expect ( !figures_act ( made, stateless.get ( ) ).fine, "a state is refused while the character has no machine" );
	figures_bench_close ( made );

}

void tests::animation_view_places_events_and_marks ( check& report ) {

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
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit_3d id=@" ).natural ( made.hero ).add ( " clip=Run" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* found = nullptr;

	for ( const gui::node& one : shell.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_motion_draw )
			found = &one;

	if ( !report.expect ( found != nullptr, "the Animation view shows the character's Run" ) ) {

		figures_bench_close ( made );

		return;

	}

	gui::node view = *found;
	workshop::motion_box box = workshop::views_motion_box ( shell, view.x, view.y, view.width, view.height, 0.6f, CUES_ROWS );
	float events = box.cues_top + MOTION_ROW * 0.5f;
	float marks = events + MOTION_ROW;
	float x = workshop::views_motion_x ( box, 0.2f );
	float to = workshop::views_motion_x ( box, 0.45f );
	int32_t steps = made.bench.doc.at;
	gui::pointer_state twice;

	twice.x = x;
	twice.y = events;
	twice.inside = true;
	twice.down = true;
	twice.twice = true;
	machining_pointer ( shell, x, events, false, false );
	workshop::shell_frame ( shell, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, twice );
	machining_pointer ( shell, x, events, false, false );

	const animation::machine* kept = machining_kept ( );

	report.expect ( kept && kept->events.count ( ) == 1 && kept->events [ 0 ].clip == "Run" && stock::abs ( kept->events [ 0 ].time - 0.2f ) < 0.0001f && made.bench.doc.at == steps + 1, "double-clicking the Events row at 0.2 s puts an event there in one step" );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Event" ) && shell_node ( shell, gui::node_kind::SELECTABLE, "Remove event" ), "and picks it, with its name, its time and Remove event in the bar" );
	machining_pointer ( shell, x, events, true, false );
	machining_pointer ( shell, to, events, true, false );
	report.expect ( machining_kept ( )->events [ 0 ].time < 0.3f && made.bench.doc.at == steps + 1, "while it is dragged the file stays as it is" );
	machining_pointer ( shell, to, events, false, false );
	kept = machining_kept ( );
	report.expect ( kept && stock::abs ( kept->events [ 0 ].time - 0.45f ) < 0.0001f && made.bench.doc.at == steps + 2, "and letting go at 0.45 s moves it there, one step more" );
	twice.y = marks;
	machining_pointer ( shell, x, marks, false, false );
	workshop::shell_frame ( shell, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, twice );
	machining_pointer ( shell, x, marks, false, false );
	twice.x = to;
	workshop::shell_frame ( shell, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, twice );
	machining_pointer ( shell, to, marks, false, false );
	kept = machining_kept ( );
	report.expect ( kept && kept->marks.count ( ) == 2 && kept->marks [ 0 ].name == "left" && kept->marks [ 1 ].name == "right" && kept->events.count ( ) == 1, "the Marks row takes marks the same way, named left and right in turn" );
	report.expect ( figures_act ( made, "machine_event_set path=hero.machine kind=mark index=1 name=hop time=0.5" ).fine && machining_kept ( )->marks [ 1 ].name == "hop" && machining_kept ( )->marks [ 1 ].time == 0.5f, "machine_event_set renames and moves one" );
	report.expect ( figures_act ( made, "machine_event_remove path=hero.machine kind=mark index=0" ).fine && machining_kept ( )->marks.count ( ) == 1, "machine_event_remove takes one away" );
	report.expect ( !figures_act ( made, "machine_event_set path=hero.machine index=7 time=0" ).fine && !figures_act ( made, "machine_event_add path=hero.machine clip=Run time=-1 name=early" ).fine, "an index the machine does not have and a time below zero are refused" );
	figures_act ( made, "edit_undo" );
	report.expect ( machining_kept ( )->marks.count ( ) == 2, "and undo brings it back" );
	figures_bench_close ( made );

}

void tests::spread_view_moves_clips_and_tries_values ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::writer animate;
	stock::writer create;

	animate.add ( "character_create id=@" ).natural ( made.hero );
	create.add ( "machine_create path=hero.machine id=@" ).natural ( made.hero );
	figures_act ( made, animate.get ( ) );
	figures_act ( made, create.get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace" );
	figures_act ( made, "machine_state_set path=hero.machine state=Walk blend_x=pace" );
	figures_act ( made, "machine_point_add path=hero.machine state=Walk clip=Run x=4" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	workshop::shell_act ( shell, "machine_edit path=hero.machine state=Walk spread=true" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* found = nullptr;

	for ( const gui::node& one : shell.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_spread_draw )
			found = &one;

	const animation::machine* kept = machining_kept ( );

	if ( !report.expect ( found && kept && kept->layers [ 0 ].states [ 1 ].points.count ( ) == 2, "machine_edit shows the Walk state's spread of Walk at 0 and Run at 4" ) ) {

		figures_bench_close ( made );

		return;

	}

	animation::machine_state crowded = kept->layers [ 0 ].states [ 1 ];
	stock::list < workshop::spread_label > labels;
	float shares [ MACHINES_POINTS_MOST ] = { 0.0f, 1.0f };
	bool apart = true;

	crowded.points.push ( crowded.points [ 1 ] );
	crowded.points [ 1 ].x = 1.4f;
	workshop::views_spread_labels ( shell, workshop::views_spread_box ( shell, crowded, 0.0f, 0.0f, 160.0f, 280.0f ), crowded, shares, 1, { "share", 0.0f, 0.0f, 160.0f, 280.0f }, labels );

	for ( int32_t a = 0; a < labels.count ( ); a++ )
		for ( int32_t b = a + 1; b < labels.count ( ); b++ )
			apart = apart && ( labels [ a ].x + labels [ a ].width <= labels [ b ].x || labels [ b ].x + labels [ b ].width <= labels [ a ].x || labels [ a ].y + labels [ a ].height <= labels [ b ].y || labels [ b ].y + labels [ b ].height <= labels [ a ].y );

	report.expect ( !labels.empty ( ) && labels.count ( ) < 3 && apart, "a view too narrow for every clip's name leaves some to the list beside it, and none covers another" );

	for ( const workshop::spread_label& one : labels )
		report.expect ( one.x >= SPREAD_LEFT && one.x + one.width <= 160.0f, "every name fits between the numbers and the edge of the view" );

	labels.clear ( );
	workshop::views_spread_labels ( shell, workshop::views_spread_box ( shell, crowded, 0.0f, 0.0f, 900.0f, 280.0f ), crowded, shares, 1, { "share", 0.0f, 0.0f, 900.0f, 280.0f }, labels );
	report.expect ( labels.count ( ) == 3 && labels [ 0 ].words == "Run 100%", "a wide one names all three, the picked clip first" );

	gui::node view = *found;
	workshop::spread_box box = workshop::views_spread_box ( shell, kept->layers [ 0 ].states [ 1 ], view.x, view.y, view.width, view.height );
	int32_t steps = made.bench.doc.at;
	float x = 0.0f;
	float y = 0.0f;
	float to = 0.0f;
	animation::pose posed;
	animation::pose walking;
	animation::pose running;
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	workshop::views_spread_place ( box, 3.0f, 0.5f, x, y );
	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, true, false );
	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, false, false );
	report.expect ( stock::abs ( shell.animation.figure.probe [ 0 ] - 3.0f ) < 0.001f && shell_node ( shell, gui::node_kind::SELECTABLE, "Walk 25%" ) && shell_node ( shell, gui::node_kind::SELECTABLE, "Run 75%" ), "clicking at 3 of 4 tries that value, a quarter Walk and three quarters Run" );
	report.expect ( shell.log.back ( ).starts ( "animation_preview_3d" ) && made.bench.doc.at == steps, "through animation_preview_3d, which is not a step" );
	animator_expected ( *model, "Walk", 0.0f, walking );
	animator_expected ( *model, "Run", 0.0f, running );
	animation::poses_blend ( walking, running, 0.75f, nullptr );
	report.expect ( figures_pose ( made, posed ) && figures_pose_gap ( posed, walking ) < FIGURES_TEST_CLOSE, "and the character stands in that blend of the two" );

	workshop::views_spread_place ( box, 4.0f, 1.0f, x, y );
	workshop::views_spread_place ( box, 2.0f, 1.0f, to, y );
	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, true, false );
	machining_pointer ( shell, to, y, true, false );
	machining_pointer ( shell, to, y, false, false );
	kept = machining_kept ( );
	report.expect ( kept && stock::abs ( kept->layers [ 0 ].states [ 1 ].points [ 1 ].x - 2.0f ) < 0.001f && made.bench.doc.at == steps + 1 && shell.log.back ( ).starts ( "machine_point_set" ), "dragging Run from 4 to 2 moves it there in one step" );

	box = workshop::views_spread_box ( shell, kept->layers [ 0 ].states [ 1 ], view.x, view.y, view.width, view.height );
	workshop::views_spread_place ( box, 2.0f, 1.0f, x, y );
	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, true, false );
	machining_pointer ( shell, view.x, y, true, false );
	machining_pointer ( shell, view.x, y, false, false );
	kept = machining_kept ( );
	report.expect ( kept && kept->layers [ 0 ].states [ 1 ].points [ 0 ].clip == "Run" && kept->layers [ 0 ].states [ 1 ].points [ 0 ].x < 0.0f && shell.machine.point == 0, "dragged past Walk it becomes the first point and stays selected" );
	figures_bench_close ( made );

}
void tests::state_machine_view_follows_the_playing_character ( check& report ) {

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
	figures_act ( made, "machine_parameter_add path=hero.machine name=jump kind=trigger" );
	figures_act ( made, "machine_transition_add path=hero.machine from=Idle to=Walk when=\"pace above 1\" blend=0.5" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	workshop::shell_act ( shell, "machine_edit path=hero.machine" );

	stock::text act = stock::writer ( ).add ( "machine_value id=@" ).natural ( made.hero ).add ( " name=pace value=2" ).take ( );

	workshop::shell_act ( shell, act.get ( ) );
	report.expect ( shell.status == "this needs the game to be playing; run play_start first", "a running value is refused while the game is stopped" );
	shell.play.in = &made.bench.game;
	shell.play.playing = true;
	play::characters_tick ( made.bench.game, 0.1f );

	const animation::machine* kept = machining_kept ( );
	play::character_work running;

	if ( !report.expect ( kept && workshop::views_machine_live ( shell, *kept, running ) && running.run.layers [ 0 ].state == 0, "playing, the view reads the character's state: it stands in Idle" ) ) {

		shell.play.in = nullptr;
		figures_bench_close ( made );

		return;

	}

	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	workshop::shell_act ( shell, "machine_edit path=hero.machine" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Parameters now" ) != nullptr && shell_node ( shell, gui::node_kind::BUTTON, "Set" ) != nullptr && shell_node ( shell, gui::node_kind::BUTTON, "Remove" ) == nullptr, "the side shows the values as they are now, with a button to set the trigger and none that would change the file" );

	stock::text before = machining_file ( made );

	workshop::shell_act ( shell, act.get ( ) );
	play::characters_tick ( made.bench.game, 0.1f );
	report.expect ( workshop::views_machine_live ( shell, *kept, running ) && running.run.layers [ 0 ].state == 1 && running.run.layers [ 0 ].previous == 0 && animation::animators_value ( running.input, *kept, 0 ) == 2.0f, "machine_value sets pace to 2 and the next tick starts the fade from Idle to Walk" );
	report.expect ( machining_file ( made ) == before && kept->parameters [ 0 ].value == 0.0f, "and the file still starts pace at 0" );
	workshop::shell_act ( shell, stock::writer ( ).add ( "machine_value id=@" ).natural ( made.hero ).add ( " name=none value=2" ).get ( ) );
	report.expect ( shell.status == "the machine has no parameter named none", shell.status.get ( ) );
	shell.play.playing = false;
	shell.play.in = nullptr;
	report.expect ( !workshop::views_machine_live ( shell, *kept, running ), "stopped, the view shows the file alone" );
	figures_bench_close ( made );

}

void tests::inspector_lists_machine_parameters_by_name ( check& report ) {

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
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace value=1.5" );
	figures_act ( made, "machine_parameter_add path=hero.machine name=jump kind=trigger" );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	shell.chosen.push ( made.hero );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* pace = shell_node ( shell, gui::node_kind::TEXT, "pace" );
	const gui::node* jump = shell_node ( shell, gui::node_kind::TEXT, "jump" );

	report.expect ( pace && jump && jump->y >= pace->y + pace->height, "each parameter of the character's machine has a row of its own under its name" );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Keys" ) == nullptr && shell_node ( shell, gui::node_kind::TEXT, "Values" ) == nullptr, "in place of the rows of keys and values the component keeps them in" );
	report.expect ( shell_node ( shell, gui::node_kind::FIELD, "1.5" ) != nullptr, "and shows what it starts at in the machine" );

	int32_t steps = made.bench.doc.steps.count ( );
	stock::writer own;
	play::character_work read;

	own.add ( "character_value_set id=@" ).natural ( made.hero ).add ( " name=pace" );
	workshop::shell_act ( shell, stock::writer ( ).add ( own.get ( ) ).add ( " value=2.25" ).get ( ) );
	report.expect ( play::characters_work_read ( made.bench.game, world::scenes_find ( made.bench.game, made.hero ), read ) && animation::animators_value ( read.input, *read.made, 0 ) == 2.25f && read.made->parameters [ 0 ].value == 1.5f, "character_value_set starts pace at 2.25 for this character and leaves the machine's 1.5" );
	report.expect ( made.bench.doc.steps.count ( ) == steps + 1, "as one step" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::FIELD, "2.25" ) != nullptr, "the row shows the character's own value" );
	workshop::shell_act ( shell, own.get ( ) );
	report.expect ( play::characters_work_read ( made.bench.game, world::scenes_find ( made.bench.game, made.hero ), read ) && animation::animators_value ( read.input, *read.made, 0 ) == 1.5f && !animation::animators_value_own ( read.input, read.made->parameters [ 0 ].key ), "and without a value it starts at the machine's again" );
	workshop::journal_undo ( made.bench.doc );
	report.expect ( play::characters_work_read ( made.bench.game, world::scenes_find ( made.bench.game, made.hero ), read ) && animation::animators_value ( read.input, *read.made, 0 ) == 2.25f, "undo gives the character its own value back" );
	workshop::shell_act ( shell, stock::writer ( ).add ( "character_value_set id=@" ).natural ( made.hero ).add ( " name=speed value=1" ).get ( ) );
	report.expect ( shell.status == "the machine has no parameter named speed", shell.status.get ( ) );
	figures_bench_close ( made );

}

int32_t tests::inspector_rows ( const workshop::shell& shell, float& least, float& most ) {

	int32_t count = 0;

	least = 1000.0f;
	most = 0.0f;

	for ( const gui::node& one : shell.ui.nodes ) {

		bool title = one.words == "Parameters";

		if ( one.kind != gui::node_kind::TEXT || one.parent < 0 || !( one.want_width == INSPECTOR_NAME_WIDTH || title ) )
			continue;

		least = stock::min ( least, shell.ui.nodes [ one.parent ].height );
		most = stock::max ( most, shell.ui.nodes [ one.parent ].height );
		count++;

	}

	return count;

}

void tests::inspector_rows_are_one_height_and_brief_in_play ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;
	float least = 0.0f;
	float most = 0.0f;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "machine_create path=hero.machine id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace value=1.5" );
	figures_act ( made, "machine_gesture_add path=hero.machine name=Swing clip=Walk" );
	figures_act ( made, stock::writer ( ).add ( "component_add id=@" ).natural ( made.hero ).add ( " type=gesture_3d" ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "field_set id=@" ).natural ( made.hero ).add ( " field=position.value values=\"-1.1804185886867344 0.0 1.9905286245043\"" ).get ( ) );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	shell.chosen.push ( made.hero );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	int32_t rows = inspector_rows ( shell, least, most );

	report.expect ( rows > 20 && least == shell.look.control_height && most == least, stock::writer ( ).number ( rows ).add ( " rows are all as tall as a field: " ).real ( least ).add ( " to " ).real ( most ).get ( ) );
	shell.play.in = &made.bench.game;
	shell.play.playing = true;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	rows = inspector_rows ( shell, least, most );
	report.expect ( rows > 20 && least == shell.look.control_height && most == least, stock::writer ( ).add ( "and so are " ).number ( rows ).add ( " in play: " ).real ( least ).add ( " to " ).real ( most ).get ( ) );

	const gui::node* number = shell_field ( shell, "-1.1804185886867344" );

	report.expect ( number && number->numeric && number->tip == "-1.1804185886867344", "in play a position is still a field to change, with every digit in its tip" );
	shell.play.watch.on = true;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* place = shell_node ( shell, gui::node_kind::TEXT, "-1.18 0.0 1.991" );

	report.expect ( place && place->tip.find ( "-1.1804185886867344" ) >= 0, "in a recording it is only words, with three decimals, and has every digit in its tip" );
	shell.play.watch.on = false;
	shell.play.playing = false;
	shell.play.in = nullptr;
	workshop::shell_act ( shell, "component_show type=gesture_3d" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Animator 3D" ) && !shell_node ( shell, gui::node_kind::TEXT, "pace" ) && shell_node ( shell, gui::node_kind::TEXT, "Section" ), "component_show folds the other components and leaves the gesture's rows open" );
	workshop::shell_act ( shell, "component_show type=animator_3d" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "pace" ), stock::writer ( ).add ( "and opens the animator's when asked: " ).add ( shell.status ).get ( ) );
	report.expect ( !shell_node ( shell, gui::node_kind::TEXT, "Section" ), "folding the gesture's" );
	workshop::shell_act ( shell, "component_show type=light_3d" );
	report.expect ( shell.status == "the selected entity has no light_3d", shell.status.get ( ) );
	figures_bench_close ( made );

}

void tests::hand_edited_machines_are_read_again ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < os::watch_event > changes;
	stock::list < stock::text > reload;
	os::watch_event edited;

	if ( !figures_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	const char* before = "{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ] } ] }";
	const char* after = "{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Rest\", \"clip\": \"Idle\" } ] } ] }";
	stock::text file = stock::path_join ( made.root, "hero.machine" );

	edited.change = os::watch_change::CHANGED;
	edited.path = stock::text ( "hero.machine" );
	changes.push ( edited );
	os::file_replace ( file, before, stock::length ( before ) );
	machining_kept ( );
	workshop::shell_files_changed ( shell, made.root, changes, reload );
	report.expect ( shell.status.empty ( ), "a change that leaves the file as it was read, such as the editor's own save, says nothing" );
	os::file_replace ( file, after, stock::length ( after ) );
	workshop::shell_files_changed ( shell, made.root, changes, reload );

	const animation::machine* kept = machining_kept ( );

	report.expect ( shell.status == "reloaded hero.machine" && kept && kept->layers [ 0 ].states [ 0 ].name == "Rest", "an edit made outside the editor is read again, and the status line says so" );
	figures_bench_close ( made );

}

void tests::machining_tests ( suite& into ) {

	into.add ( "machine_actions_edit_the_file_and_undo", machine_actions_edit_the_file_and_undo );
	into.add ( "machine_actions_refuse_what_would_break_it", machine_actions_refuse_what_would_break_it );
	into.add ( "state_machine_view_moves_and_connects_states", state_machine_view_moves_and_connects_states );
	into.add ( "animation_view_shows_3d_clips_and_scrubs", animation_view_shows_3d_clips_and_scrubs );
	into.add ( "animation_view_places_events_and_marks", animation_view_places_events_and_marks );
	into.add ( "spread_view_moves_clips_and_tries_values", spread_view_moves_clips_and_tries_values );
	into.add ( "state_machine_view_follows_the_playing_character", state_machine_view_follows_the_playing_character );
	into.add ( "inspector_lists_machine_parameters_by_name", inspector_lists_machine_parameters_by_name );
	into.add ( "inspector_rows_are_one_height_and_brief_in_play", inspector_rows_are_one_height_and_brief_in_play );
	into.add ( "hand_edited_machines_are_read_again", hand_edited_machines_are_read_again );

}