#include "tests/placing_tests/placing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/patterning_tests/patterning_tests.h"
#include "tests/space_tests/space_tests.h"
#include "workshop/shell/shell.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "animation/skeletal/shelf/shelf.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::placing_files ( const stock::text& game ) {

	image::picture made;
	stock::list < uint8_t > encoded;
	const char* triangle = "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
	const char* noise = "RIFF";

	made.create ( 2, 1, image::layout::RGBA8 );

	for ( int64_t i = 0; i < made.bytes ( ); i++ )
		made.pixels [ i ] = 200;

	return image::png_write ( made, encoded ) && os::file_replace ( stock::path_join ( game, "art/tree.png" ), encoded.data ( ), encoded.count ( ) ) == os::file_error::NONE
		&& os::file_replace ( stock::path_join ( game, "art/tri.obj" ), triangle, stock::text ( triangle ).size ( ) ) == os::file_error::NONE
		&& os::file_replace ( stock::path_join ( game, "sounds/hit.wav" ), noise, 4 ) == os::file_error::NONE;

}

void tests::placing_makes_entities_from_files ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_join ( root, "Bench" );

	if ( !report.expect ( placing_files ( game ), "a picture, a model and a sound are written to place" ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &opened;

	int32_t steps = bench.doc.steps.count ( );
	workshop::action_result flat = workshop::actions_command ( registry, at, "entity_place path=art/tree.png x=2 y=3" );
	stock::text text = journal_text ( bench );

	report.expect ( flat.fine && flat.value.starts ( "@" ) && bench.doc.steps.count ( ) == steps + 1, flat.message.get ( ) );
	report.expect ( text.find ( "name.value \"tree\"" ) >= 0 && text.find ( "sprite_2d.picture \"art/tree.png\"" ) >= 0 && text.find ( "position.value 2.0 3.0 0.0" ) >= 0, "the entity has the picture, its name and the place" );

	stock::text whole ( stock::writer ( ).add ( "entity_place path=" ).add ( workshop::actions_quoted ( stock::path_join ( game, "art/tree.png" ) ) ).add ( " x=1 z=-2 space=3d" ).get ( ) );
	workshop::action_result card = workshop::actions_command ( registry, at, whole.get ( ) );

	text = journal_text ( bench );
	report.expect ( card.fine && bench.doc.steps.count ( ) == steps + 2 && text.find ( "sprite_3d.picture \"art/tree.png\"" ) >= 0 && text.find ( "position.value 1.0 0.0 -2.0" ) >= 0, "in 3D a picture is an upright card where asked, and a whole path inside the game's folder works too" );

	workshop::action_result model = workshop::actions_command ( registry, at, "entity_place path=art/tri.obj x=4 space=3d" );
	workshop::action_result sound = workshop::actions_command ( registry, at, "entity_place path=sounds/hit.wav y=1" );

	text = journal_text ( bench );
	report.expect ( model.fine && sound.fine && text.find ( "model_3d.path \"art/tri.obj\"" ) >= 0 && text.find ( "sound_3d.clip \"sounds/hit.wav\"" ) >= 0 && bench.doc.steps.count ( ) == steps + 4, "a model is a model entity and a sound a sound, each one step" );

	workshop::action_result code = workshop::actions_command ( registry, at, "entity_place path=module/rules.cpp" );
	workshop::action_result outside = workshop::actions_command ( registry, at, "entity_place path=../outside.png" );

	report.expect ( !code.fine && code.message.find ( "only pictures, models, sounds, films and patterns" ) >= 0 && !outside.fine && bench.doc.steps.count ( ) == steps + 4, "anything else, or a file outside the game's folder, is refused without a step" );
	os::folder_remove_tree ( root );

}

void tests::placing_drags_from_content_into_the_scene ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_join ( root, "Bench" );

	placing_files ( game );

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;

	shell_bench_start ( bench );
	at.game = &opened;
	shell_bench_open ( bench );
	made.content.folder = stock::path_normalize ( stock::path_join ( game, "art" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::TEXT, "tree.png" );

	if ( !report.expect ( found && made.scene_drop.seen, "the picture shows as a tile beside the scene view" ) )
		return;

	gui::node tile = *found;
	float tx = tile.x + tile.width * 0.5f;
	float ty = tile.y + tile.height * 0.5f;
	float sx = made.scene_drop.x + made.scene_drop.width * 0.5f;
	float sy = made.scene_drop.y + made.scene_drop.height * 0.5f;
	int32_t steps = bench.doc.steps.count ( );

	shell_frame_point ( made, tx, ty, false );
	shell_frame_point ( made, tx, ty, true );
	shell_frame_point ( made, tx + 40.0f, ty - 40.0f, true );
	report.expect ( made.carrying.moving && shell_node ( made, gui::node_kind::TEXT, "Drag onto the scene or the hierarchy" ), "dragging a tile carries the file, saying where it can go" );

	made.ui.keys.escape = true;
	shell_frame_point ( made, sx, sy, true );
	shell_frame_point ( made, sx, sy, false );
	report.expect ( made.carrying.path.empty ( ) && bench.doc.steps.count ( ) == steps, "Escape drops nothing" );

	shell_frame_point ( made, tx, ty, false );
	shell_frame_point ( made, tx, ty, true );
	shell_frame_point ( made, tx + 40.0f, ty - 40.0f, true );
	shell_frame_point ( made, sx, sy, true );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Drop to place it here" ) != nullptr, "over the scene view it says it will land there" );

	double wx = 0.0;
	double wy = 0.0;

	workshop::views_scene_to_world ( made.scene.camera, made.scene_drop.x, made.scene_drop.y, made.scene_drop.width, made.scene_drop.height, sx, sy, wx, wy );
	shell_frame_point ( made, sx, sy, false );
	shell_frame_point ( made, sx, sy, false );

	stock::text text = journal_text ( bench );
	stock::writer where;
	bool told = false;

	for ( const stock::text& line : made.log )
		told = told || line.starts ( "entity_place path=" );

	where.add ( "position.value " ).real ( stock::round ( wx * 1000.0 ) / 1000.0 ).letter ( ' ' ).real ( stock::round ( wy * 1000.0 ) / 1000.0 ).add ( " 0.0" );

	report.expect ( bench.doc.steps.count ( ) == steps + 1 && text.find ( "sprite_2d.picture \"art/tree.png\"" ) >= 0 && text.find ( where.get ( ) ) >= 0 && made.selected != 0 && told, text.get ( ) );

	shell_frame_point ( made, tx, ty, false );
	shell_frame_point ( made, tx, ty, true );
	shell_frame_point ( made, tx + 40.0f, ty - 40.0f, true );
	shell_frame_point ( made, tx + 40.0f, ty - 40.0f, false );
	report.expect ( bench.doc.steps.count ( ) == steps + 1 && made.carrying.path.empty ( ), "dropped anywhere else, nothing is placed" );
	os::folder_remove_tree ( root );

}

void tests::placing_rests_copies_on_surfaces ( check& report ) {

	patterning_bench bench;

	if ( !report.expect ( patterning_start ( bench ), "a scene with a crate and its lid is made" ) )
		return;

	workshop::document& doc = bench.level.doc;

	workshop::journal_set ( doc, bench.top, "mesh_3d.shape", "0" );
	workshop::journal_set ( doc, bench.lid, "mesh_3d.shape", "0" );
	workshop::journal_set ( doc, bench.lid, "position.value", "0 -1 0" );

	if ( !report.expect ( patterning_do ( bench, "pattern_make", bench.top, "path=patterns/crate.pattern" ).fine, "a crate becomes a pattern" ) )
		return;

	int32_t steps = doc.steps.count ( );
	workshop::action_result floor = patterning_do ( bench, "entity_place", 0, "path=patterns/crate.pattern x=2 y=0.7 z=1 rest=\"0 1 0\" space=3d" );
	uint64_t first = workshop::actions_id ( floor.value.get ( ) );

	report.expect ( floor.fine && doc.steps.count ( ) == steps + 1 && patterning_says ( bench, first, "position.value 2.0 2.2 1.0" ), "the lowest part of the copy, a cube under it, stands on the floor" );

	workshop::action_result wall = patterning_do ( bench, "entity_place", 0, "path=patterns/crate.pattern x=5 y=1 rest=\"-2 0 0\" space=3d" );

	report.expect ( wall.fine && patterning_says ( bench, workshop::actions_id ( wall.value.get ( ) ), "position.value 4.5 1.0 0.0" ), "against a wall it touches with its side" );

	workshop::journal_set ( doc, first, "scale.value", "2 2 2" );

	workshop::action_result under = patterning_do ( bench, "entity_place", 0, stock::writer ( ).add ( "path=patterns/crate.pattern rest=\"0 1 0\" space=3d parent=@" ).natural ( first ).take ( ).get ( ) );

	report.expect ( under.fine && patterning_says ( bench, workshop::actions_id ( under.value.get ( ) ), "position.value 0.0 1.5 0.0" ), "under a parent it moves in the parent's own units" );
	steps = doc.steps.count ( );
	report.expect ( !patterning_do ( bench, "entity_place", 0, "path=patterns/crate.pattern rest=\"0 0 0\"" ).fine && !patterning_do ( bench, "entity_place", 0, "path=patterns/crate.pattern rest=up" ).fine && doc.steps.count ( ) == steps, "a surface that faces nowhere is refused without a step" );
	patterning_end ( bench );

}

void tests::placing_drops_onto_what_is_under_the_pointer ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	bench.at.game = &opened;

	uint64_t crate = workshop::journal_create ( bench.doc );
	uint64_t table = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, crate, "position.value", "40 0.5 0" );
	workshop::journal_set ( bench.doc, table, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, table, "position.value", "0 0.35 0" );
	workshop::journal_set ( bench.doc, table, "scale.value", "6 0.7 6" );

	stock::text line = stock::writer ( ).add ( "pattern_make path=patterns/crate.pattern id=@" ).natural ( crate ).take ( );

	report.expect ( workshop::actions_command ( bench.registry, bench.at, line.get ( ) ).fine, "a crate becomes a pattern" );
	shell_bench_open ( bench );
	made.content.folder = stock::path_normalize ( stock::path_join ( stock::path_join ( root, "Bench" ), "patterns" ) );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::TEXT, "crate." );

	if ( !report.expect ( found && made.scene.space && made.scene_drop.seen, "the pattern shows as a tile beside the 3D view" ) )
		return;

	gui::node tile = *found;
	float tx = tile.x + tile.width * 0.5f;
	float ty = tile.y + tile.height * 0.5f;
	const double spots [ 2 ] [ 3 ] = { { 1.0, 0.7, 1.5 }, { 1.0, 0.0, 4.5 } };
	const double heights [ 2 ] = { 1.2, 0.5 };

	made.scene.orbit.yaw = 0.6f;
	made.scene.orbit.pitch = 0.6f;
	made.scene.orbit.distance = 16.0f;

	for ( int32_t i = 0; i < 2; i++ ) {

		workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, made.scene_drop.x, made.scene_drop.y, made.scene_drop.width, made.scene_drop.height );
		float sx = 0.0f;
		float sy = 0.0f;

		workshop::handling_screen ( seen, spots [ i ], sx, sy );
		shell_frame_point ( made, tx, ty, false );
		shell_frame_point ( made, tx, ty, true );
		shell_frame_point ( made, tx + 40.0f, ty - 40.0f, true );
		shell_frame_point ( made, sx, sy, true );
		shell_frame_point ( made, sx, sy, false );

		stock::vector3d placed = space_position ( bench.game, made.selected );

		report.expect ( made.selected != crate && made.selected != table && stock::abs ( placed.x - spots [ i ] [ 0 ] ) < 0.02 && stock::abs ( placed.y - heights [ i ] ) < 0.003 && stock::abs ( placed.z - spots [ i ] [ 2 ] ) < 0.02, stock::writer ( ).add ( i == 0 ? "dropped over the table it stands on it, at " : "dropped beside it, on the ground, at " ).fixed ( placed.x, 3 ).add ( " " ).fixed ( placed.y, 3 ).add ( " " ).fixed ( placed.z, 3 ).take ( ).get ( ) );

	}

	animation::shelf_close ( );
	os::folder_remove_tree ( root );

}

void tests::placing_tests ( suite& into ) {

	into.add ( "placing_makes_entities_from_files", placing_makes_entities_from_files );
	into.add ( "placing_drags_from_content_into_the_scene", placing_drags_from_content_into_the_scene );
	into.add ( "placing_rests_copies_on_surfaces", placing_rests_copies_on_surfaces );
	into.add ( "placing_drops_onto_what_is_under_the_pointer", placing_drops_onto_what_is_under_the_pointer );

}