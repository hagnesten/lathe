#include "tests/space_tests/space_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/drawing/drawing.h"
#include "world/scenes/scenes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::space_boxes_are_hit_by_rays ( check& report ) {

	world::placed_transform placed;
	const double from [ 3 ] = { 0.0, 0.0, 5.0 };
	const float ahead [ 3 ] = { 0.0f, 0.0f, -1.0f };
	const float aside [ 3 ] = { 1.0f, 0.0f, 0.0f };
	float distance = 0.0f;

	report.expect ( workshop::views_space_hit_box ( placed, 0.0f, from, ahead, distance ) && stock::abs ( distance - 4.5f ) < 0.001f, "a ray straight at a unit cube meets its near face" );
	report.expect ( !workshop::views_space_hit_box ( placed, 0.0f, from, aside, distance ), "and a ray going past it misses" );

	placed.scale = { 4.0f, 1.0f, 1.0f };
	placed.position.x = 1.5;

	const double beside [ 3 ] = { -0.4, 0.0, 5.0 };

	report.expect ( workshop::views_space_hit_box ( placed, 0.0f, beside, ahead, distance ), "a stretched box is hit where its scale reaches" );

	placed.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::pi_float * 0.5f );
	report.expect ( !workshop::views_space_hit_box ( placed, 0.0f, beside, ahead, distance ), "and turned a quarter, it no longer is" );
	report.expect ( workshop::views_space_hit_box ( placed, 0.6f, from, aside, distance ) == false && workshop::views_space_hit_box ( world::placed_transform ( ), 0.6f, from, ahead, distance ) && stock::abs ( distance - 4.7f ) < 0.001f, "a gizmo's box has its own size, whatever the scale" );

}

void tests::space_view_orbits_picks_and_moves ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( made.scene_3d && made.orbit.framed && found, "a scene with solids opens the scene view in 3D, framed on them" ) )
		return;

	gui::node view = *found;
	float middle_x = view.x + view.width * 0.5f;
	float middle_y = view.y + view.height * 0.5f;

	report.expect ( stock::abs ( made.orbit.pivot [ 1 ] - 0.5 ) < 0.001 && made.orbit.distance > 1.0f, "the orbit turns about the middle of the solids" );

	float before = made.orbit.distance;

	shell_pointer ( made, middle_x, middle_y, false, false, 1.0f );
	report.expect ( made.orbit.distance < before, "the wheel moves the eye nearer" );

	float yaw = made.orbit.yaw;

	made.ui.pointer.right = false;

	gui::pointer_state turning;

	turning.x = middle_x;
	turning.y = middle_y;
	turning.inside = true;
	turning.panning = true;
	turning.right = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, turning );
	turning.x += 40.0f;
	workshop::shell_frame ( made, 1280.0f, 720.0f, turning );
	turning.panning = false;
	turning.right = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, turning );
	report.expect ( made.orbit.yaw != yaw, "dragging with the right button turns the view about the middle" );

	made.orbit.yaw = 0.0f;
	made.orbit.pitch = 0.5f;
	shell_frame_point ( made, middle_x, middle_y, false );
	shell_frame_point ( made, middle_x, middle_y, true );
	report.expect ( made.selected == crate, "a click on a solid selects it" );

	int32_t steps = bench.doc.at;

	shell_frame_point ( made, middle_x + 60.0f, middle_y, true );
	shell_frame_point ( made, middle_x + 120.0f, middle_y, true );
	shell_frame_point ( made, middle_x + 120.0f, middle_y, false );

	world::entity one = world::scenes_find ( bench.game, crate );
	double placed [ 3 ] = { };

	stock::bytes_copy ( placed, world::world_read ( bench.game, one, bench.game.types.position ), 24 );
	report.expect ( placed [ 0 ] > 0.2 && stock::abs ( placed [ 1 ] - 0.5 ) < 0.001 && bench.doc.at == steps + 1, "dragging it moves it along the ground as one step, keeping its height" );

	workshop::shell_act ( made, "edit_undo" );
	stock::bytes_copy ( placed, world::world_read ( bench.game, one, bench.game.types.position ), 24 );
	report.expect ( stock::abs ( placed [ 0 ] ) < 0.001, "and one undo puts it back" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SELECTABLE, "2D" );
	report.expect ( !made.scene_3d, "the 2D button turns the scene view back to 2D" );

}

void tests::space_makes_3d_objects ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result ball = workshop::actions_command ( registry, at, "entity_create_3d kind=sphere" );
	world::entity made = ball.fine ? world::scenes_find ( bench.game, workshop::actions_id ( ball.value.get ( ) ) ) : world::entity ( );
	uint32_t shape = 9;
	double placed [ 3 ] = { };

	if ( !report.expect ( made.valid ( ) && ball.message == "created a sphere", "entity_create_3d makes a sphere" ) )
		return;

	stock::bytes_copy ( &shape, world::world_read ( bench.game, made, bench.game.types.mesh_3d ), 4 );
	stock::bytes_copy ( placed, world::world_read ( bench.game, made, bench.game.types.position ), 24 );
	report.expect ( shape == 1 && stock::abs ( placed [ 1 ] - 0.5 ) < 0.001 && bench.doc.at == steps + 1, "standing on the ground, as one step" );

	workshop::action_result eye = workshop::actions_command ( registry, at, "entity_create_3d kind=camera" );
	workshop::action_result sun = workshop::actions_command ( registry, at, "entity_create_3d kind=light" );
	world::entity camera = eye.fine ? world::scenes_find ( bench.game, workshop::actions_id ( eye.value.get ( ) ) ) : world::entity ( );
	world::entity light = sun.fine ? world::scenes_find ( bench.game, workshop::actions_id ( sun.value.get ( ) ) ) : world::entity ( );

	report.expect ( camera.valid ( ) && world::world_has ( bench.game, camera, bench.game.types.camera_3d ) && light.valid ( ) && world::world_has ( bench.game, light, bench.game.types.light_3d ), "and a camera and a sun" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_3d kind=teapot" ).fine, "an unknown kind is refused" );
	report.expect ( workshop::views_space_wanted ( bench.game, bench.doc.scene ), "a scene with them opens the scene view in 3D" );

}

void tests::space_opens_code_in_visual_studio ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;

	workshop::actions_builtin ( registry );
	report.expect ( !workshop::actions_command ( registry, at, "code_open" ).fine, "with no game code there is nothing to open" );

	at.studio = stock::text ( "C:/games/glean/glean.sln" );

	workshop::action_result whole = workshop::actions_command ( registry, at, "code_open" );
	workshop::action_result one = workshop::actions_command ( registry, at, "code_open file=\"C:/games/glean/rules.cpp\" line=42" );

	report.expect ( whole.fine && whole.value == "\"C:/games/glean/glean.sln\"", "code_open opens the game's solution" );
	report.expect ( one.fine && one.value == "/Edit \"C:/games/glean/rules.cpp\" /Command \"Edit.GoTo 42\"", "or one file at a line, in the Visual Studio already open" );
	report.expect ( whole.message.starts ( "Visual Studio would open" ), "without the editor's window it only says what it would run, so tests open nothing" );
	report.expect ( workshop::actions_find ( registry, "code_open" )->menu == "Game/Open in Visual Studio", "it is in the Game menu" );

}

void tests::space_tests ( suite& into ) {

	into.add ( "space_boxes_are_hit_by_rays", space_boxes_are_hit_by_rays );
	into.add ( "space_makes_3d_objects", space_makes_3d_objects );
	into.add ( "space_opens_code_in_visual_studio", space_opens_code_in_visual_studio );
	into.add ( "space_view_orbits_picks_and_moves", space_view_orbits_picks_and_moves );

}