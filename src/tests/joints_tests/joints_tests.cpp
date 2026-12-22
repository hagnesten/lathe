#include "tests/joints_tests/joints_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/motioning_tests/motioning_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/motioning/motioning.h"
#include "workshop/views/joints/joints.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/scenes/scenes.h"

bool tests::joints_open ( check& report, joints_bench& bench, const char* clip ) {

	if ( !figures_bench_open ( report, bench.made ) )
		return false;

	figures_act ( bench.made, borrowing_line ( bench.made, "character_create", "clip=Walk" ).get ( ) );
	fonts::pixel_font_open ( bench.bytes, bench.font );
	workshop::shell_start ( bench.shell, &bench.made.bench.doc, bench.made.registry, bench.made.at, &bench.font, true );
	bench.shell.selected = bench.made.hero;
	workshop::shell_act ( bench.shell, stock::writer ( ).add ( borrowing_line ( bench.made, "animation_edit_3d", "clip=" ) ).add ( clip ).get ( ) );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );

	for ( const gui::node& one : bench.shell.ui.nodes ) {

		if ( one.kind != gui::node_kind::VIEWPORT || one.draw != workshop::views_motion_draw )
			continue;

		bench.view = one;

		return report.expect ( bench.view.height > 60.0f, "the Animation view shows the clip's joints" );

	}

	return report.expect ( false, "the Animation view is there" );

}

const animation::shelf_model* tests::joints_model ( ) {

	return animation::shelf_model_find ( "hero.glb" );

}

workshop::motion_box tests::joints_box ( const joints_bench& bench ) {

	const animation::shelf_model* model = joints_model ( );
	int32_t clip = animation::shelf_clip_find ( *model, bench.shell.animation.figure.clip.get ( ) );

	return workshop::views_motion_box ( bench.shell, bench.view.x, bench.view.y, bench.view.width, bench.view.height, model->clips [ clip ].length, 0 );

}

int32_t tests::joints_row ( joints_bench& bench, const char* joint, int32_t channel ) {

	const animation::shelf_model* model = joints_model ( );
	stock::list < workshop::motion_row > rows;
	int32_t wanted = animation::skeletons_find ( model->bones, joint );

	workshop::views_motion_rows ( bench.shell, world::scenes_find ( bench.made.bench.game, bench.made.hero ), *model, rows );

	for ( int32_t r = 0; r < rows.count ( ); r++ )
		if ( rows [ r ].joint == wanted && rows [ r ].channel == channel )
			return r;

	return -1;

}

float tests::joints_middle ( const joints_bench& bench, int32_t row ) {

	return joints_box ( bench ).rows_top + ( static_cast < float > ( row ) + 0.5f ) * MOTION_ROW - bench.shell.animation.figure_scroll;

}

void tests::joints_press ( joints_bench& bench, float x, float y, bool shift, bool twice ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = true;
	pointer.shift = shift;
	pointer.twice = twice;
	machining_pointer ( bench.shell, x, y, false, shift );
	workshop::shell_frame ( bench.shell, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, pointer );
	machining_pointer ( bench.shell, x, y, false, shift );

}

void tests::joints_drag ( joints_bench& bench, float x, float y, float to_x, float to_y ) {

	machining_pointer ( bench.shell, x, y, false, false );
	machining_pointer ( bench.shell, x, y, true, false );
	machining_pointer ( bench.shell, to_x, to_y, true, false );
	machining_pointer ( bench.shell, to_x, to_y, false, false );

}

void tests::joint_view_picks_and_moves_keys ( check& report ) {

	joints_bench bench;

	if ( !joints_open ( report, bench, "Run" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::joint_sheet& sheet = bench.shell.animation.joints;
	int32_t hips = joints_row ( bench, "Hips", -1 );
	int32_t steps = bench.made.bench.doc.at;

	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "animation_edit_3d", "joint=Spine channel=turn" ).get ( ) );

	int32_t spine = animation::skeletons_find ( joints_model ( )->bones, "Spine" );

	report.expect ( sheet.joint == spine && sheet.open.has ( spine ) && sheet.channel == MODEL_TURN, "animation_edit_3d opens a joint and picks its channel" );
	joints_press ( bench, bench.view.x + 60.0f, joints_middle ( bench, hips ), false, false );
	report.expect ( sheet.joint == animation::skeletons_find ( joints_model ( )->bones, "Hips" ), "clicking a row's name chooses it" );
	joints_press ( bench, bench.view.x + 60.0f, joints_middle ( bench, hips ), false, false );
	report.expect ( sheet.joint < 0, "and again lets it go" );
	report.expect ( joints_row ( bench, "Hips", MODEL_TURN ) < 0, "a joint starts closed" );
	joints_press ( bench, bench.view.x + bench.shell.look.space + 4.0f, joints_middle ( bench, hips ), false, false );

	int32_t move = joints_row ( bench, "Hips", MODEL_MOVE );

	if ( !report.expect ( move == hips + 1, "clicking its arrow opens its channels under it" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::motion_box box = joints_box ( bench );
	int32_t keys = motioning_keys ( "Run", "Hips", MODEL_MOVE );
	float y = joints_middle ( bench, move );

	joints_press ( bench, workshop::views_motion_x ( box, 0.3f ), y, false, false );
	report.expect ( sheet.picked.count ( ) == 1 && sheet.picked [ 0 ].channel == MODEL_MOVE && stock::abs ( sheet.picked [ 0 ].time - 0.3f ) < 0.001f, "clicking a key picks it" );
	report.expect ( stock::abs ( bench.shell.animation.figure.time - 0.3f ) < 0.001f && bench.made.bench.doc.at == steps, "and shows the pose at it, which is no step" );
	joints_press ( bench, workshop::views_motion_x ( box, 0.2f ), y, true, false );
	report.expect ( sheet.picked.count ( ) == 2, "Shift adds another" );
	joints_drag ( bench, workshop::views_motion_x ( box, 0.3f ), y, workshop::views_motion_x ( box, 0.34f ), y );

	const animation::shelf_model* model = joints_model ( );
	const animation::motion_clip* clip = model->motions.clips.count ( ) == 1 ? &model->motions.clips [ 0 ] : nullptr;

	if ( report.expect ( clip && clip->tracks.count ( ) == 1 && clip->tracks [ 0 ].keys.count ( ) == keys, "dragging one moves both, and only that track is kept in the file" ) )
		report.expect ( animation::motions_key_find ( clip->tracks [ 0 ], 0.34f ) >= 0 && animation::motions_key_find ( clip->tracks [ 0 ], 0.24f ) >= 0 && animation::motions_key_find ( clip->tracks [ 0 ], 0.3f ) < 0, "by the same four hundredths" );

	report.expect ( bench.made.bench.doc.at == steps + 1 && sheet.picked.count ( ) == 2 && stock::abs ( sheet.picked [ 1 ].time - 0.34f ) < 0.001f, "in one step, and both stay picked where they went" );
	workshop::shell_act ( bench.shell, "edit_undo" );
	report.expect ( joints_model ( )->motions.clips.empty ( ), "which undo takes back" );
	figures_bench_close ( bench.made );

}

void tests::joint_view_boxes_copies_and_deletes_keys ( check& report ) {

	joints_bench bench;

	if ( !joints_open ( report, bench, "Run" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::joint_sheet& sheet = bench.shell.animation.joints;
	workshop::motion_box box = joints_box ( bench );
	int32_t steps = bench.made.bench.doc.at;
	float top = joints_middle ( bench, 0 );
	float bottom = joints_middle ( bench, 1 );
	uint64_t selected = bench.shell.selected;

	report.expect ( !workshop::views_joints_shortcut ( bench.shell, "Ctrl+A" ), "before the keys are clicked the shortcuts are the scene's" );
	joints_drag ( bench, workshop::views_motion_x ( box, 0.15f ), top - 6.0f, workshop::views_motion_x ( box, 0.35f ), bottom + 6.0f );

	int32_t boxed = sheet.picked.count ( );
	bool inside = boxed > 0;

	for ( const workshop::joint_pick& pick : sheet.picked )
		inside = inside && pick.time > 0.15f && pick.time < 0.35f;

	report.expect ( boxed >= 4 && inside && bench.made.bench.doc.at == steps, "a box over two rows picks what is in it" );
	report.expect ( workshop::shell_shortcut ( bench.shell, "Ctrl+C" ) && sheet.copied.count ( ) == boxed && bench.made.bench.doc.at == steps, "Ctrl+C keeps them" );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "animation_edit_3d", "time=0.45" ).get ( ) );
	report.expect ( workshop::shell_shortcut ( bench.shell, "Ctrl+V" ) && bench.made.bench.doc.at == steps + 1, "Ctrl+V puts them at the playhead in one step" );

	const animation::shelf_model* model = joints_model ( );
	bool landed = model->motions.clips.count ( ) == 1;

	for ( int32_t t = 0; landed && t < model->motions.clips [ 0 ].tracks.count ( ); t++ )
		landed = animation::motions_key_find ( model->motions.clips [ 0 ].tracks [ t ], 0.45f ) >= 0 && animation::motions_key_find ( model->motions.clips [ 0 ].tracks [ t ], 0.55f ) >= 0;

	report.expect ( landed, "the first of each joint's at the playhead, the next as far behind it as before" );

	int32_t before = motioning_keys ( "Run", "Hips", MODEL_TURN ) + motioning_keys ( "Run", "Hips", MODEL_MOVE );

	report.expect ( workshop::shell_shortcut ( bench.shell, "Delete" ) && sheet.picked.empty ( ) && bench.made.bench.doc.at == steps + 2, "Delete takes the picked ones out in one step" );
	report.expect ( motioning_keys ( "Run", "Hips", MODEL_TURN ) + motioning_keys ( "Run", "Hips", MODEL_MOVE ) < before && world::scenes_find ( bench.made.bench.game, selected ).valid ( ), "and the character is still there" );
	figures_bench_close ( bench.made );

}

void tests::joint_view_types_values_and_makes_clips ( check& report ) {

	joints_bench bench;

	if ( !joints_open ( report, bench, "Walk" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::joint_sheet& sheet = bench.shell.animation.joints;

	report.expect ( joints_row ( bench, "Head", -1 ) < 0, "a joint the walk never moves has no row" );
	sheet.every = true;
	report.expect ( joints_row ( bench, "Head", -1 ) >= 0, "until all joints are shown" );
	sheet.every = false;
	sheet.making = true;
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );
	report.expect ( bench.shell.animation.figure.clip == "Clip 1" && joints_row ( bench, "Head", -1 ) >= 0, "New clip makes one, shows it and lists every joint" );

	workshop::motion_box box = joints_box ( bench );
	float x = workshop::views_motion_x ( box, 0.5f );
	int32_t steps = bench.made.bench.doc.at;

	joints_press ( bench, x, joints_middle ( bench, joints_row ( bench, "Hips", -1 ) ), false, true );
	report.expect ( motioning_keys ( "Clip 1", "Hips", MODEL_TURN ) == 2 && bench.made.bench.doc.at == steps + 1, "double-clicking a row keys the joint's turn there" );
	report.expect ( shell_node ( bench.shell, gui::node_kind::TEXT, "Hips" ) != nullptr && sheet.joint == animation::skeletons_find ( joints_model ( )->bones, "Hips" ), "and its name and values are in the bar" );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "motion_curve_set", "clip=\"Clip 1\" joint=Hips channel=turn times=\"0 0.5\" curve=smooth" ).get ( ) );

	stock::list < workshop::motion_row > rows;

	workshop::views_motion_rows ( bench.shell, world::scenes_find ( bench.made.bench.game, bench.made.hero ), *joints_model ( ), rows );
	report.expect ( motioning_keys ( "Clip 1", "Hips", MODEL_TURN ) > 2 && rows [ joints_row ( bench, "Hips", -1 ) ].times.count ( ) == 2, "eased, the row shows the two keys and not the samples between them" );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "animation_edit_3d", "time=0.5" ).get ( ) );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );

	const gui::node* field = nullptr;
	int32_t fields = 0;

	for ( const gui::node& one : bench.shell.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.y > bench.view.y - 40.0f && one.y < bench.view.y && one.x >= bench.view.x && one.x < bench.view.x + bench.view.width && ++fields == 2 )
			field = &one;

	if ( report.expect ( field != nullptr, "the bar has a field for each axis" ) ) {

		float fx = field->x + 8.0f;
		float fy = field->y + field->height * 0.5f;

		steps = bench.made.bench.doc.at;
		machining_pointer ( bench.shell, fx, fy, false, false );
		machining_pointer ( bench.shell, fx, fy, true, false );
		machining_pointer ( bench.shell, fx + 40.0f, fy, true, false );

		animation::pose posed;

		figures_pose ( bench.made, posed );

		stock::quaternion wanted = stock::from_euler ( stock::radians ( 20.0f ), 0.0f, 0.0f );
		int32_t hips = animation::skeletons_find ( joints_model ( )->bones, "Hips" );

		report.expect ( bench.made.bench.doc.at == steps && stock::angle_between ( posed.locals [ hips ].rotation, wanted ) < 0.01f, "dragging one turns the joint in the scene before anything is kept" );
		machining_pointer ( bench.shell, fx + 40.0f, fy, false, false );
		figures_pose ( bench.made, posed );
		report.expect ( bench.made.bench.doc.at == steps + 1 && stock::angle_between ( posed.locals [ hips ].rotation, wanted ) < 0.01f, "and letting go keys it in one step" );

	}

	figures_bench_close ( bench.made );

}

void tests::joint_view_zooms_where_the_pointer_is ( check& report ) {

	joints_bench bench;

	if ( !joints_open ( report, bench, "Run" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::motion_box box = joints_box ( bench );
	gui::pointer_state pointer;
	float x = workshop::views_motion_x ( box, 0.4f );

	pointer.x = x;
	pointer.y = bench.view.y + 8.0f;
	pointer.inside = true;
	pointer.wheel = 1.0f;

	for ( int32_t i = 0; i < 8; i++ )
		workshop::shell_frame ( bench.shell, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, pointer );

	workshop::motion_box near = joints_box ( bench );

	report.expect ( near.scale > box.scale * 5.0f && stock::abs ( workshop::views_motion_time ( near, x ) - 0.4f ) < 0.001f, "the wheel over the ruler zooms in, and the time under the pointer stays there" );
	report.expect ( !workshop::views_motion_inside ( near, workshop::views_motion_x ( near, 0.0f ) ), "times that no longer fit are left out" );
	pointer.wheel = -1.0f;

	for ( int32_t i = 0; i < 12; i++ )
		workshop::shell_frame ( bench.shell, MACHINING_TEST_WIDTH, MACHINING_TEST_HEIGHT, pointer );

	near = joints_box ( bench );
	report.expect ( near.scale == box.scale && near.offset == 0.0f, "zoomed out again the whole clip fits" );
	figures_bench_close ( bench.made );

}

bool tests::joints_curves ( joints_bench& bench, workshop::curving_sheet& out ) {

	out = workshop::curving_sheet ( );

	return workshop::views_curving_sheet ( bench.shell, world::scenes_find ( bench.made.bench.game, bench.made.hero ), *joints_model ( ), joints_box ( bench ), out );

}

void tests::joint_view_draws_curves_whole ( check& report ) {

	joints_bench bench;
	workshop::curving_sheet curves;

	if ( !joints_open ( report, bench, "Run" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	const char* keys [ 3 ] = { "time=0 value=\"0 0 0\"", "time=0.5 value=\"100 0 0\"", "time=1 value=\"250 0 0\"" };

	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "motion_clip_create", "name=Swing length=1.2" ).get ( ) );

	for ( const char* key : keys )
		workshop::shell_act ( bench.shell, stock::writer ( ).add ( borrowing_line ( bench.made, "motion_key_set", "clip=Swing joint=\"Thigh L\" channel=turn " ) ).add ( key ).get ( ) );

	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "animation_edit_3d", "clip=Swing joint=\"Thigh L\" channel=turn time=0.5" ).get ( ) );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );

	float rows = joints_box ( bench ).rows_bottom;

	report.expect ( !workshop::views_curving_shown ( bench.shell ), "the curves start hidden" );
	workshop::shell_act ( bench.shell, "animation_curves shown=true" );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );
	report.expect ( workshop::views_curving_shown ( bench.shell ) && joints_box ( bench ).rows_bottom < rows, "shown they take the lower part of the view" );

	if ( report.expect ( joints_curves ( bench, curves ), "the picked joint has a curve" ) ) {

		float leap = 0.0f;
		float aside = 0.0f;
		float wrong = 0.0f;

		for ( int32_t i = 1; i < curves.points.count ( ); i++ ) {

			const workshop::curving_point& point = curves.points [ i ];
			float value [ 4 ] = { };
			float back [ 4 ] = { };

			leap = stock::max ( leap, stock::abs ( point.value [ 0 ] - curves.points [ i - 1 ].value [ 0 ] ) );
			aside = stock::max ( aside, stock::max ( stock::abs ( point.value [ 1 ] ), stock::abs ( point.value [ 2 ] ) ) );
			animation::motions_sample ( curves.track, point.time, value );
			workshop::motioning_value_made ( MODEL_TURN, point.value, back );
			wrong = stock::max ( wrong, stock::angle_between ( { value [ 0 ], value [ 1 ], value [ 2 ], value [ 3 ] }, { back [ 0 ], back [ 1 ], back [ 2 ], back [ 3 ] } ) );

		}

		report.expect ( leap < 10.0f && aside < 0.1f && stock::abs ( curves.points.back ( ).value [ 0 ] - 250.0f ) < 0.1f, "a turn past a half circle is drawn as one line, without jumps" );
		report.expect ( wrong < 0.01f, "and every point on it is the turn the joint has" );

	}

	figures_bench_close ( bench.made );

}

void tests::joint_view_drags_curves ( check& report ) {

	joints_bench bench;
	workshop::curving_sheet curves;

	if ( !joints_open ( report, bench, "Run" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "motion_clip_create", "name=Swing length=1" ).get ( ) );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "motion_key_set", "clip=Swing joint=\"Thigh L\" channel=turn time=0 value=\"0 -20 10\"" ).get ( ) );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "motion_key_set", "clip=Swing joint=\"Thigh L\" channel=turn time=0.5 value=\"60 -20 10\"" ).get ( ) );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "motion_curve_set", "clip=Swing joint=\"Thigh L\" channel=turn times=0 curve=bezier" ).get ( ) );
	workshop::shell_act ( bench.shell, borrowing_line ( bench.made, "animation_edit_3d", "clip=Swing joint=\"Thigh L\" channel=turn time=0" ).get ( ) );
	workshop::shell_act ( bench.shell, "animation_curves shown=true" );
	machining_pointer ( bench.shell, 0.0f, 0.0f, false, false );

	if ( !report.expect ( joints_curves ( bench, curves ), "the picked joint has a curve" ) ) {

		figures_bench_close ( bench.made );

		return;

	}

	workshop::motion_box box = joints_box ( bench );
	int32_t steps = bench.made.bench.doc.at;
	float x = workshop::views_motion_x ( box, 0.5f );
	float y = workshop::views_curving_y ( curves, box, 60.0f );
	float to_y = workshop::views_curving_y ( curves, box, 45.0f );

	joints_drag ( bench, x, y, x, to_y );
	report.expect ( bench.made.bench.doc.at == steps + 1 && joints_curves ( bench, curves ) && curves.track.keys.count ( ) == 2, "dragging a key on its curve is one step and makes no other key" );

	const workshop::curving_point& end = curves.points.back ( );

	report.expect ( stock::abs ( end.value [ 0 ] - 45.0f ) < 0.1f && stock::abs ( end.value [ 1 ] + 20.0f ) < 0.1f && stock::abs ( end.value [ 2 ] - 10.0f ) < 0.1f, "only the axis dragged changes, by as much as it was dragged" );
	report.expect ( bench.shell.animation.figure.time == 0.5f, "and the scene shows the key" );

	float hx = 0.0f;
	float hy = 0.0f;

	workshop::views_curving_handle ( curves, box, 0, 0, 0, hx, hy );
	joints_drag ( bench, hx, hy, workshop::views_motion_x ( box, 0.4f ), hy );
	joints_curves ( bench, curves );
	report.expect ( bench.made.bench.doc.at == steps + 2 && stock::abs ( curves.track.keys [ 0 ].handles [ 0 ] - 0.8f ) < 0.02f && stock::abs ( curves.track.keys [ 0 ].handles [ 1 ] ) < 0.02f && curves.track.keys [ 0 ].handles [ 2 ] > 0.6f, "dragging a handle bends the curve in one step and leaves the other handle" );

	workshop::curving_place letter = workshop::views_curving_legend ( bench.shell, box, 0 );

	joints_press ( bench, letter.x + 2.0f, letter.middle, false, false );
	joints_curves ( bench, curves );
	report.expect ( bench.shell.animation.joints.hidden == 1 && curves.high < 30.0f && bench.made.bench.doc.at == steps + 2, "a click on x hides that curve and gives the others the room" );
	figures_bench_close ( bench.made );

}

void tests::joints_tests ( suite& into ) {

	into.add ( "joint_view_draws_curves_whole", joint_view_draws_curves_whole );
	into.add ( "joint_view_drags_curves", joint_view_drags_curves );
	into.add ( "joint_view_picks_and_moves_keys", joint_view_picks_and_moves_keys );
	into.add ( "joint_view_boxes_copies_and_deletes_keys", joint_view_boxes_copies_and_deletes_keys );
	into.add ( "joint_view_types_values_and_makes_clips", joint_view_types_values_and_makes_clips );
	into.add ( "joint_view_zooms_where_the_pointer_is", joint_view_zooms_where_the_pointer_is );

}