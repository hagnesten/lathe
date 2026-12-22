#include "tests/dolls_tests/dolls_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/doll_lines/doll_lines.h"
#include "workshop/dolls/dolls.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/views/doll/doll.h"
#include "workshop/views/space/space.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/positions/positions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

bool tests::dolls_bench_open ( check& report, figures_bench& made ) {

	if ( !figures_bench_open ( report, made ) )
		return false;

	workshop::action_result figure = dolls_act ( made, "character_create", "" );
	workshop::action_result doll = dolls_act ( made, "ragdoll_create", "" );

	return report.expect ( figure.fine && doll.fine, doll.message.get ( ) );

}

workshop::action_result tests::dolls_act ( figures_bench& made, const char* action, const char* rest ) {

	return figures_act ( made, borrowing_line ( made, action, rest ).get ( ) );

}

animation::ragdoll_plan tests::dolls_plan ( check& report ) {

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	const animation::shelf_ragdoll* kept = model ? animation::shelf_ragdoll_find ( *model, "hero.ragdoll" ) : nullptr;

	return report.expect ( kept && !kept->failed, "the ragdoll file is read" ) ? kept->plan : animation::ragdoll_plan ( );

}

animation::ragdoll_part tests::dolls_part_of ( const animation::ragdoll_plan& plan, int32_t joint ) {

	int32_t found = workshop::dolls_find ( plan, joint );

	return found >= 0 ? plan.parts [ found ] : animation::ragdoll_part ( );

}

void tests::dolls_parts_change_with_their_mirror ( check& report ) {

	figures_bench made;

	if ( !dolls_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	animation::ragdoll_plan before = dolls_plan ( report );
	float others = before.mass - dolls_part_of ( before, FIGURE_FOREARM_L ).mass;

	report.expect ( dolls_act ( made, "ragdoll_part_set", "joint=\"Forearm L\" radius=0.07 mass=3" ).fine, "a part takes a radius and a mass" );

	animation::ragdoll_plan sized = dolls_plan ( report );

	report.close ( dolls_part_of ( sized, FIGURE_FOREARM_L ).radius, 0.07, 1e-6, "the forearm is 7 cm thick" );
	report.close ( dolls_part_of ( sized, FIGURE_FOREARM_R ).radius, dolls_part_of ( before, FIGURE_FOREARM_R ).radius, 1e-6, "the other forearm is as it was" );
	report.close ( sized.mass, others + 3.0f, 0.001, "and the ragdoll weighs what its parts do" );

	workshop::action_result both = dolls_act ( made, "ragdoll_part_set", "joint=\"Forearm L\" a=\"0.1 0.02 0.03\" kind=hinge axis=\"0 1 0.5\" lower=-10 upper=120 mirror=true" );
	animation::ragdoll_plan plan = dolls_plan ( report );
	animation::ragdoll_part left = dolls_part_of ( plan, FIGURE_FOREARM_L );
	animation::ragdoll_part right = dolls_part_of ( plan, FIGURE_FOREARM_R );

	report.expect ( both.fine && both.message == "changed the part of Forearm L and its mirror", both.message.get ( ) );
	report.expect ( left.kind == RAGDOLLS_HINGE && right.kind == RAGDOLLS_HINGE, "both elbows are hinges" );
	report.close ( left.upper, 2.0943951, 1e-4, "120 degrees are kept as radians" );
	report.expect ( stock::near ( right.a, { -0.1f, 0.02f, 0.03f }, 0.0001f ), "the right arm's end is the left's across the middle of the body" );
	report.expect ( stock::near ( right.axis, { 0.0f, -1.0f, -0.5f }, 0.0001f ), "and its axis turns it the opposite way" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && dolls_part_of ( dolls_plan ( report ), FIGURE_FOREARM_R ).kind == RAGDOLLS_BALL, "one undo takes both back" );
	report.close ( dolls_part_of ( dolls_plan ( report ), FIGURE_FOREARM_L ).radius, 0.07, 1e-6, "to the step before" );
	report.expect ( figures_act ( made, "edit_redo" ).fine && dolls_part_of ( dolls_plan ( report ), FIGURE_FOREARM_R ).kind == RAGDOLLS_HINGE, "and a redo does it again" );
	figures_bench_close ( made );

}

void tests::dolls_refuse_what_no_ragdoll_can_have ( check& report ) {

	figures_bench made;

	if ( !dolls_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	const char* wrong [ ] = {
		"joint=Tail radius=0.1",
		"joint=\"Forearm L\" a=\"1 2\"",
		"joint=\"Forearm L\" mass=0",
		"joint=\"Forearm L\" kind=hinge axis=\"0 0 0\"",
		"joint=\"Forearm L\" lower=50 upper=20"
	};
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;
	stock::text path = stock::path_join ( made.root, "hero.ragdoll" );

	os::file_load ( path, before );

	for ( const char* line : wrong )
		report.expect ( !dolls_act ( made, "ragdoll_part_set", line ).fine, line );

	os::file_load ( path, after );
	report.expect ( before.count ( ) > 0 && before.count ( ) == after.count ( ) && stock::bytes_equal ( before.data ( ), after.data ( ), before.count ( ) ), "the file is as it was after five refused changes" );
	figures_bench_close ( made );

}

void tests::dolls_parts_come_and_go ( check& report ) {

	figures_bench made;

	if ( !dolls_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	animation::ragdoll_plan first = dolls_plan ( report );
	int32_t all = first.parts.count ( );
	int32_t above = first.parts [ dolls_part_of ( first, FIGURE_ARM_L ).parent ].joint;

	report.expect ( dolls_act ( made, "ragdoll_part_remove", "joint=\"Arm L\" mirror=true" ).fine, "both upper arms are taken out" );

	animation::ragdoll_plan fewer = dolls_plan ( report );
	animation::ragdoll_part forearm = dolls_part_of ( fewer, FIGURE_FOREARM_L );

	report.same ( fewer.parts.count ( ), all - 2, "two parts are gone" );
	report.expect ( forearm.parent >= 0 && fewer.parts [ forearm.parent ].joint == above, "and the forearm hangs from what the upper arm hung from" );
	report.expect ( dolls_act ( made, "ragdoll_part_add", "joint=\"Arm L\" mirror=true" ).fine, "they are added again" );

	animation::ragdoll_plan again = dolls_plan ( report );

	report.expect ( again.parts.count ( ) == all && again.parts [ dolls_part_of ( again, FIGURE_FOREARM_L ).parent ].joint == FIGURE_ARM_L, "and the forearm hangs from the upper arm once more" );
	report.expect ( !dolls_act ( made, "ragdoll_part_add", "joint=\"Forearm L\"" ).fine && !dolls_act ( made, "ragdoll_part_add", "joint=Root" ).fine, "a joint takes one part, and the root moves no skin to fit one to" );

	workshop::action_result read = dolls_act ( made, "ragdoll_read", "" );

	report.expect ( read.fine && read.value.find ( "\"joint\":\"Forearm L\",\"from\":\"Arm L\"" ) >= 0, read.value.get ( ) );
	figures_bench_close ( made );

}

void tests::dolls_fit_the_skin_again ( check& report ) {

	figures_bench made;

	if ( !dolls_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	animation::ragdoll_plan first = dolls_plan ( report );

	dolls_act ( made, "ragdoll_part_set", "joint=\"Thigh L\" radius=0.3 b=\"0 0.4 0\" mass=5 swing=30 mirror=true" );

	workshop::action_result one = dolls_act ( made, "ragdoll_fit", "joint=\"Thigh L\"" );
	animation::ragdoll_plan fitted = dolls_plan ( report );
	animation::ragdoll_part thigh = dolls_part_of ( fitted, FIGURE_THIGH_L );
	animation::ragdoll_part was = dolls_part_of ( first, FIGURE_THIGH_L );

	report.expect ( one.fine && one.message == "fitted 1 part to the skin", one.message.get ( ) );
	report.expect ( stock::near ( thigh.b, was.b, 0.0001f ) && stock::abs ( thigh.radius - was.radius ) < 0.0001f, "the thigh has the skin's size again" );
	report.expect ( stock::abs ( thigh.mass - 5.0f ) < 0.0001f && stock::abs ( stock::degrees ( thigh.swing ) - 30.0f ) < 0.001f, "and keeps the mass and the swing it was given" );
	report.close ( dolls_part_of ( fitted, FIGURE_THIGH_R ).radius, 0.3, 1e-6, "the other thigh waits to be fitted" );
	report.expect ( dolls_act ( made, "ragdoll_fit", "" ).fine && stock::abs ( dolls_part_of ( dolls_plan ( report ), FIGURE_THIGH_R ).radius - was.radius ) < 0.0001f, "without a joint every part is fitted" );
	figures_bench_close ( made );

}

void tests::dolls_limits_are_drawn_where_they_hold ( check& report ) {

	figures_bench made;

	if ( !dolls_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	dolls_act ( made, "ragdoll_part_set", "joint=\"Forearm L\" swing=40" );

	world::world& game = made.bench.game;
	world::entity hero = world::scenes_find ( game, made.hero );
	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );
	animation::ragdoll_plan plan = dolls_plan ( report );
	int32_t part = workshop::dolls_find ( plan, FIGURE_FOREARM_L );
	play::doll_sketch at;
	stock::list < stock::vector3d > shape;
	stock::list < stock::vector3d > limits;

	if ( !report.expect ( part >= 0 && play::doll_lines_stand ( game, hero, *model, plan, at ), "the ragdoll stands where its character does" ) ) {

		figures_bench_close ( made );

		return;

	}

	const animation::ragdoll_part& one = plan.parts [ part ];
	stock::vector3 joint = at.joints [ part ].position;
	stock::vector3 along = stock::rotate ( at.bodies [ part ].rotation, { 0.0f, 1.0f, 0.0f } );
	float widest = 0.0f;
	float farthest = 0.0f;

	play::doll_lines_shape ( plan, at, part, shape );
	play::doll_lines_limits ( plan, at, part, limits );

	for ( const stock::vector3d& point : shape )
		farthest = stock::max ( farthest, stock::length ( stock::relative ( point, at.origin ) - at.bodies [ part ].position ) );

	for ( const stock::vector3d& point : limits ) {

		stock::vector3 reach = stock::relative ( point, at.origin ) - joint;
		float length = stock::length ( reach );

		if ( length > 0.01f )
			widest = stock::max ( widest, stock::acos ( stock::clamp ( stock::dot ( reach, along ) / length, -1.0f, 1.0f ) ) );

	}

	report.close ( farthest, stock::length ( one.b - one.a ) * 0.5f + one.radius, 0.001, "the capsule reaches half its length and its radius from its middle" );
	report.close ( stock::degrees ( widest ), 40.0, 1.0, "at rest the cone opens 40 degrees about the forearm" );
	limits.clear ( );
	play::doll_lines_limits ( plan, at, workshop::dolls_find ( plan, FIGURE_HIPS ), limits );
	report.expect ( limits.empty ( ), "the hips hang from nothing and have no limits" );
	figures_bench_close ( made );

}

void tests::dolls_are_picked_and_dragged_in_the_scene ( check& report ) {

	figures_bench made;

	if ( !dolls_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	made.at.animation = &shell.animation;
	shell.selected = made.hero;
	shell.animation.page = workshop::figure_page::RAGDOLL;

	world::world& game = made.bench.game;

	workshop::views_space_focus ( shell, game );

	workshop::handle_view view = workshop::views_space_view ( shell.scene.orbit, 0.0f, 0.0f, 1000.0f, 800.0f );
	workshop::doll_scene shown;

	if ( !report.expect ( workshop::views_doll_scene ( shell, game, shown ) && shown.part < 0, "the ragdoll is shown with no part picked" ) ) {

		figures_bench_close ( made );

		return;

	}

	auto put = [ & ] ( const stock::vector3d& at, float right, bool down ) {

		const double place [ 3 ] = { at.x, at.y, at.z };

		workshop::handling_screen ( view, place, shell.ui.pointer.x, shell.ui.pointer.y );
		shell.ui.pointer.x += right;
		shell.ui.pointer.down = down;

	};

	int32_t part = workshop::dolls_find ( shown.plan, FIGURE_SHIN_L );
	stock::vector3d middle = stock::offset ( shown.at.origin, shown.at.bodies [ part ].position );

	put ( middle, 400.0f, true );
	report.expect ( !workshop::views_doll_drag ( shell, game, view, true ), "a press beside the character picks no part" );
	put ( middle, 0.0f, true );
	report.expect ( workshop::views_doll_drag ( shell, game, view, true ) && shell.animation.doll.joint == FIGURE_SHIN_L, "one on the left shin picks it" );
	shell.ui.pointer.down = false;
	workshop::views_doll_drag ( shell, game, view, false );
	workshop::views_doll_scene ( shell, game, shown );

	stock::vector3d knobs [ 3 ];
	float radius = shown.plan.parts [ part ].radius;
	stock::vector3 a = shown.plan.parts [ part ].a;

	workshop::views_doll_knobs ( shown, view, knobs );
	put ( knobs [ 0 ], 0.0f, true );
	report.expect ( workshop::views_doll_drag ( shell, game, view, true ) && shell.animation.doll.hold == DOLLS_HOLD_A, "a press on a knob holds it" );

	float moved = 24.0f;
	float meters = moved * workshop::handling_arm ( view, &knobs [ 0 ].x ) / HANDLING_ARM;

	put ( knobs [ 0 ], moved, true );
	workshop::views_doll_drag ( shell, game, view, false );
	report.expect ( shell.animation.doll.trying && stock::near ( dolls_part_of ( dolls_plan ( report ), FIGURE_SHIN_L ).a, a, 0.0f ), "while it is dragged only the drawing changes" );
	shell.ui.pointer.down = false;
	workshop::views_doll_drag ( shell, game, view, false );

	animation::ragdoll_part dragged = dolls_part_of ( dolls_plan ( report ), FIGURE_SHIN_L );

	report.close ( stock::length ( dragged.a - a ), meters, 0.002, "let go, that end is as far off as the pointer went" );
	report.close ( dragged.radius, radius, 1e-6, "and the radius is kept" );
	report.expect ( !shell.animation.doll.trying && shell.animation.doll.hold == DOLLS_HOLD_NONE, "and nothing is held" );
	report.expect ( figures_act ( made, "edit_undo" ).fine && stock::near ( dolls_part_of ( dolls_plan ( report ), FIGURE_SHIN_L ).a, a, 0.0001f ), "the drag is one step to undo" );
	figures_bench_close ( made );

}

void tests::dolls_tests ( suite& into ) {

	into.add ( "dolls_parts_change_with_their_mirror", dolls_parts_change_with_their_mirror );
	into.add ( "dolls_refuse_what_no_ragdoll_can_have", dolls_refuse_what_no_ragdoll_can_have );
	into.add ( "dolls_parts_come_and_go", dolls_parts_come_and_go );
	into.add ( "dolls_fit_the_skin_again", dolls_fit_the_skin_again );
	into.add ( "dolls_limits_are_drawn_where_they_hold", dolls_limits_are_drawn_where_they_hold );
	into.add ( "dolls_are_picked_and_dragged_in_the_scene", dolls_are_picked_and_dragged_in_the_scene );

}