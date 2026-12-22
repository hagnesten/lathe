#include "tests/placing_tests/placing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/content_tests/content_tests.h"
#include "workshop/shell/shell.h"
#include "workshop/views/scene/scene.h"
#include "image/png/png.h"
#include "fonts/builtin/pixel/pixel.h"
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

	report.expect ( flat.fine && flat.value.starts ( "@" ) && bench.doc.steps.count ( ) == steps + 1 && text.find ( "name.value \"tree\"" ) >= 0 && text.find ( "sprite_2d.picture \"art/tree.png\"" ) >= 0 && text.find ( "position.value 2.0 3.0 0.0" ) >= 0, flat.message.get ( ) );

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

	report.expect ( !code.fine && code.message.find ( "only pictures, models and sounds" ) >= 0 && !outside.fine && bench.doc.steps.count ( ) == steps + 4, "anything else, or a file outside the game's folder, is refused without a step" );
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

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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

	workshop::views_scene_to_world ( made.camera, made.scene_drop.x, made.scene_drop.y, made.scene_drop.width, made.scene_drop.height, sx, sy, wx, wy );
	shell_frame_point ( made, sx, sy, false );
	shell_frame_point ( made, sx, sy, false );

	stock::text text = journal_text ( bench );
	stock::writer where;

	where.add ( "position.value " ).real ( stock::round ( wx * 1000.0 ) / 1000.0 ).letter ( ' ' ).real ( stock::round ( wy * 1000.0 ) / 1000.0 ).add ( " 0.0" );

	report.expect ( bench.doc.steps.count ( ) == steps + 1 && text.find ( "sprite_2d.picture \"art/tree.png\"" ) >= 0 && text.find ( where.get ( ) ) >= 0 && made.selected != 0 && made.log.back ( ).starts ( "entity_place path=" ), text.get ( ) );

	shell_frame_point ( made, tx, ty, false );
	shell_frame_point ( made, tx, ty, true );
	shell_frame_point ( made, tx + 40.0f, ty - 40.0f, true );
	shell_frame_point ( made, tx + 40.0f, ty - 40.0f, false );
	report.expect ( bench.doc.steps.count ( ) == steps + 1 && made.carrying.path.empty ( ), "dropped anywhere else, nothing is placed" );
	os::folder_remove_tree ( root );

}

void tests::placing_tests ( suite& into ) {

	into.add ( "placing_makes_entities_from_files", placing_makes_entities_from_files );
	into.add ( "placing_drags_from_content_into_the_scene", placing_drags_from_content_into_the_scene );

}