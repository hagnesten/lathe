#include "tests/rehearsing_tests/rehearsing_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/journal/journal.h"
#include "workshop/views/rehearsal/rehearsal.h"
#include "animation/skeletal/poses/poses.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/characters/characters.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::rehearsing_bench_open ( check& report, rehearsing_bench& bench ) {

	figures_bench& made = bench.made;

	if ( !figures_bench_open ( report, made ) )
		return false;

	figures_act ( made, stock::writer ( ).add ( "character_create id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "machine_create path=hero.machine id=@" ).natural ( made.hero ).get ( ) );
	figures_act ( made, "machine_parameter_add path=hero.machine name=pace" );
	figures_act ( made, "machine_parameter_add path=hero.machine name=jump kind=trigger" );
	figures_act ( made, "machine_transition_add path=hero.machine from=Idle to=Walk when=\"pace above 1\" blend=0.2" );
	fonts::pixel_font_open ( bench.bytes, bench.font );
	workshop::shell_start ( bench.shell, &made.bench.doc, made.registry, made.at, &bench.font, true );
	bench.shell.selected = made.hero;
	workshop::shell_act ( bench.shell, "machine_edit path=hero.machine" );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );

	return report.expect ( machining_kept ( ) != nullptr, "the hero has a machine" );

}

int32_t tests::rehearsing_state ( const workshop::rehearsal& kept ) {

	play::character_work read;

	return kept.in && play::characters_work_read ( *kept.in, kept.hero, read ) && !read.run.layers.empty ( ) ? read.run.layers [ 0 ].state : -1;

}

const gui::node* tests::rehearsing_view ( const workshop::shell& made, gui::viewport_draw draw ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == draw )
			return &one;

	return nullptr;

}

void tests::rehearsals_play_a_machine_beside_the_scene ( check& report ) {

	rehearsing_bench bench;
	workshop::shell& shell = bench.shell;
	workshop::rehearsal& kept = shell.rehearsals [ REHEARSAL_MACHINE ];
	play::character_work running;

	if ( !rehearsing_bench_open ( report, bench ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::shell_act ( shell, "rehearse_step ticks=3" );
	report.expect ( !kept.in && shell.status.find ( "nothing is rehearsed" ) == 0, "before it is shown there is nothing to step" );

	uint64_t scene = world::snapshot_hash ( bench.made.bench.game );
	int32_t steps = bench.made.bench.doc.steps.count ( );

	shell_click ( shell, gui::node_kind::SELECTABLE, "Rehearse" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( kept.on && kept.in && rehearsing_view ( shell, workshop::views_rehearsal_draw_machine ), "Rehearse shows the character beside the graph, in a world of its own" );
	workshop::shell_act ( shell, "rehearse_step ticks=6" );
	report.expect ( rehearsing_state ( kept ) == 0 && !kept.playing && kept.ticks == 6, "held and stepped 6 ticks, its machine stands in Idle" );
	workshop::shell_act ( shell, "rehearse_set name=pace value=2" );
	workshop::shell_act ( shell, "rehearse_step ticks=2" );

	bool running_now = workshop::views_rehearsal_running ( shell, *machining_kept ( ), running );

	report.expect ( running_now && running.run.layers [ 0 ].state == 1 && running.run.layers [ 0 ].previous == 0, "with pace at 2 it fades from Idle to Walk, and the graph is given that to show" );
	report.expect ( world::snapshot_hash ( bench.made.bench.game ) == scene && bench.made.bench.doc.steps.count ( ) == steps, "the scene keeps every bit and no step is added to the history" );
	workshop::shell_act ( shell, "rehearse_set name=none value=2" );
	report.expect ( shell.status == "the machine has no parameter named none", shell.status.get ( ) );
	workshop::shell_act ( shell, "rehearse_restart" );
	running_now = workshop::views_rehearsal_running ( shell, *machining_kept ( ), running );
	report.expect ( kept.ticks == 0 && running_now && running.run.layers [ 0 ].state == 0, "Start over goes back to 0 ticks, and the graph lights Idle" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Parameters now" ) && shell_node ( shell, gui::node_kind::BUTTON, "Set" ), "the side sets the rehearsal's parameters, not the file's" );
	workshop::shell_act ( shell, "rehearse_step ticks=4" );
	report.expect ( rehearsing_state ( kept ) == 0, "it stands in Idle again, with pace back at what the character starts with" );

	stock::writer cut;
	stock::writer plain;
	int32_t with = shell_audit_notes ( shell, 1920.0f, 1080.0f, cut );

	shell_click ( shell, gui::node_kind::SELECTABLE, "Rehearse" );
	report.expect ( !kept.on && !kept.in, "Rehearse again closes it and gives its world back" );
	report.expect ( with <= shell_audit_notes ( shell, 1920.0f, 1080.0f, plain ), cut.get ( ) );
	figures_bench_close ( bench.made );

}

void tests::rehearsals_follow_the_character_and_keep_going ( check& report ) {

	rehearsing_bench bench;
	workshop::shell& shell = bench.shell;
	workshop::rehearsal& kept = shell.rehearsals [ REHEARSAL_MACHINE ];

	if ( !rehearsing_bench_open ( report, bench ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::shell_act ( shell, "rehearse shown=on" );
	workshop::shell_act ( shell, "rehearse_set name=pace value=2" );
	workshop::shell_act ( shell, "rehearse_step ticks=30" );

	world::world* first = kept.in;

	report.expect ( rehearsing_state ( kept ) == 1, "it walks" );
	workshop::shell_act ( shell, stock::writer ( ).add ( "field_set id=@" ).natural ( bench.made.hero ).add ( " field=position.value values=\"4 0 1\"" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( kept.in == first && kept.ticks == 30, "moving the character in the scene does not disturb it" );
	workshop::shell_act ( shell, stock::writer ( ).add ( "field_set id=@" ).natural ( bench.made.hero ).add ( " field=animator_3d.speed values=\"2.0\"" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	play::character_work read;

	report.expect ( play::characters_work_read ( *kept.in, kept.hero, read ) && read.input.speed == 2.0f && rehearsing_state ( kept ) == 1 && kept.ticks == 30, "changing its speed reaches the rehearsal, which walks on from where it was" );
	workshop::shell_act ( shell, "machine_state_add path=hero.machine name=Rest clip=Run" );
	workshop::shell_act ( shell, "rehearse_step ticks=2" );
	report.expect ( kept.in && rehearsing_state ( kept ) >= 0, "an edited machine is played as it is now" );
	shell.selected = 0;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( kept.on && !kept.in, "with nothing selected it waits for a character" );
	figures_bench_close ( bench.made );

}

void tests::rehearsals_have_their_own_camera ( check& report ) {

	rehearsing_bench bench;
	workshop::shell& shell = bench.shell;
	workshop::rehearsal& kept = shell.rehearsals [ REHEARSAL_MACHINE ];
	workshop::rehearsal& other = shell.rehearsals [ REHEARSAL_ANIMATION ];

	if ( !rehearsing_bench_open ( report, bench ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::shell_act ( shell, "rehearse shown=on" );
	workshop::shell_act ( shell, "rehearse_play playing=false" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const gui::node* view = rehearsing_view ( shell, workshop::views_rehearsal_draw_machine );
	workshop::scene_orbit scene = shell.scene.orbit;
	workshop::scene_orbit before = kept.orbit;

	if ( report.expect ( view && view->width > 100.0f && view->height > 100.0f && before.framed && before.distance > 1.0f, "the character is framed when it is first shown" ) ) {

		float x = view->x + view->width * 0.5f;
		float y = view->y + view->height * 0.5f;

		machining_pointer ( shell, x, y, true, false );
		machining_pointer ( shell, x + 40.0f, y + 10.0f, true, false );
		machining_pointer ( shell, x + 40.0f, y + 10.0f, false, false );
		report.expect ( kept.orbit.yaw < before.yaw - 0.1f && kept.orbit.pitch > before.pitch && kept.orbit.pivot [ 0 ] == before.pivot [ 0 ], "dragging turns around the character" );
		before = kept.orbit;
		machining_pointer ( shell, x, y, true, true );
		machining_pointer ( shell, x, y + 30.0f, true, true );
		machining_pointer ( shell, x, y + 30.0f, false, false );
		report.expect ( kept.orbit.pivot [ 1 ] > before.pivot [ 1 ] && kept.orbit.yaw == before.yaw, "Shift and dragging moves the view" );

	}

	report.expect ( shell.scene.orbit.yaw == scene.yaw && shell.scene.orbit.pivot [ 1 ] == scene.pivot [ 1 ], "the scene's camera stays where it was" );
	workshop::shell_act ( shell, "rehearse_look yaw=90 pitch=10 distance=3" );
	report.expect ( stock::abs ( kept.orbit.yaw - 1.5707963f ) < 0.0001f && kept.orbit.distance == 3.0f, "rehearse_look sets the camera by numbers" );
	workshop::shell_act ( shell, "rehearse view=animation shown=on" );
	workshop::shell_act ( shell, stock::writer ( ).add ( "animation_edit_3d id=@" ).natural ( bench.made.hero ).add ( " clip=Run time=0.2" ).get ( ) );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const animation::shelf_model* model = other.in ? play::characters_model ( *other.in, other.hero ) : nullptr;
	animation::pose posed;
	animation::pose wanted;

	if ( report.expect ( model && other.orbit.yaw != kept.orbit.yaw, "the Animation view has a second one with a camera of its own" ) ) {

		play::characters_pose_read ( *other.in, other.hero, model->bones, posed );
		play::characters_pose_read ( bench.made.bench.game, world::scenes_find ( bench.made.bench.game, bench.made.hero ), model->bones, wanted );
		report.expect ( figures_pose_gap ( posed, wanted ) < 1.0e-6f && figures_pose_gap ( posed, model->rest ) > 0.01f, "which shows the clip at the time the view is at" );

	}

	figures_bench_close ( bench.made );

}

void tests::rehearsals_take_the_characters_goals_along ( check& report ) {

	rehearsing_bench bench;
	workshop::document& doc = bench.made.bench.doc;
	workshop::rehearsal kept;

	if ( !rehearsing_bench_open ( report, bench ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	uint64_t lamp = workshop::journal_create ( doc );
	uint64_t goal = workshop::journal_create ( doc );
	uint64_t other = workshop::journal_create ( doc );

	workshop::journal_set ( doc, bench.made.hero, "position.value", "10 0 -4" );
	workshop::journal_set ( doc, bench.made.hero, "rotation.value", "0 0.70710678 0 0.70710678" );
	workshop::journal_set ( doc, lamp, "position.value", "12 1 -4" );
	workshop::journal_set ( doc, other, "position.value", "0 0 0" );
	workshop::journal_set ( doc, goal, "parent.entity", stock::writer ( ).letter ( '@' ).natural ( bench.made.hero ).get ( ) );
	workshop::journal_set ( doc, goal, "ik_3d.target", stock::writer ( ).letter ( '@' ).natural ( lamp ).get ( ) );

	bool opened = workshop::rehearsing_open ( kept, bench.made.bench.game, bench.made.hero );

	if ( report.expect ( opened, opened ? "the character is read into the rehearsal" : kept.problem.get ( ) ) ) {

		world::entity held = world::scenes_find ( *kept.in, goal );
		world::entity there = world::scenes_find ( *kept.in, lamp );
		stock::vector3d at = there.valid ( ) ? world::transforms_world ( *kept.in, there ).position : stock::vector3d ( );

		report.expect ( held.valid ( ) && world::hierarchy_parent ( *kept.in, held ) == kept.hero, "a goal under the character comes along" );
		report.expect ( there.valid ( ) && stock::abs ( at.x ) < 0.001 && stock::abs ( at.y - 1.0 ) < 0.001 && stock::abs ( at.z - 2.0 ) < 0.001, "and what it reaches for stands before the character as it does in the scene" );
		world::entity floor = world::scenes_find ( *kept.in, stock::max ( lamp, goal ) + 1 );

		report.expect ( floor.valid ( ) && world::transforms_world ( *kept.in, floor ).scale.x == static_cast < float > ( REHEARSAL_FLOOR ) && world::transforms_world ( *kept.in, floor ).position.y == -0.5, "the rest of the scene stays out, and an entity there with the floor's id does not move the floor" );

		world::world* first = kept.in;

		workshop::journal_set ( doc, lamp, "position.value", "12 3 -4" );
		workshop::rehearsing_follow ( kept, bench.made.bench.game, bench.made.hero );
		report.expect ( kept.in == first && stock::abs ( world::transforms_world ( *kept.in, there ).position.y - 3.0 ) < 0.001, "it follows when it is moved in the scene, without starting anything over" );

	}

	figures_bench_close ( bench.made );

}

void tests::rehearsing_tests ( suite& into ) {

	into.add ( "rehearsals_play_a_machine_beside_the_scene", rehearsals_play_a_machine_beside_the_scene );
	into.add ( "rehearsals_follow_the_character_and_keep_going", rehearsals_follow_the_character_and_keep_going );
	into.add ( "rehearsals_have_their_own_camera", rehearsals_have_their_own_camera );
	into.add ( "rehearsals_take_the_characters_goals_along", rehearsals_take_the_characters_goals_along );

}