#include "tests/contouring_tests/contouring_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/silhouette_tests/silhouette_tests.h"
#include "workshop/choosing/choosing.h"
#include "workshop/contouring/contouring.h"
#include "workshop/views/contour/contour.h"
#include "workshop/project/project.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

lathe::outline_2d tests::contouring_now ( const journal_bench& bench, uint64_t id ) {

	lathe::outline_2d read;

	read.count = 0;
	workshop::contouring_read ( bench.game, world::scenes_find ( bench.game, id ), read );

	return read;

}

void tests::contouring_edits_points_by_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result made = workshop::actions_command ( registry, at, "outline_add open=true" );
	uint64_t id = workshop::actions_id ( made.value.get ( ) );
	int32_t steps = bench.doc.steps.count ( );

	auto act = [ & ] ( const char* words ) {

		return workshop::actions_command ( registry, at, stock::writer ( ).add ( "outline_point id=@" ).natural ( id ).letter ( ' ' ).add ( words ).get ( ) ).fine;

	};

	report.expect ( made.fine && contouring_now ( bench, id ).count == 5 && !contouring_now ( bench, id ).closed, "a line of ground starts with five points" );
	report.expect ( act ( "index=2 y=1.5" ) && contouring_now ( bench, id ).points [ 2 ].x == 0.0f && contouring_now ( bench, id ).points [ 2 ].y == 1.5f, "a point is raised, its x kept" );
	report.expect ( act ( "index=2 edit=insert" ) && contouring_now ( bench, id ).points [ 2 ].x == -1.0f && contouring_now ( bench, id ).points [ 2 ].y == 0.75f && contouring_now ( bench, id ).points [ 3 ].y == 1.5f, "one is added halfway up the side before it" );
	report.expect ( act ( "edit=insert" ) && contouring_now ( bench, id ).count == 7 && contouring_now ( bench, id ).points [ 6 ].x == 6.0f, "with no index one is added past the end, as far as the last side is long" );
	report.expect ( act ( "index=0 edit=remove" ) && contouring_now ( bench, id ).count == 6 && contouring_now ( bench, id ).points [ 0 ].x == -2.0f, "and the first is taken out" );
	report.same ( bench.doc.steps.count ( ) - steps, 4, "each is one step" );
	report.expect ( !act ( "index=6 x=1" ), "a point past the last is refused" );
	workshop::journal_undo ( bench.doc );
	report.expect ( contouring_now ( bench, id ).count == 7 && contouring_now ( bench, id ).points [ 0 ].x == -4.0f, "undo brings the first back" );

	made = workshop::actions_command ( registry, at, "outline_add" );
	id = workshop::actions_id ( made.value.get ( ) );
	report.expect ( act ( "index=0 edit=remove" ) && !act ( "index=0 edit=remove" ), "a filled outline keeps at least three points" );

}

void tests::contouring_traces_a_sprite ( check& report ) {

	const char* lines [ 4 ] = { "....##..", "....##..", "....####", "....####" };
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	image::picture drawn;
	stock::list < uint8_t > bytes;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-contouring", root ) != os::file_error::NONE )
		return;

	silhouette_picture ( lines, 8, 4, drawn );
	image::png_write ( drawn, bytes );
	os::file_save ( stock::path_join ( root, "boot.png" ), bytes );
	game.file = stock::path_join ( root, "Boots.project" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	uint64_t id = workshop::journal_create ( bench.doc );
	stock::text trace = stock::writer ( ).add ( "outline_trace tolerance=0 id=@" ).natural ( id ).take ( );

	report.expect ( !workshop::actions_command ( registry, at, trace.get ( ) ).fine, "an entity with no sprite is refused" );
	workshop::journal_set ( bench.doc, id, "position_2d.value", "0 0" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.picture", "\"boot.png\"" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.columns", "2" );
	report.expect ( !workshop::actions_command ( registry, at, trace.get ( ) ).fine, "so is a frame with nothing in it" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.frame", "1" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.size", "2 2" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.pivot", "0.5 0" );

	workshop::action_result made = workshop::actions_command ( registry, at, trace.get ( ) );
	lathe::outline_2d traced = contouring_now ( bench, id );

	report.expect ( made.fine && traced.count == 6 && traced.closed, "a boot is traced with its six corners" );

	auto at_corner = [ & ] ( int32_t i, float x, float y ) {

		return traced.points [ i ].x == x && traced.points [ i ].y == y;

	};

	report.expect ( at_corner ( 0, -1.0f, 2.0f ) && at_corner ( 1, 0.0f, 2.0f ) && at_corner ( 2, 0.0f, 1.0f ) && at_corner ( 3, 1.0f, 1.0f ) && at_corner ( 4, 1.0f, 0.0f ) && at_corner ( 5, -1.0f, 0.0f ), "where the sprite, 2 by 2 and standing on its place, shows them" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.flip_x", "true" );
	workshop::actions_command ( registry, at, trace.get ( ) );
	traced = contouring_now ( bench, id );
	report.expect ( at_corner ( 0, 1.0f, 2.0f ) && at_corner ( 3, -1.0f, 1.0f ), "flipped, it points the other way" );
	os::folder_remove_tree ( root );

}

void tests::contouring_points_are_dragged_in_the_scene ( check& report ) {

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

	uint64_t id = workshop::actions_id ( workshop::actions_command ( registry, at, "outline_add" ).value.get ( ) );

	workshop::journal_set ( bench.doc, id, "position_2d.value", "3 1" );
	workshop::journal_set ( bench.doc, id, "rotation_2d.angle", "90" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );
	workshop::choosing_only ( made, id );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );
	world::entity one = world::scenes_find ( bench.game, id );

	if ( !report.expect ( found && made.selected == id, "the outline is selected in the scene view" ) )
		return;

	gui::node view = *found;
	int32_t steps = bench.doc.steps.count ( );

	auto drag = [ & ] ( stock::vector2 from, stock::vector2 to ) {

		float ax = 0.0f;
		float ay = 0.0f;
		float bx = 0.0f;
		float by = 0.0f;

		workshop::views_contour_to_screen ( made, bench.game, one, from, view.x, view.y, view.width, view.height, ax, ay );
		workshop::views_contour_to_screen ( made, bench.game, one, to, view.x, view.y, view.width, view.height, bx, by );
		shell_pointer ( made, ax, ay, false, false, 0.0f );
		shell_pointer_held ( made, ax, ay, true, true );
		shell_pointer_held ( made, bx, by, true, true );
		shell_pointer_held ( made, bx, by, false, true );

	};

	drag ( { 0.5f, 0.5f }, { 1.0f, 0.75f } );

	lathe::outline_2d now = contouring_now ( bench, id );

	report.expect ( now.count == 4 && now.points [ 2 ].x == 1.0f && now.points [ 2 ].y == 0.75f && bench.doc.steps.count ( ) == steps + 1, "a corner of a turned square follows the pointer, in one step" );
	drag ( { 0.0f, -0.5f }, { 0.0f, -1.0f } );
	now = contouring_now ( bench, id );
	report.expect ( now.count == 5 && now.points [ 1 ].x == 0.0f && now.points [ 1 ].y == -1.0f && now.points [ 2 ].y == -0.5f && bench.doc.steps.count ( ) == steps + 2, "dragging the middle of a side adds a point there" );
	workshop::shell_act ( made, "edit_undo" );
	report.expect ( contouring_now ( bench, id ).count == 4 && made.selected == id, "which one undo takes away" );

}

void tests::contouring_tests ( suite& into ) {

	into.add ( "contouring_edits_points_by_action", contouring_edits_points_by_action );
	into.add ( "contouring_traces_a_sprite", contouring_traces_a_sprite );
	into.add ( "contouring_points_are_dragged_in_the_scene", contouring_points_are_dragged_in_the_scene );

}