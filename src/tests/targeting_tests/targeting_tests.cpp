#include "tests/targeting_tests/targeting_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/content_tests/content_tests.h"
#include "workshop/finding/finding.h"
#include "workshop/targeting/targeting.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::targeting_lists_what_fits_a_field ( check& report ) {

	journal_bench bench;
	workshop::find_target target;
	stock::list < stock::text > files;
	stock::list < workshop::find_hit > hits;

	journal_bench_start ( bench );

	uint64_t rocket = workshop::journal_create ( bench.doc );
	uint64_t ground = workshop::journal_create ( bench.doc );

	target.active = true;
	target.entity = rocket;
	target.kind = TARGETING_ENTITY;
	workshop::finding_search_for ( &bench.game, bench.scene, files, target, "", hits );
	report.expect ( hits.count ( ) == 2 && hits [ 0 ].words == "None" && hits [ 0 ].id == 0 && hits [ 1 ].id == ground, "an entity field offers None and every other entity of the scene, not the one it belongs to" );

	workshop::finding_search_for ( &bench.game, bench.scene, files, target, "zzz", hits );
	report.expect ( hits.empty ( ), "and what is typed narrows them" );

	files.push ( stock::text ( "art/tree.png" ) );
	files.push ( stock::text ( "art/hero.aseprite" ) );
	files.push ( stock::text ( "sounds/hit.wav" ) );
	files.push ( stock::text ( "module/rules.cpp" ) );
	target.kind = TARGETING_FILE;
	target.asset = TYPES_ASSET_PICTURE;
	workshop::finding_search_for ( &bench.game, bench.scene, files, target, "", hits );
	report.expect ( hits.count ( ) == 3 && hits [ 0 ].words == "None" && hits [ 1 ].line == "art/tree.png" && hits [ 2 ].line == "art/hero.aseprite" && hits [ 1 ].detail == "picture  art/tree.png", "a picture field offers only pictures, by their place in the game's folder" );

	target.asset = TYPES_ASSET_SOUND;
	workshop::finding_search_for ( &bench.game, bench.scene, files, target, "hit", hits );
	report.expect ( hits.count ( ) == 1 && hits [ 0 ].words == "hit.wav", "a sound field only sounds" );

	const world::type_record* sprite = world::types_at ( bench.game.types, bench.game.types.sprite_2d );
	const world::type_record* sound = world::types_at ( bench.game.types, world::types_find ( bench.game.types, "sound_3d" ) );
	const world::type_record* model = world::types_at ( bench.game.types, world::types_find ( bench.game.types, "model_3d" ) );

	report.expect ( sprite && sound && model && sprite->fields [ 0 ].asset == TYPES_ASSET_PICTURE && sound->fields [ 0 ].asset == TYPES_ASSET_SOUND && model->fields [ 0 ].asset == TYPES_ASSET_MODEL, "the built-in fields that name files say which kind" );
	report.expect ( world::field_names_asset ( "picture" ) == TYPES_ASSET_PICTURE && world::field_names_asset ( "hit_sound" ) == TYPES_ASSET_SOUND && world::field_names_asset ( "title_font" ) == TYPES_ASSET_FONT && world::field_names_asset ( "pictures" ) == TYPES_ASSET_NONE, "a game's text field is a file of a kind when it is named for it" );
	report.expect ( workshop::targeting_text_value ( stock::text ( "art/tree.png" ) ) == "\"art/tree.png\"", workshop::targeting_text_value ( stock::text ( "art/tree.png" ) ).get ( ) );

}

void tests::targeting_field_pick_opens_the_finder ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::find_target target;
	workshop::dock_layout layout;
	bool finding = false;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t rocket = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, rocket, "nav_agent_3d" );

	stock::text line ( stock::writer ( ).add ( "field_pick id=@" ).natural ( rocket ).add ( " field=nav_agent_3d.mesh" ).get ( ) );
	workshop::action_result alone = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( !alone.fine, "without the editor's window there is nothing to pick in" );

	workshop::dock_workspace_2d ( layout );
	at.layout = &layout;
	at.finding = &finding;
	at.reference = &target;

	workshop::action_result color = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "field_pick id=@" ).natural ( rocket ).add ( " field=shape_2d.color" ).get ( ) ).get ( ) );
	workshop::action_result missing = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "field_pick id=@" ).natural ( rocket ).add ( " field=nav_agent_3d.nothing" ).get ( ) ).get ( ) );

	report.expect ( !color.fine && color.message.find ( "neither a link nor a file" ) >= 0 && !missing.fine && !finding, "a field that points at nothing, or that does not exist, is refused" );

	workshop::action_result fine = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( fine.fine && finding && target.active && target.entity == rocket && target.field == "nav_agent_3d.mesh" && target.kind == TARGETING_ENTITY && fine.message == "picking an entity for nav_agent_3d.mesh", fine.message.get ( ) );
	report.expect ( !workshop::actions_find ( registry, "field_pick" )->journaled, "and opening the finder is not an undo step" );

}

void tests::targeting_picks_links_and_files_in_the_inspector ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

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

	uint64_t rocket = workshop::journal_create ( bench.doc );
	uint64_t ground = workshop::journal_create ( bench.doc );

	workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=@" ).natural ( ground ).add ( " name=Ground" ).get ( ) ).get ( ) );
	workshop::journal_add ( bench.doc, rocket, "nav_agent_3d" );
	workshop::journal_add ( bench.doc, rocket, "sprite_2d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = rocket;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t buttons = 0;

	for ( const gui::node& one : made.ui.nodes )
		buttons += one.kind == gui::node_kind::BUTTON && one.words == "Pick" ? 1 : 0;

	report.expect ( buttons == 3 && shell_field ( made, "None" ), "the link, the picture and its normals each have a pick button, and an empty link reads None" );

	shell_click ( made, gui::node_kind::BUTTON, "Pick" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.finder.open && made.finder.target.active && made.finder.target.entity == rocket, "a pick button opens the finder for its field" );

	made.ui.keys.escape = true;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !made.finder.open && !made.finder.target.active, "Escape closes it without picking" );

	int32_t steps = bench.doc.steps.count ( );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_pick id=@" ).natural ( rocket ).add ( " field=nav_agent_3d.mesh" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* heading = nullptr;

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::TEXT && one.words.starts ( "Pick an entity for" ) )
			heading = &one;

	report.expect ( heading && shell_menu_item ( made, "None" ) && shell_menu_item ( made, "Ground" ) && !shell_menu_item ( made, "Rocket" ), "the finder says what it picks for, and lists None and the other entities" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Ground" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::text linked ( stock::writer ( ).add ( "nav_agent_3d.mesh @" ).natural ( ground ).get ( ) );

	report.expect ( !made.finder.open && !made.finder.target.active && journal_text ( bench ).find ( linked.get ( ) ) >= 0 && bench.doc.steps.count ( ) == steps + 1 && shell_field ( made, "Ground" ), "picking one links it, one undoable step, and the field shows its name" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_pick id=@" ).natural ( rocket ).add ( " field=sprite_2d.picture" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_menu_item ( made, "hero.png" ) && !shell_menu_item ( made, "rules.cpp" ), "a picture field lists the game's pictures and nothing else" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "hero.png" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "sprite_2d.picture \"art/hero.png\"" ) >= 0 && bench.doc.steps.count ( ) == steps + 2, journal_text ( bench ).get ( ) );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "field_pick id=@" ).natural ( rocket ).add ( " field=nav_agent_3d.mesh" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "None" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "nav_agent_3d.mesh none" ) >= 0 && bench.doc.steps.count ( ) == steps + 3, "None clears the link" );

	workshop::shell_shortcut ( made, "Ctrl+K" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.finder.open && !made.finder.target.active && shell_hinted ( made, "Find actions" ), "the finder opened by Ctrl+K finds as before" );
	os::folder_remove_tree ( root );

}

void tests::targeting_tests ( suite& into ) {

	into.add ( "targeting_lists_what_fits_a_field", targeting_lists_what_fits_a_field );
	into.add ( "targeting_field_pick_opens_the_finder", targeting_field_pick_opens_the_finder );
	into.add ( "targeting_picks_links_and_files_in_the_inspector", targeting_picks_links_and_files_in_the_inspector );

}