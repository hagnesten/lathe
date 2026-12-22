#include "tests/grips_tests/grips_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/wiring_tests/wiring_tests.h"
#include "workshop/grips/grips.h"
#include "workshop/journal/journal.h"
#include "workshop/views/grips/grips.h"
#include "workshop/views/space/space.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/wiring/wiring.h"
#include "play/characters/characters.h"
#include "play/wiring/wiring.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/system/system.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/writer/writer.h"

void tests::grips_read_write_and_refuse ( check& report ) {

	animation::wiring made;
	animation::wiring again;
	stock::text first;
	stock::text second;

	if ( !wiring_open ( report, "{ \"controls\": [ { \"name\": \"sway\" }, { \"name\": \"crouch\", \"least\": -1, \"most\": 1 } ], \"grips\": [ { \"name\": \"hips\", \"joint\": \"Hips\", \"y\": \"crouch\", \"travel\": [ 1, -0.5, 1 ], \"offset\": [ 0, 0.1, 0 ] } ] }", made ) )
		return;

	animation::wiring_write ( made, first );

	if ( !wiring_open ( report, first.get ( ), again ) )
		return;

	animation::wiring_write ( again, second );
	report.expect ( first == second && again.grips.count ( ) == 1 && again.grips [ 0 ].controls [ 1 ] == 1 && again.grips [ 0 ].controls [ 0 ] == -1 && again.grips [ 0 ].travel [ 1 ] == -0.5f && again.grips [ 0 ].offset [ 1 ] == 0.1f, "a rig with a grip reads back as it was written" );
	report.expect ( animation::grips_value ( made, made.grips [ 0 ], 1, 0.0f, -0.125f ) == 0.5f && animation::grips_value ( made, made.grips [ 0 ], 1, 0.0f, -3.0f ) == 1.0f, "a quarter of its travel is a quarter of the control's range, and it stops at the end" );
	animation::wiring_drop ( made, animation::wiring_from::CONTROL, 0 );
	report.expect ( made.grips [ 0 ].controls [ 1 ] == 0, "a grip keeps its control when one before it is removed" );
	animation::wiring_drop ( made, animation::wiring_from::CONTROL, 0 );
	report.expect ( made.grips [ 0 ].controls [ 1 ] == -1, "and lets go of one that is" );
	wiring_refused ( report, "{ \"grips\": [ { \"name\": \"hips\", \"x\": \"sway\" } ] }", "x of grip hips names sway, which is no control" );
	wiring_refused ( report, "{ \"grips\": [ { \"name\": \"hips\", \"travel\": [ 1, 0, 1 ] } ] }", "grip hips needs a travel other than 0 along each axis" );
	wiring_refused ( report, "{ \"grips\": [ { \"name\": \"hips\", \"travel\": [ 1, 1 ] } ] }", "the travel and offset of grip hips are three numbers each" );
	wiring_refused ( report, "{ \"grips\": [ { \"name\": \"hips\" }, { \"name\": \"hips\" } ] }", "the rig already has a grip named hips" );
	wiring_refused ( report, "{ \"grips\": [ { } ] }", "a grip needs a name" );

}

bool tests::grips_bench_open ( check& report, figures_bench& made ) {

	if ( !figures_bench_open ( report, made ) )
		return false;

	const world::world& in = *made.bench.doc.in;
	const animation::shelf_model* model = play::characters_model ( in, world::scenes_find ( in, made.hero ) );

	if ( !report.expect ( model && !model->failed, "the character has a model" ) )
		return false;

	stock::text hips = workshop::actions_quoted ( model->bones.joints [ FIGURE_HIPS ].name );
	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );

	figures_act ( made, stock::writer ( ).add ( "character_create" ).add ( hero ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "rig_create_3d path=hero.rig" ).add ( hero ).get ( ) );
	figures_act ( made, "rig_control_add path=hero.rig name=crouch" );
	figures_act ( made, "rig_control_add path=hero.rig name=other" );
	figures_act ( made, "rig_node_add path=hero.rig kind=multiply name=depth" );
	figures_act ( made, "rig_node_add path=hero.rig kind=combine name=down" );
	figures_act ( made, stock::writer ( ).add ( "rig_node_add path=hero.rig kind=move name=sink joint=" ).add ( hips ).get ( ) );
	figures_act ( made, "rig_node_set path=hero.rig node=depth input=a value=crouch" );
	figures_act ( made, "rig_node_set path=hero.rig node=depth input=b value=-0.5" );
	figures_act ( made, "rig_node_set path=hero.rig node=down input=y value=depth" );
	figures_act ( made, "rig_node_set path=hero.rig node=sink input=by value=down" );

	workshop::action_result grip = figures_act ( made, stock::writer ( ).add ( "rig_grip_add path=hero.rig name=hips y=crouch travel=\"1 -0.5 1\" joint=" ).add ( hips ).get ( ) );

	return report.expect ( grip.fine, grip.message.get ( ) );

}

lathe::rig_3d tests::grips_rig ( const figures_bench& made ) {

	const world::world& in = *made.bench.doc.in;
	lathe::rig_3d rig;

	world::cells_read ( in, world::scenes_find ( in, made.hero ), in.types.rig_3d, rig );

	return rig;

}

void tests::grip_actions_edit_the_file_and_undo ( check& report ) {

	figures_bench made;

	if ( !grips_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::text before = wiring_file ( made );
	int32_t steps = made.bench.doc.at;

	report.expect ( figures_act ( made, "rig_grip_set path=hero.rig grip=hips name=pelvis x=other offset=\"0 0.2 0\"" ).fine, "a grip is changed" );

	const animation::wiring_grip& one = wiring_kept ( )->grips [ 0 ];

	report.expect ( one.name == "pelvis" && one.controls [ 0 ] == 1 && one.controls [ 1 ] == 0 && one.offset [ 1 ] == 0.2f && one.travel [ 1 ] == -0.5f, "and what is left out stays" );
	report.expect ( figures_act ( made, "rig_grip_set path=hero.rig grip=pelvis x=none" ).fine && wiring_kept ( )->grips [ 0 ].controls [ 0 ] == -1, "none lets go of a control" );
	report.expect ( !figures_act ( made, "rig_grip_set path=hero.rig grip=pelvis x=nothing" ).fine && !figures_act ( made, "rig_grip_set path=hero.rig grip=pelvis travel=\"1 0 1\"" ).fine && !figures_act ( made, "rig_grip_set path=hero.rig grip=pelvis travel=2" ).fine && !figures_act ( made, "rig_grip_add path=hero.rig name=pelvis joint=Hips" ).fine && !figures_act ( made, "rig_grip_remove path=hero.rig grip=hips" ).fine, "names that are not there or taken and a travel of 0 are refused" );
	report.expect ( figures_act ( made, "rig_grip_remove path=hero.rig grip=pelvis" ).fine && wiring_kept ( )->grips.empty ( ), "a grip is removed" );

	while ( made.bench.doc.at > steps && workshop::journal_undo ( made.bench.doc ) )
		continue;

	report.expect ( wiring_file ( made ) == before, "undoing every step gives the file back" );
	figures_bench_close ( made );

}

void tests::grips_drag_controls_in_the_scene_view ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !grips_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	workshop::shell_act ( shell, "view_show view=scene" );
	shell.scene.space = true;

	for ( int32_t i = 0; i < 4; i++ )
		machining_pointer ( shell, 0.0f, 0.0f, false, false );

	const world::world& in = *made.bench.doc.in;
	const gui::node* scene = nullptr;
	world::entity one;
	const animation::shelf_wiring* rig = workshop::views_grips_rig ( shell, in, one );
	double center [ 3 ] = { };
	double lower [ 3 ] = { };
	float from [ 2 ] = { };
	float to [ 2 ] = { };
	graphics::canvas paint;
	int32_t painted = 0;

	for ( const gui::node& each : shell.ui.nodes )
		if ( each.kind == gui::node_kind::VIEWPORT && each.draw == workshop::views_space_draw )
			scene = &each;

	if ( !report.expect ( scene && rig && workshop::views_grips_center ( in, one, *rig, 0, center ), "the selected character's grip shows in the scene view" ) ) {

		figures_bench_close ( made );

		return;

	}

	workshop::handle_view view = workshop::views_space_view ( shell.scene.orbit, scene->x, scene->y, scene->width, scene->height );
	int32_t steps = made.bench.doc.at;

	lower [ 0 ] = center [ 0 ];
	lower [ 1 ] = center [ 1 ] - 0.25;
	lower [ 2 ] = center [ 2 ];
	workshop::handling_screen ( view, center, from [ 0 ], from [ 1 ] );
	workshop::handling_screen ( view, lower, to [ 0 ], to [ 1 ] );
	graphics::canvas_begin ( paint, static_cast < int32_t > ( shell.ui.width ), static_cast < int32_t > ( shell.ui.height ) );
	workshop::views_grips_draw ( shell, in, view, paint );

	for ( const graphics::shape& each : paint.shapes.requests )
		if ( each.size [ 0 ] == GRIPS_SIDE && stock::abs ( each.center [ 0 ] - from [ 0 ] ) <= 1.0f && stock::abs ( each.center [ 1 ] - from [ 1 ] ) <= 1.0f )
			painted++;

	report.expect ( painted == 1, "the grip is painted on its joint" );
	machining_pointer ( shell, from [ 0 ], from [ 1 ], false, false );
	report.expect ( shell.scene.grip_hot == 0, "the grip lights up under the pointer" );
	wiring_drag ( shell, from, to );

	float crouch = grips_rig ( made ).get ( "crouch" );

	report.expect ( stock::abs ( crouch - 0.5f ) < 0.01f && made.bench.doc.at == steps + 1, stock::writer ( ).add ( "dragging it 0.25 m down sets a control that travels 0.5 m to a half, in one step: " ).real ( crouch ).get ( ) );
	report.expect ( grips_rig ( made ).find ( animation::machines_key ( "other" ) ) < 0, "and sets no other control" );

	double after [ 3 ] = { };
	float at [ 2 ] = { };

	workshop::views_grips_center ( in, one, *rig, 0, after );
	workshop::handling_screen ( view, after, at [ 0 ], at [ 1 ] );
	report.expect ( stock::abs ( at [ 1 ] - to [ 1 ] ) < 2.0f, "the grip stays under the pointer as the hips go down" );
	report.expect ( shell.selected == made.hero, "the character stays selected" );
	report.expect ( workshop::journal_undo ( made.bench.doc ) && grips_rig ( made ).get ( "crouch" ) == 0.0f, "one undo takes the drag back" );
	steps = made.bench.doc.at;
	machining_pointer ( shell, from [ 0 ], from [ 1 ], false, false );
	machining_pointer ( shell, from [ 0 ], from [ 1 ], false, false );
	wiring_drag ( shell, from, from );
	report.expect ( made.bench.doc.at == steps, "a click without a drag is no step" );
	figures_bench_close ( made );

}

void tests::grips_key_what_they_drag_when_recording ( check& report ) {

	figures_bench made;
	workshop::animation_state view;
	workshop::dock_layout layout;
	workshop::grip_drag drag;

	if ( !grips_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	made.at.animation = &view;
	made.at.layout = &layout;

	const world::world& in = *made.bench.doc.in;
	stock::text hero = stock::writer ( ).add ( " id=@" ).natural ( made.hero ).take ( );
	workshop::action_result clip = figures_act ( made, stock::writer ( ).add ( "animation_clip_create" ).add ( hero ).add ( " name=Duck length=1" ).get ( ) );
	stock::text said;

	figures_act ( made, stock::writer ( ).add ( "animation_edit id=" ).add ( clip.value ).get ( ) );
	figures_act ( made, "animation_record" );
	figures_act ( made, stock::writer ( ).add ( "rig_set" ).add ( hero ).add ( " name=other value=1" ).get ( ) );
	figures_act ( made, stock::writer ( ).add ( "rig_set" ).add ( hero ).add ( " name=crouch value=0" ).get ( ) );
	figures_act ( made, "animation_time time=1" );

	int32_t steps = made.bench.doc.at;
	bool begun = workshop::grips_begin ( in, world::scenes_find ( in, made.hero ), 0, drag );

	report.expect ( begun && workshop::grips_drag ( made.at, drag, { 0.3f, -0.1f, 0.0f } ) && workshop::grips_drag ( made.at, drag, { 0.0f, -0.25f, 0.0f } ), "a grip is dragged in two moves" );
	report.expect ( grips_rig ( made ).get ( "crouch" ) == 0.5f && grips_rig ( made ).get ( "other" ) == 1.0f, "the character shows the drag over what the clip plays" );
	report.expect ( workshop::grips_end ( made.at, drag, said ) && said == "keyed hips", said.get ( ) );
	report.expect ( made.bench.doc.at == steps + 1, "keying it is one step" );
	figures_act ( made, "animation_time time=0.5" );
	report.expect ( stock::abs ( grips_rig ( made ).get ( "crouch" ) - 0.25f ) < 1.0e-5f, "and half way there the control is half way" );
	figures_bench_close ( made );

}

void tests::grips_show_in_the_rig_view ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > plain_bytes;
	fonts::face font;
	fonts::face plain;

	if ( !grips_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	workshop::shell_act ( shell, "rig_edit path=hero.rig grip=hips" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Grips" ) && shell_node ( shell, gui::node_kind::TEXT, "Along y" ) && shell_node ( shell, gui::node_kind::FIELD, "1.0 -0.5 1.0" ), "the Rig view lists the grips, and what the picked one sets" );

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

	figures_bench_close ( made );

}

void tests::grips_tests ( suite& into ) {

	into.add ( "grips_read_write_and_refuse", grips_read_write_and_refuse );
	into.add ( "grip_actions_edit_the_file_and_undo", grip_actions_edit_the_file_and_undo );
	into.add ( "grips_drag_controls_in_the_scene_view", grips_drag_controls_in_the_scene_view );
	into.add ( "grips_key_what_they_drag_when_recording", grips_key_what_they_drag_when_recording );
	into.add ( "grips_show_in_the_rig_view", grips_show_in_the_rig_view );

}