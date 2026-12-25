#include "tests/space_tests/space_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "workshop/project/project.h"
#include "play/drawing/drawing.h"
#include "workshop/editors/editors.h"
#include "workshop/measuring/measuring.h"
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

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( made.scene.space && made.scene.orbit.framed && found, "a scene with solids opens the scene view in 3D, framed on them" ) )
		return;

	gui::node view = *found;
	float middle_x = view.x + view.width * 0.5f;
	float middle_y = view.y + view.height * 0.5f;

	report.expect ( stock::abs ( made.scene.orbit.pivot [ 1 ] - 0.5 ) < 0.001 && made.scene.orbit.distance > 1.0f, "the orbit turns about the middle of the solids" );

	float before = made.scene.orbit.distance;

	shell_pointer ( made, middle_x, middle_y, false, false, 1.0f );
	report.expect ( made.scene.orbit.distance < before, "the wheel moves the eye nearer" );

	float yaw = made.scene.orbit.yaw;
	workshop::scene_orbit kept = made.scene.orbit;
	double eye [ 3 ] = { };
	double looked [ 3 ] = { };

	made.ui.pointer.right = false;
	workshop::views_space_eye ( made.scene.orbit, eye );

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
	workshop::views_space_eye ( made.scene.orbit, looked );
	report.expect ( made.scene.orbit.yaw != yaw && stock::abs ( looked [ 0 ] - eye [ 0 ] ) < 1.0e-4 && stock::abs ( looked [ 1 ] - eye [ 1 ] ) < 1.0e-4 && stock::abs ( looked [ 2 ] - eye [ 2 ] ) < 1.0e-4, "dragging with the right button looks around from where the eye stands" );

	int32_t untouched = bench.doc.at;

	made.scene.orbit = kept;
	turning.x = middle_x;
	turning.down = true;
	turning.alt = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, turning );
	turning.x += 40.0f;
	workshop::shell_frame ( made, 1280.0f, 720.0f, turning );
	turning.down = false;
	turning.alt = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, turning );
	report.expect ( made.scene.orbit.yaw != kept.yaw && made.scene.orbit.pivot [ 1 ] == kept.pivot [ 1 ] && made.selected == 0 && bench.doc.at == untouched, "Alt and a left drag turn the view about the point it looks at, picking nothing" );

	made.scene.orbit = kept;
	made.scene.orbit.yaw = 0.0f;
	made.scene.orbit.pitch = 0.5f;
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
	report.expect ( !made.scene.space, "the 2D button turns the scene view back to 2D" );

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

	workshop::action_result bulb = workshop::actions_command ( registry, at, "entity_create_3d kind=point_light" );
	workshop::action_result torch = workshop::actions_command ( registry, at, "entity_create_3d kind=spot_light" );
	world::entity point = bulb.fine ? world::scenes_find ( bench.game, workshop::actions_id ( bulb.value.get ( ) ) ) : world::entity ( );
	world::entity spot = torch.fine ? world::scenes_find ( bench.game, workshop::actions_id ( torch.value.get ( ) ) ) : world::entity ( );
	uint32_t point_kind = 0;
	uint32_t spot_kind = 0;
	float cone = 0.0f;

	if ( point.valid ( ) && spot.valid ( ) ) {

		stock::bytes_copy ( &point_kind, world::world_read ( bench.game, point, bench.game.types.light_3d ), 4 );
		stock::bytes_copy ( &spot_kind, world::world_read ( bench.game, spot, bench.game.types.light_3d ), 4 );
		cone = reinterpret_cast < const lathe::light_3d* > ( world::world_read ( bench.game, spot, bench.game.types.light_3d ) )->cone;

	}

	report.expect ( point_kind == TYPES_LIGHT_POINT && spot_kind == TYPES_LIGHT_SPOT && cone == 50.0f, "a point light and a spot light are made with their kind, and the spot with its cone" );

	graphics::mesh_light lit;
	stock::vector3d origin = { 0.0, 0.0, 0.0 };

	play::drawing_light ( bench.game, origin, { }, lit );
	report.expect ( lit.lamps.count ( ) == 2 && lit.lamps [ 0 ].range > 0.0f && ( lit.lamps [ 0 ].kind != lit.lamps [ 1 ].kind ), "the drawer gathers both, the sun staying the sun" );

	workshop::action_result heaven = workshop::actions_command ( registry, at, "entity_create_3d kind=sky" );
	workshop::action_result card = workshop::actions_command ( registry, at, "entity_create_3d kind=sprite" );
	workshop::action_result breeze = workshop::actions_command ( registry, at, "entity_create_3d kind=wind" );
	workshop::action_result leaf = workshop::actions_command ( registry, at, "entity_create_3d kind=card" );
	graphics::wind_state wind;

	play::drawing_wind_read ( bench.game, wind );
	report.expect ( breeze.fine && leaf.fine && wind.strength == 1.0f && wind.toward [ 1 ] == -1.0f, "wind that blows away from the camera, and a card for it to move" );

	world::entity sky = heaven.fine ? world::scenes_find ( bench.game, workshop::actions_id ( heaven.value.get ( ) ) ) : world::entity ( );
	world::entity sprite = card.fine ? world::scenes_find ( bench.game, workshop::actions_id ( card.value.get ( ) ) ) : world::entity ( );
	stock::list < graphics::mesh_item > items;

	play::drawing_light ( bench.game, origin, { }, lit );
	play::drawing_sprites_gather ( bench.game, origin, { 0.0f, 0.0f, -1.0f }, LATHE_LAYERS_ALL, items );
	report.expect ( sky.valid ( ) && world::world_has ( bench.game, sky, bench.game.types.sky_3d ) && lit.sky, "a sky is made and lights the scene" );
	report.expect ( sprite.valid ( ) && items.count ( ) == 1 && items [ 0 ].shape == graphics::solid::CARD && items [ 0 ].picture.empty ( ), "and a sprite card, plain until it is given a picture" );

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

	workshop::action_result workspace = workshop::actions_command ( registry, at, "code_open editor=vscode" );
	workshop::action_result line = workshop::actions_command ( registry, at, "code_open file=\"C:/games/glean/rules.cpp\" line=42 editor=vscode" );

	report.expect ( workspace.fine && workspace.value == "\"C:/games/glean/glean.code-workspace\"" && workspace.message.starts ( "VS Code would open" ), "VS Code opens the workspace beside the solution" );
	report.expect ( line.fine && line.value == "\"C:/games/glean/glean.code-workspace\" --goto \"C:/games/glean/rules.cpp:42\"", "or one file at a line, with the game's workspace around it" );

	int32_t picked = EDITORS_CODE;

	at.code_editor = &picked;
	report.expect ( workshop::actions_command ( registry, at, "code_open" ).value == workspace.value && workshop::actions_command ( registry, at, "code_open editor=studio" ).value == whole.value, "the editor picked in the settings is used, unless the action names one" );
	report.expect ( whole.message.find ( "glean.sln" ) < 0, "what it would run comes once, as its value, since MCP and lathe do write the value after the message" );
	report.expect ( workshop::actions_find ( registry, "code_open" )->menu == "Game/Open/Open in code editor", "it is in the Game menu" );

}

void tests::space_finds_code_in_the_games_folder ( check& report ) {

	needs_bench bench;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::text > files;
	stock::list < int32_t > lines;
	stock::text why;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	workshop::actions_builtin ( registry );
	at.game = &opened;
	at.code_file = &files;
	at.code_line = &lines;

	stock::text whole = stock::path_join ( bench.game, "module/rules.cpp" );

	report.expect ( stock::path_is_absolute ( workshop::editors_place ( at, "module/rules.cpp" ) ) && os::file_exists ( workshop::editors_place ( at, "module/rules.cpp" ) ), "a file is looked for in the game's folder, wherever Lathe was started" );
	report.expect ( workshop::editors_place ( at, whole.get ( ) ) == whole, "a whole path stays as it is" );
	report.expect ( workshop::editors_place ( at, "module/nothing.cpp" ) == "module/nothing.cpp" && workshop::editors_place ( at, nullptr ).empty ( ), "and one that is nowhere is named as it was given" );

}

void tests::space_keys_drag ( workshop::shell& made, float x, float y, bool down, const char* keys ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;

	for ( int32_t i = 0; keys [ i ]; i++ ) {

		pointer.control = pointer.control || keys [ i ] == '^';
		pointer.shift = pointer.shift || keys [ i ] == '+';

		if ( keys [ i ] >= 'A' && keys [ i ] <= 'Z' )
			pointer.letters |= 1u << ( keys [ i ] - 'A' );

	}

	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

stock::vector3d tests::space_position ( const world::world& in, uint64_t id ) {

	world::entity one = world::scenes_find ( in, id );
	stock::vector3d made;

	if ( one.valid ( ) && world::world_has ( in, one, in.types.position ) )
		stock::bytes_copy ( &made, world::world_read ( in, one, in.types.position ), 24 );

	return made;

}

void tests::space_handles_follow_own_axes ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	workshop::journal_set ( bench.doc, crate, "rotation.value", "0 0.3826834 0 0.9238795" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;

	made.selected = crate;
	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 6.0f;

	workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
	const double center [ 3 ] = { 0.0, 0.5, 0.0 };
	stock::vector3 own = stock::rotate ( stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.25f ), { 1.0f, 0.0f, 0.0f } );
	double on_x [ 3 ] = { };
	float sx = 0.0f;
	float sy = 0.0f;

	report.expect ( workshop::shell_shortcut ( made, "X" ) && made.handles.own, "X turns the handles to the entity's own axes" );
	workshop::handling_offset ( center, own, workshop::handling_arm ( seen, center ) * 0.7f, on_x );
	workshop::handling_screen ( seen, on_x, sx, sy );
	shell_frame_point ( made, sx, sy, false );
	report.expect ( made.scene.hot == workshop::handle_part::X, "the red arrow is where the entity's own X points" );
	shell_frame_point ( made, sx, sy, true );
	shell_frame_point ( made, sx + 40.0f, sy + 10.0f, true );
	shell_frame_point ( made, sx + 80.0f, sy + 20.0f, true );

	stock::text said = workshop::views_space_amount ( made.scene.handling );
	float gone = made.scene.handling.amount [ 0 ];

	shell_frame_point ( made, sx + 80.0f, sy + 20.0f, false );

	stock::vector3d placed = space_position ( bench.game, crate );
	double along = placed.x * static_cast < double > ( own.x ) + placed.z * static_cast < double > ( own.z );
	double across = placed.x * static_cast < double > ( own.z ) - placed.z * static_cast < double > ( own.x );

	report.expect ( stock::abs ( along ) > 0.1 && stock::abs ( across ) < 0.002 && stock::abs ( placed.y - 0.5 ) < 0.002, "dragging it moves the entity along that line and no other way" );
	report.expect ( stock::abs ( static_cast < double > ( gone ) - along ) < 0.002 && said == stock::writer ( ).add ( "X " ).fixed ( gone, 3 ).take ( ), stock::writer ( ).add ( "the tag by the pointer reads how far it went, " ).add ( said ).take ( ).get ( ) );
	report.expect ( workshop::shell_shortcut ( made, "X" ) && !made.handles.own, "X again goes back to the world's axes" );

}

void tests::space_handles_snap_by_their_steps ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t base = workshop::journal_create ( bench.doc );
	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, base, "position.value", "0.1 0 0" );
	workshop::journal_set ( bench.doc, base, "rotation.value", "0 0.7071068 0 0.7071068" );
	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	workshop::journal_move ( bench.doc, crate, base, 0 );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;
	world::entity one = world::scenes_find ( bench.game, crate );

	made.selected = crate;
	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 6.0f;

	auto pull = [ & ] ( const char* keys, float far ) {

		workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
		world::placed_transform placed = play::drawing_place ( bench.game, one );
		double on_x [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
		float sx = 0.0f;
		float sy = 0.0f;

		on_x [ 0 ] += static_cast < double > ( workshop::handling_arm ( seen, on_x ) ) * 0.7;
		workshop::handling_screen ( seen, on_x, sx, sy );
		space_keys_drag ( made, sx, sy, false, "" );
		space_keys_drag ( made, sx, sy, true, keys );
		space_keys_drag ( made, sx + far * 0.5f, sy, true, keys );
		space_keys_drag ( made, sx + far, sy, true, keys );
		space_keys_drag ( made, sx + far, sy, false, "" );

		return play::drawing_place ( bench.game, one ).position.x - placed.position.x;

	};

	auto on_step = [ & ] ( double step ) {

		double x = play::drawing_place ( bench.game, one ).position.x / step;

		return stock::abs ( x - stock::round ( x ) ) < 0.01;

	};

	pull ( "^", 90.0f );
	report.expect ( on_step ( 0.5 ) && !on_step ( 5.0 ), "Ctrl snaps the place in the world to half units, under a turned and moved parent too" );
	workshop::shell_act ( made, "tool_snap move=0.2 always=true" );
	report.expect ( made.handles.snap && made.handles.move_step == 0.2, "the step is set and snapping stays on" );
	pull ( "", 47.0f );
	report.expect ( on_step ( 0.2 ), "a drag without Ctrl now snaps to the new step" );

	double free = pull ( "^", 47.0f );

	report.expect ( stock::abs ( free ) > 0.05 && !on_step ( 0.2 ), "and Ctrl drags freely instead" );

	double slow = pull ( "^+", 0.0f );

	report.expect ( slow == 0.0, "a press without a drag moves nothing" );
	workshop::shell_act ( made, "tool_snap always=false" );

	double quick = pull ( "", 60.0f );

	workshop::shell_act ( made, "edit_undo" );
	slow = pull ( "+", 60.0f );
	report.expect ( slow > quick * 0.05 && slow < quick * 0.2, stock::writer ( ).add ( "Shift moves it a tenth as far, " ).fixed ( slow, 3 ).add ( " against " ).fixed ( quick, 3 ).take ( ).get ( ) );
	workshop::shell_act ( made, "tool_snap move=0" );
	report.expect ( made.handles.move_step == 0.2, "a step of nothing is refused" );

}

void tests::space_handles_latch_to_corners ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );
	uint64_t other = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	workshop::journal_set ( bench.doc, other, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, other, "position.value", "2.3 0.7 0.2" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with solids opens the scene view in 3D" ) )
		return;

	gui::node view = *found;

	made.selected = crate;
	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 8.0f;

	workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
	const double corner [ 3 ] = { 0.5, 1.0, 0.5 };
	const double target [ 3 ] = { 1.8, 1.2, 0.7 };
	float sx = 0.0f;
	float sy = 0.0f;
	float tx = 0.0f;
	float ty = 0.0f;

	workshop::handling_screen ( seen, corner, sx, sy );
	workshop::handling_screen ( seen, target, tx, ty );
	space_keys_drag ( made, sx + 3.0f, sy + 2.0f, false, "V" );
	report.expect ( made.scene.cornering && stock::abs ( made.scene.corner [ 0 ] - 0.5 ) < 0.001 && stock::abs ( made.scene.corner [ 1 ] - 1.0 ) < 0.001 && stock::abs ( made.scene.corner [ 2 ] - 0.5 ) < 0.001, "holding V marks the corner under the pointer" );
	space_keys_drag ( made, sx + 3.0f, sy + 2.0f, true, "V" );
	space_keys_drag ( made, ( sx + tx ) * 0.5f, ( sy + ty ) * 0.5f, true, "V" );
	space_keys_drag ( made, tx + 6.0f, ty - 5.0f, true, "V" );
	report.expect ( made.scene.handling.latched, "near a corner of the other crate it latches on" );
	space_keys_drag ( made, tx + 6.0f, ty - 5.0f, false, "V" );

	stock::vector3d placed = space_position ( bench.game, crate );

	report.expect ( stock::abs ( placed.x - 1.3 ) < 0.002 && stock::abs ( placed.y - 0.7 ) < 0.002 && stock::abs ( placed.z - 0.2 ) < 0.002, stock::writer ( ).add ( "the two corners meet, with the crate at " ).fixed ( placed.x, 3 ).add ( " " ).fixed ( placed.y, 3 ).add ( " " ).fixed ( placed.z, 3 ).take ( ).get ( ) );
	workshop::shell_act ( made, "edit_undo" );
	placed = space_position ( bench.game, crate );
	report.expect ( placed.x == 0.0 && placed.y == 0.5 && placed.z == 0.0, "one undo puts it back" );

}

void tests::space_handles_rest_on_surfaces ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );
	uint64_t table = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 3 0" );
	workshop::journal_set ( bench.doc, table, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, table, "position.value", "0 0.35 0" );
	workshop::journal_set ( bench.doc, table, "scale.value", "6 0.7 6" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with solids opens the scene view in 3D" ) )
		return;

	gui::node view = *found;

	made.selected = crate;
	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 12.0f;

	workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
	const double middle [ 3 ] = { 0.0, 3.0, 0.0 };
	const double spot [ 3 ] = { 1.0, 0.7, 1.5 };
	float sx = 0.0f;
	float sy = 0.0f;
	float tx = 0.0f;
	float ty = 0.0f;

	workshop::handling_screen ( seen, middle, sx, sy );
	workshop::handling_screen ( seen, spot, tx, ty );
	space_keys_drag ( made, sx, sy, false, "" );
	report.expect ( made.scene.hot == workshop::handle_part::ALL, "the pointer is over the middle box" );
	space_keys_drag ( made, sx, sy, true, "^+" );
	space_keys_drag ( made, ( sx + tx ) * 0.5f, ( sy + ty ) * 0.5f, true, "^+" );
	space_keys_drag ( made, tx, ty, true, "^+" );
	space_keys_drag ( made, tx, ty, false, "" );

	stock::vector3d placed = space_position ( bench.game, crate );

	report.expect ( stock::abs ( placed.x - 1.0 ) < 0.01 && stock::abs ( placed.y - 1.2 ) < 0.002 && stock::abs ( placed.z - 1.5 ) < 0.01, stock::writer ( ).add ( "it stands on the table where the pointer is, at " ).fixed ( placed.x, 3 ).add ( " " ).fixed ( placed.y, 3 ).add ( " " ).fixed ( placed.z, 3 ).take ( ).get ( ) );

}

void tests::space_sides_keep_the_opposite_one ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t base = workshop::journal_create ( bench.doc );
	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, base, "position.value", "0.2 0 0.1" );
	workshop::journal_set ( bench.doc, base, "rotation.value", "0 0.7071068 0 0.7071068" );
	workshop::journal_set ( bench.doc, base, "scale.value", "2 2 2" );
	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.25 0" );
	workshop::journal_set ( bench.doc, crate, "scale.value", "0.5 0.5 0.5" );
	workshop::journal_move ( bench.doc, crate, base, 0 );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;
	world::entity one = world::scenes_find ( bench.game, crate );
	workshop::handle_box box;

	made.selected = crate;
	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 6.0f;
	report.expect ( workshop::shell_shortcut ( made, "T" ) && made.handles.tool == workshop::handle_tool::SIDES, "T picks the sides tool" );

	workshop::scene_orbit away = made.scene.orbit;

	away.distance = 40.0f;

	world::placed_transform whole = play::drawing_place ( bench.game, one );
	float near_knob = workshop::handling_sides_knob ( workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height ), whole, box );
	float far_knob = workshop::handling_sides_knob ( workshop::views_space_view ( away, view.x, view.y, view.width, view.height ), whole, box );

	report.expect ( near_knob > far_knob && near_knob <= HANDLING_SIDE_KNOB && far_knob == HANDLING_SIDE_LEAST, "the knobs shrink with the solid on screen, down to a size that can still be seen" );

	workshop::handle_view front = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );

	report.expect ( workshop::handling_sides_faces ( front, whole, box, workshop::handle_part::Y, workshop::handle_part::Y_BACK ) && !workshop::handling_sides_faces ( front, whole, box, workshop::handle_part::Y_BACK, workshop::handle_part::Y ), "seen from above, the top side faces the eye and the bottom one is behind" );

	auto pull = [ & ] ( workshop::handle_part part, workshop::handle_part other, float far, const char* keys ) {

		workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
		world::placed_transform before = play::drawing_place ( bench.game, one );
		double from [ 3 ] = { };
		double still [ 3 ] = { };
		double after [ 3 ] = { };
		double end [ 3 ] = { };
		float sx = 0.0f;
		float sy = 0.0f;
		float ex = 0.0f;
		float ey = 0.0f;
		int32_t steps = bench.doc.at;

		workshop::handling_face ( before, box, part, from );
		workshop::handling_face ( before, box, other, still );

		stock::vector3 out = { static_cast < float > ( from [ 0 ] - still [ 0 ] ), static_cast < float > ( from [ 1 ] - still [ 1 ] ), static_cast < float > ( from [ 2 ] - still [ 2 ] ) };
		float width = stock::length ( out );

		workshop::handling_offset ( from, stock::normalize ( out ), far, end );
		workshop::handling_screen ( seen, from, sx, sy );
		workshop::handling_screen ( seen, end, ex, ey );
		space_keys_drag ( made, sx, sy, false, "" );
		report.expect ( made.scene.hot == part, "the pointer over the side's knob picks it out" );
		space_keys_drag ( made, sx, sy, true, keys );
		space_keys_drag ( made, ( sx + ex ) * 0.5f, ( sy + ey ) * 0.5f, true, keys );
		space_keys_drag ( made, ex, ey, true, keys );
		space_keys_drag ( made, ex, ey, false, "" );

		world::placed_transform placed = play::drawing_place ( bench.game, one );

		workshop::handling_face ( placed, box, other, after );
		report.expect ( stock::abs ( after [ 0 ] - still [ 0 ] ) + stock::abs ( after [ 1 ] - still [ 1 ] ) + stock::abs ( after [ 2 ] - still [ 2 ] ) < 0.006, "the side across from it stays where it was" );
		report.expect ( bench.doc.at == steps + 1, "and the drag is one step" );
		workshop::handling_face ( placed, box, part, after );
		out = { static_cast < float > ( after [ 0 ] - still [ 0 ] ), static_cast < float > ( after [ 1 ] - still [ 1 ] ), static_cast < float > ( after [ 2 ] - still [ 2 ] ) };

		return stock::length ( out ) - width;

	};

	float grown = pull ( workshop::handle_part::Y, workshop::handle_part::Y_BACK, 0.7f, "" );

	report.expect ( stock::abs ( grown - 0.7f ) < 0.02f, stock::writer ( ).add ( "the top follows the pointer up by 0.7, and went " ).fixed ( grown, 3 ).take ( ).get ( ) );
	grown = pull ( workshop::handle_part::X_BACK, workshop::handle_part::X, 0.4f, "^" );
	report.expect ( stock::abs ( grown - 0.5f ) < 0.01f, stock::writer ( ).add ( "with Ctrl its width snaps, from 1 to 1.5, and grew " ).fixed ( grown, 3 ).take ( ).get ( ) );
	workshop::shell_act ( made, "edit_undo" );
	workshop::shell_act ( made, "edit_undo" );

	world::placed_transform back = play::drawing_place ( bench.game, one );

	report.expect ( stock::abs ( back.scale.y - 1.0f ) < 0.001f && stock::abs ( back.position.y - 0.5 ) < 0.001, "undo takes back both its place and its size" );

}

void tests::space_arrow_keys_nudge ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );
	uint64_t child = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	workshop::journal_set ( bench.doc, child, "position.value", "1 0 0" );
	workshop::journal_move ( bench.doc, child, crate, 0 );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;
	int32_t steps = bench.doc.at;

	made.selected = crate;
	made.scene.orbit.yaw = 0.2f;
	made.scene.orbit.pitch = 0.45f;
	shell_frame_point ( made, 2.0f, 2.0f, false );
	workshop::shell_shortcut ( made, "Right" );
	report.expect ( space_position ( bench.game, crate ).x == 0.0 && bench.doc.at == steps, "away from the scene view an arrow key moves nothing" );
	shell_frame_point ( made, view.x + view.width * 0.5f, view.y + view.height * 0.3f, false );
	workshop::shell_shortcut ( made, "Right" );

	stock::vector3d placed = space_position ( bench.game, crate );

	report.expect ( placed.x == 0.5 && placed.y == 0.5 && placed.z == 0.0 && bench.doc.at == steps + 1, "over it, Right moves the entity one step along the axis that points right" );
	workshop::shell_shortcut ( made, "Up" );
	workshop::shell_shortcut ( made, "Page Up" );
	workshop::shell_shortcut ( made, "Shift+Left" );
	placed = space_position ( bench.game, crate );
	report.expect ( stock::abs ( placed.x - 0.45 ) < 1.0e-6 && placed.y == 1.0 && placed.z == -0.5, "Up goes away from the eye, Page Up rises, and Shift goes a tenth of a step" );
	made.scene.orbit.yaw = 0.2f + stock::pi_float * 0.5f;
	workshop::shell_shortcut ( made, "Right" );
	placed = space_position ( bench.game, crate );
	report.expect ( stock::abs ( placed.z + 1.0 ) < 1.0e-6, "looked at from the side, Right is along another axis" );
	made.chosen.clear ( );
	made.chosen.push ( crate );
	made.chosen.push ( child );
	workshop::shell_act ( made, "selection_nudge y=1" );
	report.expect ( space_position ( bench.game, crate ).y == 2.0 && space_position ( bench.game, child ).y == 0.0, "a child chosen with its parent is not moved twice" );

	uint64_t flat = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, flat, "position_2d.value", "1 2" );
	made.selected = flat;
	made.chosen.clear ( );
	made.chosen.push ( flat );
	workshop::shell_act ( made, "selection_nudge x=0.5 y=-1" );

	world::entity moved = world::scenes_find ( bench.game, flat );

	if ( !report.expect ( moved.valid ( ) && world::world_has ( bench.game, moved, bench.game.types.position_2d ), "a 2D entity keeps its 2D position" ) )
		return;

	const double* value = reinterpret_cast < const double* > ( world::world_read ( bench.game, moved, bench.game.types.position_2d ) );

	report.expect ( value [ 0 ] == 1.5, "it moves across" );
	report.expect ( value [ 1 ] == 1.0, "and down" );
	report.expect ( !world::world_has ( bench.game, moved, bench.game.types.position ), "and gains no 3D position" );

}

void tests::space_measures_between_points ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;
	int32_t steps = bench.doc.at;

	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 8.0f;

	workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
	const double corner [ 3 ] = { 0.5, 1.0, 0.5 };
	const double ground [ 3 ] = { 1.5, 0.0, 1.5 };
	float sx = 0.0f;
	float sy = 0.0f;
	float tx = 0.0f;
	float ty = 0.0f;

	workshop::handling_screen ( seen, corner, sx, sy );
	workshop::handling_screen ( seen, ground, tx, ty );
	workshop::shell_act ( made, "tool_measure" );
	report.expect ( made.scene.measure.held, "the measure tool is picked up" );
	shell_frame_point ( made, sx + 3.0f, sy + 2.0f, false );
	report.expect ( made.scene.measure.cornered, "a corner within reach of the pointer is taken" );
	shell_frame_point ( made, sx + 3.0f, sy + 2.0f, true );
	shell_frame_point ( made, sx + 3.0f, sy + 2.0f, false );
	shell_frame_point ( made, tx, ty, true );
	shell_frame_point ( made, tx, ty, false );

	const workshop::measure_state& state = made.scene.measure;

	if ( !report.expect ( state.points == 2, "two clicks set both ends" ) )
		return;

	report.expect ( stock::abs ( state.from [ 0 ] - 0.5 ) < 1.0e-4 && stock::abs ( state.from [ 1 ] - 1.0 ) < 1.0e-4 && stock::abs ( state.from [ 2 ] - 0.5 ) < 1.0e-4, "the first is the corner itself, not the pixel beside it" );
	report.expect ( stock::abs ( state.to [ 0 ] - 1.5 ) < 0.02 && stock::abs ( state.to [ 1 ] ) < 1.0e-4 && stock::abs ( state.to [ 2 ] - 1.5 ) < 0.02, "the second is where the pointer meets the grid" );
	report.expect ( stock::abs ( workshop::measuring_length ( state.from, state.to ) - stock::sqrt ( 3.0 ) ) < 0.03, "and the length runs between them" );
	report.expect ( bench.doc.at == steps && made.selected == 0, "measuring changes neither the scene nor the selection" );
	workshop::shell_shortcut ( made, "Escape" );
	report.expect ( !made.scene.measure.held && made.scene.measure.points == 0, "Escape puts the tool down and takes the line away" );

}

void tests::space_grid_is_moved_and_turned ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0.25 0.5 0" );
	workshop::journal_set ( bench.doc, crate, "rotation.value", "0 0.3826834 0 0.9238795" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	made.selected = crate;

	workshop::view_grid& grid = made.hiding.grid;
	const double point [ 3 ] = { 1.25, 0.5, 0.0 };

	workshop::shell_act ( made, "view_grid_selected" );

	stock::vector3 across = stock::rotate ( grid.turn, { 1.0f, 0.0f, 0.0f } );

	report.expect ( grid.at [ 0 ] == 0.25 && grid.at [ 1 ] == 0.5 && stock::abs ( across.x - 0.7071f ) < 0.001f && stock::abs ( across.z + 0.7071f ) < 0.001f, "the grid takes the selected entity's place and turn" );
	report.expect ( stock::abs ( workshop::views_space_grid_along ( grid, point, across ) - 0.7071 ) < 0.001, "distances are told along its own axes" );

	world::placed_transform straight;
	stock::quaternion frame = workshop::handling_frame ( workshop::handle_tool::MOVE, false, grid.turn, straight );

	report.expect ( stock::abs ( stock::dot ( frame, grid.turn ) ) > 0.9999f, "and the move handles line up with it" );
	workshop::shell_act ( made, "view_grid_place at=\"1 2 3\" turn=\"0 90 0\"" );
	across = stock::rotate ( grid.turn, { 1.0f, 0.0f, 0.0f } );
	report.expect ( grid.at [ 0 ] == 1.0 && grid.at [ 1 ] == 2.0 && grid.at [ 2 ] == 3.0 && stock::abs ( across.z + 1.0f ) < 0.001f, "numbers place it too" );
	workshop::shell_act ( made, "view_grid_place at=\"1 2\"" );
	report.expect ( grid.at [ 0 ] == 1.0 && grid.at [ 2 ] == 3.0, "two numbers are refused and leave it alone" );
	workshop::shell_act ( made, "view_grid_reset" );
	report.expect ( grid.at [ 0 ] == 0.0 && grid.at [ 1 ] == 0.0 && grid.at [ 2 ] == 0.0 && grid.turn.w == 1.0f, "and it goes back to the ground" );

}

void tests::space_handles_move_turn_and_size ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "0 0.5 0" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;
	workshop::handle_view seen;
	world::entity one = world::scenes_find ( bench.game, crate );
	double center [ 3 ] = { 0.0, 0.5, 0.0 };
	float cx = 0.0f;
	float cy = 0.0f;

	made.selected = crate;
	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.45f;
	made.scene.orbit.distance = 6.0f;
	seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
	report.expect ( workshop::handling_screen ( seen, center, cx, cy ) && stock::abs ( cx - ( view.x + view.width * 0.5f ) ) < 0.5f && stock::abs ( cy - ( view.y + view.height * 0.5f ) ) < 0.5f, "the point the view turns about is drawn in its middle" );

	auto drag = [ & ] ( float x0, float y0, float x1, float y1 ) {

		shell_frame_point ( made, x0, y0, true );
		shell_frame_point ( made, ( x0 + x1 ) * 0.5f, ( y0 + y1 ) * 0.5f, true );
		shell_frame_point ( made, x1, y1, true );
		shell_frame_point ( made, x1, y1, false );

	};

	float arm = workshop::handling_arm ( seen, center );
	double on_x [ 3 ] = { static_cast < double > ( arm ) * 0.7, 0.5, 0.0 };
	float sx = 0.0f;
	float sy = 0.0f;
	int32_t steps = bench.doc.at;
	double placed [ 3 ] = { };

	workshop::handling_screen ( seen, on_x, sx, sy );
	shell_frame_point ( made, sx, sy, false );
	report.expect ( made.scene.hot == workshop::handle_part::X, "the pointer over the red arrow picks it out" );
	drag ( sx, sy, sx + 60.0f, sy );

	if ( world::world_has ( bench.game, one, bench.game.types.position ) )
		stock::bytes_copy ( placed, world::world_read ( bench.game, one, bench.game.types.position ), 24 );

	report.expect ( stock::abs ( placed [ 0 ] ) > 0.05 && stock::abs ( placed [ 1 ] - 0.5 ) < 1.0e-6 && stock::abs ( placed [ 2 ] ) < 1.0e-6 && bench.doc.at == steps + 1, "dragging the arrow moves the entity along X only, as one step" );

	report.expect ( workshop::shell_shortcut ( made, "E" ) && made.handles.tool == workshop::handle_tool::TURN, "E picks the turn tool" );

	for ( int32_t a = 0; a < 3; a++ )
		center [ a ] = placed [ a ];

	arm = workshop::handling_arm ( seen, center );

	stock::vector3 toward = stock::normalize ( stock::vector3 { static_cast < float > ( seen.eye [ 0 ] - center [ 0 ] ), 0.0f, static_cast < float > ( seen.eye [ 2 ] - center [ 2 ] ) } );
	double ring [ 3 ] = { center [ 0 ] + static_cast < double > ( toward.x * arm ), center [ 1 ], center [ 2 ] + static_cast < double > ( toward.z * arm ) };
	stock::quaternion turned;

	steps = bench.doc.at;
	workshop::handling_screen ( seen, ring, sx, sy );
	shell_frame_point ( made, sx, sy, false );
	report.expect ( made.scene.hot == workshop::handle_part::Y, "the pointer on the front of the green ring picks it out" );
	drag ( sx, sy, sx + 50.0f, sy );

	if ( world::world_has ( bench.game, one, bench.game.types.rotation ) )
		stock::bytes_copy ( &turned, world::world_read ( bench.game, one, bench.game.types.rotation ), 16 );

	report.expect ( stock::abs ( turned.x ) < 1.0e-4f && stock::abs ( turned.z ) < 1.0e-4f && stock::abs ( turned.y ) > 0.05f && bench.doc.at == steps + 1, "dragging the ring turns it about Y only, as one step" );

	report.expect ( workshop::shell_shortcut ( made, "R" ) && made.handles.tool == workshop::handle_tool::SIZE, "R picks the size tool" );

	stock::vector3 own = stock::rotate ( turned, { 1.0f, 0.0f, 0.0f } );
	double knob [ 3 ] = { };
	float kx = 0.0f;
	float ky = 0.0f;
	float size [ 3 ] = { };

	workshop::handling_offset ( center, own, arm, knob );
	workshop::handling_screen ( seen, center, cx, cy );
	workshop::handling_screen ( seen, knob, kx, ky );
	steps = bench.doc.at;
	shell_frame_point ( made, kx, ky, false );
	report.expect ( made.scene.hot == workshop::handle_part::X, "the pointer on the red knob picks it out" );
	drag ( kx, ky, kx + ( kx - cx ) * 0.5f, ky + ( ky - cy ) * 0.5f );

	if ( world::world_has ( bench.game, one, bench.game.types.scale ) )
		stock::bytes_copy ( size, world::world_read ( bench.game, one, bench.game.types.scale ), 12 );

	report.expect ( size [ 0 ] > 1.3f && size [ 0 ] < 1.7f && size [ 1 ] == 1.0f && size [ 2 ] == 1.0f && bench.doc.at == steps + 1, "dragging the knob half its length outward sizes it half again along its own X only" );

	workshop::shell_act ( made, "edit_undo" );
	size [ 0 ] = 1.0f;

	if ( world::world_has ( bench.game, one, bench.game.types.scale ) )
		stock::bytes_copy ( size, world::world_read ( bench.game, one, bench.game.types.scale ), 12 );

	report.expect ( size [ 0 ] == 1.0f, "and one undo takes the size back" );

}

void tests::space_view_flies_and_frames ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );

	uint64_t ball = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, ball, "mesh_3d.shape", "1" );
	workshop::journal_set ( bench.doc, ball, "position.value", "4 1 -3" );
	shell_bench_open ( bench );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found && made.scene.space, "a scene with a solid opens the scene view in 3D" ) )
		return;

	gui::node view = *found;
	gui::pointer_state flying;
	double before [ 3 ] = { };
	double after [ 3 ] = { };

	workshop::views_space_eye ( made.scene.orbit, before );

	stock::vector3 forward = stock::normalize ( stock::vector3 { static_cast < float > ( made.scene.orbit.pivot [ 0 ] - before [ 0 ] ), static_cast < float > ( made.scene.orbit.pivot [ 1 ] - before [ 1 ] ), static_cast < float > ( made.scene.orbit.pivot [ 2 ] - before [ 2 ] ) } );

	flying.x = view.x + view.width * 0.5f;
	flying.y = view.y + view.height * 0.5f;
	flying.inside = true;
	flying.panning = true;
	flying.right = true;
	flying.time = 10.0;
	workshop::shell_frame ( made, 1280.0f, 720.0f, flying );
	flying.letters = 1u << ( 'W' - 'A' );
	flying.time = 10.05;
	workshop::shell_frame ( made, 1280.0f, 720.0f, flying );
	flying.time = 10.1;
	workshop::shell_frame ( made, 1280.0f, 720.0f, flying );
	workshop::views_space_eye ( made.scene.orbit, after );

	stock::vector3 went = { static_cast < float > ( after [ 0 ] - before [ 0 ] ), static_cast < float > ( after [ 1 ] - before [ 1 ] ), static_cast < float > ( after [ 2 ] - before [ 2 ] ) };

	report.expect ( made.scene.flying && stock::dot ( went, forward ) > 0.05f && stock::length ( went - forward * stock::dot ( went, forward ) ) < 1.0e-3f, "holding the right button and W flies the eye straight ahead" );
	report.expect ( !workshop::shell_shortcut ( made, "R" ) && made.handles.tool == workshop::handle_tool::MOVE, "letters held while flying run no shortcut" );

	flying.letters = 1u << ( 'Q' - 'A' );
	flying.shift = true;
	flying.time = 10.15;
	workshop::views_space_eye ( made.scene.orbit, before );
	workshop::shell_frame ( made, 1280.0f, 720.0f, flying );
	workshop::views_space_eye ( made.scene.orbit, after );
	report.expect ( after [ 1 ] < before [ 1 ] - 0.05 && stock::abs ( after [ 0 ] - before [ 0 ] ) < 1.0e-6, "Q flies straight down" );

	flying.letters = 0;
	flying.panning = false;
	flying.right = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, flying );
	report.expect ( !made.scene.flying && workshop::shell_shortcut ( made, "R" ) && made.handles.tool == workshop::handle_tool::SIZE, "letting go ends the flight and shortcuts work again" );

	made.selected = ball;
	report.expect ( workshop::shell_shortcut ( made, "F" ), "F frames the selection" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.scene.orbit.pivot [ 0 ] == 4.0 && made.scene.orbit.pivot [ 1 ] == 1.0 && made.scene.orbit.pivot [ 2 ] == -3.0 && !made.handles.frame, "so the view turns about the selected entity" );

	workshop::action_context nowhere;

	report.expect ( !workshop::actions_command ( registry, nowhere, "tool_turn" ).fine && !workshop::actions_command ( registry, nowhere, "view_frame" ).fine, "the tools and framing need the editor's window" );

}

void tests::space_frames_walkers_and_ropes_whole ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	const char* lines [ 2 ] = { "walker_add", "rope_add" };
	const char* told [ 2 ] = { "the view turns about a walker's middle, not its feet", "and about the middle of a rope, not its upper end" };
	const double middles [ 2 ] = { 0.9, -1.0 };
	uint64_t ids [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ )
		ids [ i ] = workshop::actions_id ( workshop::actions_command ( bench.registry, bench.at, lines [ i ] ).value.get ( ) );

	shell_bench_open ( bench );
	made.scene.space = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );

	for ( int32_t i = 0; i < 2; i++ ) {

		made.selected = ids [ i ];
		made.chosen.clear ( );
		made.chosen.push ( ids [ i ] );

		double base = ids [ i ] ? play::drawing_place ( bench.game, world::scenes_find ( bench.game, ids [ i ] ) ).position.y : 0.0;

		workshop::views_space_focus ( made, bench.game );
		report.close ( made.scene.orbit.pivot [ 1 ], base + middles [ i ], 0.05, told [ i ] );

	}

}

void tests::space_inspector_names_light_kinds ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t lamp = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, lamp, "light_3d.kind", "1" );
	shell_bench_open ( bench );
	made.selected = lamp;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* kind = shell_node ( made, gui::node_kind::CHOICE, "Point" );

	if ( !report.expect ( kind != nullptr, "the inspector shows a light's kind by name, as a choice" ) )
		return;

	gui::node target = *kind;

	shell_frame_at ( made, &target, false );
	shell_frame_at ( made, &target, true );
	shell_frame_at ( made, &target, false );
	report.expect ( made.ui.popup_id != 0 && made.ui.popup_options.count ( ) == 4 && made.ui.popup_options [ 2 ] == "Spot" && made.ui.popup_options [ 3 ] == "Area", "it offers sun, point, spot and area" );

	made.ui.popup_done = made.ui.popup_id;
	made.ui.popup_pick = 2;
	shell_frame_at ( made, nullptr, false );

	uint32_t value = 0;
	world::entity one = world::scenes_find ( bench.game, lamp );

	if ( one.valid ( ) )
		stock::bytes_copy ( &value, world::world_read ( bench.game, one, bench.game.types.light_3d ), 4 );

	report.expect ( value == TYPES_LIGHT_SPOT && made.log.back ( ).starts ( "field_set" ), "picking Spot sets the kind to 2 through field_set" );

}

void tests::space_tests ( suite& into ) {

	into.add ( "space_inspector_names_light_kinds", space_inspector_names_light_kinds );

	into.add ( "space_boxes_are_hit_by_rays", space_boxes_are_hit_by_rays );
	into.add ( "space_handles_move_turn_and_size", space_handles_move_turn_and_size );
	into.add ( "space_handles_follow_own_axes", space_handles_follow_own_axes );
	into.add ( "space_handles_snap_by_their_steps", space_handles_snap_by_their_steps );
	into.add ( "space_handles_latch_to_corners", space_handles_latch_to_corners );
	into.add ( "space_handles_rest_on_surfaces", space_handles_rest_on_surfaces );
	into.add ( "space_sides_keep_the_opposite_one", space_sides_keep_the_opposite_one );
	into.add ( "space_arrow_keys_nudge", space_arrow_keys_nudge );
	into.add ( "space_measures_between_points", space_measures_between_points );
	into.add ( "space_grid_is_moved_and_turned", space_grid_is_moved_and_turned );
	into.add ( "space_makes_3d_objects", space_makes_3d_objects );
	into.add ( "space_opens_code_in_visual_studio", space_opens_code_in_visual_studio );
	into.add ( "space_finds_code_in_the_games_folder", space_finds_code_in_the_games_folder );
	into.add ( "space_view_flies_and_frames", space_view_flies_and_frames );
	into.add ( "space_frames_walkers_and_ropes_whole", space_frames_walkers_and_ropes_whole );
	into.add ( "space_view_orbits_picks_and_moves", space_view_orbits_picks_and_moves );

}