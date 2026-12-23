#include "tests/grain_fields_tests/grain_fields_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "code/reflect/model/model.h"
#include "fonts/builtin/pixel/pixel.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/graining/graining.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/shell/shell.h"
#include "workshop/views/scene/scene.h"
#include "world/events/events.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"

void tests::grain_fields_bench_start ( bodies_bench& bench ) {

	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };

	world::world_start ( bench.game );
	play::graining_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), step, 16 );

}

world::entity tests::grain_fields_field ( world::world& game, uint32_t width, uint32_t height, float pixels ) {

	world::entity one = world::world_create ( game );
	lathe::grains_2d made;

	made.width = width;
	made.height = height;
	made.pixels = pixels;
	world::world_add ( game, one, game.types.position );
	stock::bytes_copy ( world::world_add ( game, one, game.types.grains_2d ), &made, sizeof ( made ) );

	return one;

}

void tests::grain_fields_pour ( world::world& game, world::entity into, float x, float y, float radius, const char* kind ) {

	lathe::pour_2d pour;

	stock::bytes_copy ( &pour.into, &into, 8 );
	pour.at.x = x;
	pour.at.y = y;
	pour.radius = radius;
	pour.kind = lathe::event_key ( kind );
	world::events_post ( game, game.types.pour_2d, &pour, sizeof ( pour ) );

}

void tests::grain_fields_run ( bodies_bench& bench, world::entity field, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ ) {

		if ( i % 10 == 0 )
			grain_fields_pour ( bench.game, field, 4.0f + static_cast < float > ( i % 30 ) * 0.1f, 7.0f, 0.5f, i % 20 == 0 ? "sand" : "water" );

		world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );

	}

}

int32_t tests::grain_fields_count ( const world::world& game, world::entity one, int32_t kind ) {

	play::graining_map map;
	sim::falling_field field;

	if ( !play::graining_read ( game, one, map ) || !sim::falling_open ( const_cast < uint8_t* > ( map.cells ), map.cells_size, field ) )
		return -1;

	return sim::falling_kinds_count ( field, static_cast < uint32_t > ( kind ) );

}

void tests::grain_fields_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::grains_2d made;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* records [ 2 ] = { world::types_at ( game.types, game.types.grains_2d ), world::types_at ( game.types, game.types.pour_2d ) };
	const char* names [ 2 ] = { "lathe::grains_2d", "lathe::pour_2d" };
	const int32_t sizes [ 2 ] = { sizeof ( lathe::grains_2d ), sizeof ( lathe::pour_2d ) };

	for ( int32_t t = 0; t < 2; t++ ) {

		int32_t found = code::model_find_type ( mirror, stock::text ( names [ t ] ), stock::text ( ) );
		bool same = records [ t ] && found >= 0 && records [ t ]->size == sizes [ t ] && records [ t ]->fields.count ( ) == mirror.types [ found ].fields.count ( );

		for ( int32_t f = 0; same && f < records [ t ]->fields.count ( ); f++ )
			same = mirror.types [ found ].fields [ f ].name == records [ t ]->fields [ f ].name;

		report.expect ( same, stock::writer ( ).add ( names [ t ] ).add ( " has the SDK's size, and the same fields for the inspector and for game code's generator" ).get ( ) );

	}

	report.expect ( records [ 0 ] && stock::bytes_equal ( records [ 0 ]->defaults.data ( ) + 24, reinterpret_cast < const uint8_t* > ( &made ) + 24, 20 ), "and the SDK's defaults" );

}

void tests::grain_fields_events_pour_where_they_say ( check& report ) {

	bodies_bench bench;

	grain_fields_bench_start ( bench );

	world::entity field = grain_fields_field ( bench.game, 64, 32, 8.0f );
	world::entity other = grain_fields_field ( bench.game, 64, 32, 8.0f );
	const double place [ 3 ] = { 10.0, 5.0, 0.0 };
	play::graining_map map;

	stock::bytes_copy ( world::world_write ( bench.game, field, bench.game.types.position ), place, 24 );
	grain_fields_pour ( bench.game, field, 12.0f, 5.5f, 0.25f, "stone" );
	grain_fields_pour ( bench.game, field, 40.0f, 5.5f, 0.25f, "stone" );
	grain_fields_pour ( bench.game, field, 14.0f, 5.5f, 0.25f, "marble" );
	world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );
	world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );

	int32_t stone = grain_fields_count ( bench.game, field, 1 );

	report.same ( stone, 12, "a quarter unit around the point at eight cells a unit is twelve cells of stone, poured once; past the field's edge or of a kind that is not in the kit, nothing" );
	report.same ( grain_fields_count ( bench.game, other, 1 ), 0, "and nothing in another field" );

	play::graining_read ( bench.game, field, map );

	sim::falling_field open;

	if ( !report.expect ( sim::falling_open ( const_cast < uint8_t* > ( map.cells ), map.cells_size, open ), "the cells are kept in the component" ) )
		return;

	report.expect ( ( open.cells [ 4 * 64 + 16 ] & FALLING_KIND ) == 1 && ( open.cells [ 3 * 64 + 15 ] & FALLING_KIND ) == 1 && ( open.cells [ 4 * 64 + 18 ] & FALLING_KIND ) == 0, "around cell 16 across and 4 up, two units and a half unit from the field's corner" );
	play::graining_close ( );

}

void tests::grain_fields_rewinds_to_the_same_cells ( check& report ) {

	bodies_bench bench;
	world::snapshot middle;

	grain_fields_bench_start ( bench );

	world::entity field = grain_fields_field ( bench.game, 160, 128, 16.0f );

	grain_fields_run ( bench, field, 120 );
	world::snapshot_take ( bench.game, middle );

	uint64_t then = world::snapshot_hash ( bench.game );

	grain_fields_run ( bench, field, 180 );

	uint64_t first = world::snapshot_hash ( bench.game );

	if ( !report.expect ( world::snapshot_restore ( bench.game, middle ), "the world goes back" ) )
		return;

	report.expect ( world::snapshot_hash ( bench.game ) == then && then != first, "to the cells it had" );
	grain_fields_run ( bench, field, 180 );
	report.expect ( world::snapshot_hash ( bench.game ) == first && grain_fields_count ( bench.game, field, 3 ) > 0, "and played again with the same pours, every cell ends the same" );
	play::graining_close ( );

}

void tests::grain_fields_steps_at_its_own_rate ( check& report ) {

	bodies_bench bench;

	grain_fields_bench_start ( bench );

	const float rates [ 3 ] = { 60.0f, 30.0f, 120.0f };
	const uint32_t steps [ 3 ] = { 60, 30, 120 };

	for ( int32_t i = 0; i < 3; i++ ) {

		world::entity one = grain_fields_field ( bench.game, 64, 256, 16.0f );
		play::graining_map map;
		sim::falling_field field;

		stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.grains_2d ) + 36, &rates [ i ], 4 );
		grain_fields_pour ( bench.game, one, 2.0f, 15.0f, 0.1f, "smoke" );

		for ( int32_t t = 0; t < 60; t++ ) {

			grain_fields_pour ( bench.game, one, 2.0f, 1.0f + static_cast < float > ( t ) * 0.1f, 0.2f, "sand" );
			world::schedule_run_phase ( bench.plan, bench.game, world::phase::AFTER_TICK, nullptr );

		}

		play::graining_read ( bench.game, one, map );
		sim::falling_open ( const_cast < uint8_t* > ( map.cells ), map.cells_size, field );
		report.expect ( field.step >= steps [ i ] - 1 && field.step <= steps [ i ], stock::writer ( ).add ( "a second of ticks is " ).number ( field.step ).add ( " steps at a rate of " ).number ( steps [ i ] ).get ( ) );

	}

	play::graining_close ( );

}

void tests::grain_fields_draws_a_pixel_a_cell ( check& report ) {

	bodies_bench bench;
	play::drawing_frame frame;
	code::module_picture drawn;
	stock::list < uint8_t > kinds;

	grain_fields_bench_start ( bench );

	world::entity field = grain_fields_field ( bench.game, 4, 2, 2.0f );

	kinds.fill ( 8, KINDS_AIR );
	kinds [ 0 ] = 4;
	play::graining_start_write ( bench.game, field, kinds );
	frame.scale = 10.0f;
	frame.width = 100.0f;
	frame.height = 80.0f;

	if ( !report.expect ( play::graining_picture ( bench.game, field, play::drawing_place ( bench.game, field ), frame, drawn ), "a field that has not run draws its start" ) )
		return;

	report.expect ( drawn.width == 4 && drawn.height == 2 && drawn.size [ 0 ] == 20.0f && drawn.size [ 1 ] == 10.0f && drawn.center [ 0 ] == 60.0f && drawn.center [ 1 ] == 35.0f, "four cells by two at two a unit, its lower left corner at the entity" );

	const uint8_t* water = drawn.pixels + 1 * 4 * 4;

	report.expect ( water [ 0 ] == 0x3F && water [ 1 ] == 0x74 && water [ 2 ] == 0xC8 && water [ 3 ] == 255 && drawn.pixels [ 3 ] == 0 && water [ 7 ] == 0, "the cell at the lower left in water's color, on the picture's last row, and air clear" );

	uint64_t version = drawn.version;

	play::graining_picture ( bench.game, field, play::drawing_place ( bench.game, field ), frame, drawn );
	report.expect ( drawn.version == version, "drawn again unchanged it keeps its version, so nothing is uploaded" );
	kinds [ 1 ] = 1;
	play::graining_start_write ( bench.game, field, kinds );
	play::graining_picture ( bench.game, field, play::drawing_place ( bench.game, field ), frame, drawn );
	report.expect ( drawn.version != version, "and changed it has a new one" );
	play::graining_close ( );

}

void tests::grain_fields_actions_paint_and_fill_as_one_step_each ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-grains", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	image::picture level;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > cells;
	play::graining_map map;
	const uint8_t colors [ 6 ] [ 4 ] = { { 0, 0, 0, 0 }, { 0x40, 0x70, 0xC0, 255 }, { 0, 0, 0, 0 }, { 0xD0, 0xB0, 0x60, 255 }, { 0x74, 0x70, 0x7C, 255 }, { 0x78, 0x48, 0x30, 255 } };

	animation::shelf_root ( root );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	level.width = 3;
	level.height = 2;
	level.pixels = static_cast < uint8_t* > ( stock::allocate ( 24, stock::memory_tag::ASSETS ) );
	stock::bytes_copy ( level.pixels, colors, 24 );
	image::png_write ( level, bytes );
	os::file_replace ( stock::path_join ( root, stock::text ( "level.png" ) ), bytes.data ( ), bytes.count ( ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	uint64_t id = workshop::actions_id ( workshop::actions_command ( registry, at, "entity_create_2d kind=grains x=2 y=1" ).value.get ( ) );
	stock::text named = stock::text ( stock::writer ( ).add ( " id=@" ).natural ( id ).get ( ) );
	world::entity one = world::scenes_find ( bench.game, id );
	int32_t steps = bench.doc.at;
	workshop::action_result painted = workshop::actions_command ( registry, at, stock::writer ( ).add ( "grains_paint x=4 y=2 size=4 kind=sand" ).add ( named ).get ( ) );

	play::graining_read ( bench.game, one, map );
	play::graining_start_read ( map, cells );
	report.expect ( painted.fine && painted.message == "painted 12 cells of sand" && bench.doc.at == steps + 1 && cells [ 16 * 256 + 32 ] == 3 && cells [ 16 * 256 + 34 ] == 0, painted.message.get ( ) );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "grains_paint x=4 y=2 size=4 kind=stone over=false" ).add ( named ).get ( ) );
	play::graining_read ( bench.game, one, map );
	play::graining_start_read ( map, cells );
	report.expect ( cells [ 16 * 256 + 32 ] == 3, "a dab that does not go over leaves the sand" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "grains_paint x=4 y=2 kind=mud" ).add ( named ).get ( ) ).fine, "a kind that is not in the kit is refused" );
	steps = bench.doc.at;

	workshop::action_result filled = workshop::actions_command ( registry, at, stock::writer ( ).add ( "grains_picture path=level.png" ).add ( named ).get ( ) );

	play::graining_read ( bench.game, one, map );
	play::graining_start_read ( map, cells );

	const uint8_t wanted [ 6 ] = { 3, 1, 2, 0, 4, 0 };

	report.expect ( filled.fine && bench.doc.at == steps + 1 && map.width == 3 && map.height == 2 && stock::bytes_equal ( cells.data ( ), wanted, 6 ), filled.message.get ( ) );
	workshop::actions_command ( registry, at, "edit_undo" );
	play::graining_read ( bench.game, one, map );
	play::graining_start_read ( map, cells );
	report.expect ( map.width == 256 && cells [ 16 * 256 + 32 ] == 3, "undo brings the field it replaced back" );

	stock::text make = stock::text ( stock::writer ( ).add ( "grains_kinds path=cave.grains" ).add ( named ).get ( ) );
	const char* mud = "lathe grains 1\nkind \"mud\" powder\ncolors \"#402010\"\n";
	stock::text file = stock::path_join ( root, stock::text ( "cave.grains" ) );

	report.expect ( workshop::actions_command ( registry, at, make.get ( ) ).fine && play::graining_read ( bench.game, one, map ) && stock::text ( map.kinds ) == "cave.grains" && play::graining_kit_find ( map.kinds )->kit.kinds.count ( ) == 11, "grains_kinds writes the starting kinds to a file and the field uses it" );
	report.expect ( !workshop::actions_command ( registry, at, make.get ( ) ).fine, "and never over a file that is there" );
	os::file_replace ( file, mud, stock::length ( mud ) );
	play::graining_forget ( stock::path_normalize ( file ) );
	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "grains_paint x=4 y=2 kind=mud" ).add ( named ).get ( ) ).fine, "a kind added to the file can be painted once the change is seen" );
	play::graining_close ( );
	animation::shelf_root ( stock::text ( ) );
	os::folder_remove_tree ( root );

}

void tests::grain_fields_brush_strokes_paint_the_scene_view ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > cells;
	fonts::face font;
	play::graining_map map;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t id = workshop::actions_id ( workshop::actions_command ( registry, at, "entity_create_2d kind=grains" ).value.get ( ) );
	world::entity one = world::scenes_find ( bench.game, id );

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is shown" ) )
		return;

	gui::node view = *found;

	made.selected = id;
	made.scene.camera.x = 8.0;
	made.scene.camera.y = 4.5;
	made.scene.camera.scale = 30.0;
	made.scene.camera.framed = true;
	shell_frame_at ( made, nullptr, false );

	float sx [ 2 ] = { };
	float sy [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ )
		workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 4.0 + 8.0 * i, 4.0, sx [ i ], sy [ i ] );

	int32_t steps = bench.doc.at;

	workshop::shell_act ( made, "grains_pick kind=water size=4" );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ], false, false, 0.0f );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 1 ], sy [ 1 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 1 ], sy [ 1 ], false, false, 0.0f );
	play::graining_read ( bench.game, one, map );
	play::graining_start_read ( map, cells );

	int32_t along = 0;

	for ( int32_t x = 64; x <= 192; x++ )
		along += cells [ 64 * 256 + x ] == 4 ? 1 : 0;

	report.same ( along, 129, "a drag pours every cell along it, skipping none when the pointer jumps" );
	report.expect ( made.selected == id && bench.doc.at == steps + 1, "as one step" );
	workshop::shell_act ( made, "edit_undo" );
	play::graining_read ( bench.game, one, map );
	play::graining_start_read ( map, cells );
	report.expect ( cells [ 64 * 256 + 128 ] == 0, "which undo takes back whole" );
	workshop::shell_act ( made, "tool_move" );
	report.expect ( !made.scene.grains.held, "and the move tool puts the brush down" );
	play::graining_close ( );

}

void tests::grain_fields_tests ( suite& into ) {

	into.add ( "grain_fields_types_match_the_sdk", grain_fields_types_match_the_sdk );
	into.add ( "grain_fields_events_pour_where_they_say", grain_fields_events_pour_where_they_say );
	into.add ( "grain_fields_rewinds_to_the_same_cells", grain_fields_rewinds_to_the_same_cells );
	into.add ( "grain_fields_steps_at_its_own_rate", grain_fields_steps_at_its_own_rate );
	into.add ( "grain_fields_draws_a_pixel_a_cell", grain_fields_draws_a_pixel_a_cell );
	into.add ( "grain_fields_actions_paint_and_fill_as_one_step_each", grain_fields_actions_paint_and_fill_as_one_step_each );
	into.add ( "grain_fields_brush_strokes_paint_the_scene_view", grain_fields_brush_strokes_paint_the_scene_view );

}