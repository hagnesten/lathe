#include "tests/planting_tests/planting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/links/links.h"
#include "content/packs/mounting/mounting.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "workshop/views/tree/tree.h"
#include "world/lines/lines.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::planting_bench ( check& report, mixing_bench& made, const char* path ) {

	models::tree_recipe oak;

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return false;

	models::trees_grower ( stock::text ( "oak" ), oak );
	oak.seed = 7;
	oak.height = 8.0f;
	build_write ( made.root, "oak.tree", models::trees_text ( oak ).get ( ) );
	build_write ( made.root, "broken.tree", "lathe tree 1\nheight tall\n" );
	made.made.planting.path = stock::text ( path );

	return true;

}

stock::text tests::planting_file ( const mixing_bench& made, const char* path ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, path ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::planting_show ( mixing_bench& made, float width, float height ) {

	gui::pointer_state away;

	workshop::shell_show ( made.made, workshop::dock_view::TREE );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made.made, width, height, away );

}

const gui::node* tests::planting_row ( const mixing_bench& made, const char* field ) {

	const gui::context& ui = made.made.ui;
	int32_t at = models::trees_field_find ( stock::text ( field ) );

	for ( const gui::node& one : ui.nodes )
		if ( at >= 0 && one.kind == gui::node_kind::TEXT && one.want_width == TREE_VIEW_NAME && one.tip == models::trees_field ( at ).row->tip && one.words == workshop::views_tree_label ( at ) )
			return &ui.nodes [ one.parent ];

	return nullptr;

}

const gui::node* tests::planting_button ( const mixing_bench& made, const char* words ) {

	for ( const gui::node& one : made.made.ui.nodes )
		if ( ( one.kind == gui::node_kind::BUTTON || one.kind == gui::node_kind::SELECTABLE ) && one.words == words && one.width > 0.0f )
			return &one;

	return nullptr;

}

int32_t tests::planting_models ( const mixing_bench& made, stock::text& last ) {

	stock::lines_writer written;

	world::scene_write ( *made.bench.doc.in, written );

	stock::text scene = written.out.take ( );
	stock::text mark ( "model_3d.path \"" );
	int32_t count = 0;

	for ( int32_t at = scene.find ( mark.get ( ) ); at >= 0; at = scene.find ( mark.get ( ) ) ) {

		scene = scene.part ( at + mark.size ( ), scene.size ( ) - at - mark.size ( ) );
		last = scene.part ( 0, scene.find ( "\"" ) );
		count++;

	}

	return count;

}

bool tests::planting_names ( const mixing_bench& made, const char* model ) {

	stock::lines_writer written;

	world::scene_write ( *made.bench.doc.in, written );

	return written.out.take ( ).find ( model ) >= 0;

}

void tests::planting_actions_edit_the_file_and_undo ( check& report ) {

	mixing_bench made;

	if ( !planting_bench ( report, made, "oak.tree" ) )
		return;

	stock::text before = planting_file ( made, "oak.tree" );

	workshop::shell_act ( made.made, "tree_set path=oak.tree field=height value=12.5" );
	report.expect ( planting_file ( made, "oak.tree" ).find ( "height 12.5" ) >= 0 && made.bench.doc.at == 1, made.made.status.get ( ) );
	workshop::shell_act ( made.made, "tree_set path=oak.tree field=height value=12.5" );
	report.same ( made.bench.doc.at, 1, "the same value again is no step" );
	workshop::shell_act ( made.made, "tree_set path=oak.tree field=leaf_color value=\"0.5 0.25 0.125\"" );
	report.expect ( planting_file ( made, "oak.tree" ).find ( "leaf_color 0.5 0.25 0.125" ) >= 0, "a color takes three numbers" );
	workshop::shell_act ( made.made, "edit_undo" );
	workshop::shell_act ( made.made, "edit_undo" );
	report.expect ( planting_file ( made, "oak.tree" ) == before, "undo puts the recipe back as it was" );
	workshop::shell_act ( made.made, "edit_redo" );
	report.expect ( planting_file ( made, "oak.tree" ).find ( "height 12.5" ) >= 0, "and redo changes it again" );
	workshop::shell_act ( made.made, "tree_new path=trees/tall.tree kind=pine" );
	report.expect ( planting_file ( made, "trees/tall.tree" ).starts ( "lathe tree 1" ) && made.made.planting.path == "trees/tall.tree", "a new tree is written, folder and all, and shown" );
	mixing_bench_close ( made );

}

void tests::planting_actions_refuse_what_would_break_it ( check& report ) {

	mixing_bench made;
	const char* lines [ 9 ] [ 2 ] = {
		{ "tree_set path=oak.tree field=height value=tall", "height" },
		{ "tree_set path=oak.tree field=wheels value=4", "wheels" },
		{ "tree_set path=gone.tree field=height value=4", "there is no tree at gone.tree; tree_new makes one" },
		{ "tree_set path=broken.tree field=height value=4", "height" },
		{ "tree_set path=oak.tree field=leaf_picture value=missing.png", "missing.png is not in the tree's folder" },
		{ "tree_new path=oak.tree", "there is already a oak.tree" },
		{ "tree_new path=oak.txt", "a tree's path ends in .tree" },
		{ "tree_place path=gone.tree", "there is no tree at gone.tree; tree_new makes one" },
		{ "tree_place path=oak.tree count=900", "count" }
	};

	if ( !planting_bench ( report, made, "oak.tree" ) )
		return;

	stock::text before = planting_file ( made, "oak.tree" );

	for ( const auto& line : lines ) {

		workshop::shell_act ( made.made, line [ 0 ] );
		report.expect ( made.made.status_wrong && made.made.status.find ( line [ 1 ] ) >= 0, stock::writer ( ).add ( line [ 0 ] ).add ( ": " ).add ( made.made.status ).take ( ).get ( ) );

	}

	report.expect ( made.bench.doc.at == 0 && planting_file ( made, "oak.tree" ) == before, "and nothing refused is a step" );
	mixing_bench_close ( made );

}

void tests::planting_places_a_grove_in_one_step ( check& report ) {

	mixing_bench made;
	stock::text last;

	if ( !planting_bench ( report, made, "oak.tree" ) )
		return;

	int32_t before = planting_models ( made, last );

	workshop::shell_act ( made.made, "tree_place path=oak.tree count=12 variant=3 x=10" );
	report.same ( planting_models ( made, last ) - before, 12, "twelve trees are placed" );
	report.expect ( planting_names ( made, "\"oak.tree?variant=14\"" ) && planting_names ( made, "\"oak.tree?variant=3\"" ) && made.bench.doc.at == 1, stock::writer ( ).add ( "each is the next variant, and all of them one step: " ).add ( last ).take ( ).get ( ) );
	workshop::shell_act ( made.made, "edit_undo" );
	report.same ( planting_models ( made, last ), before, "one undo takes the grove away" );
	workshop::shell_act ( made.made, "tree_place path=oak.tree age=0.5" );
	report.expect ( planting_models ( made, last ) == before + 1 && last == "oak.tree?age=0.5", last.get ( ) );

	stock::text one = made.made.selected ? stock::writer ( ).add ( "tree_use path=oak.tree variant=9 id=@" ).natural ( made.made.selected ).take ( ) : stock::text ( );

	if ( !one.empty ( ) ) {

		workshop::shell_act ( made.made, one.get ( ) );
		report.expect ( planting_models ( made, last ) == before + 1 && last == "oak.tree?variant=9", last.get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::planting_view_drags_types_and_picks ( check& report ) {

	mixing_bench made;

	if ( !planting_bench ( report, made, "oak.tree" ) )
		return;

	planting_show ( made, 1920.0f, 1080.0f );

	const gui::node* row = planting_row ( made, "height" );
	const gui::node* number = mixing_within ( made, row, gui::node_kind::FIELD, "8.0" );

	if ( !report.expect ( row && number && planting_row ( made, "branch_count" ), !row ? "the height has a row" : !number ? "the height has its number" : "the count of branches has a row" ) ) {

		mixing_bench_close ( made );

		return;

	}

	gui::node held = *number;
	stock::text before = planting_file ( made, "oak.tree" );
	float y = held.y + held.height * 0.5f;
	float x = held.x - 60.0f;

	mixing_pointer ( made, x, y, false );
	mixing_pointer ( made, x, y, true );
	mixing_pointer ( made, x - 30.0f, y, true );

	float dragged = made.made.planting.laid.height;

	report.expect ( dragged != 8.0f && made.bench.doc.at == 0 && planting_file ( made, "oak.tree" ) == before, stock::writer ( ).add ( "a dragged slider shows at once, " ).real ( dragged ).add ( ", and is not in the file yet" ).take ( ).get ( ) );
	mixing_pointer ( made, x - 30.0f, y, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.bench.doc.at == 1 && made.made.planting.own.height == dragged, "letting go writes it in one step" );
	mixing_click ( made, mixing_within ( made, planting_row ( made, "height" ), gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "9.5" );
	report.expect ( planting_file ( made, "oak.tree" ).find ( "height 9.5" ) >= 0 && made.bench.doc.at == 2, "a typed number is one step too" );
	workshop::shell_act ( made.made, "edit_undo" );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.made.planting.laid.height == dragged, "undo shows in the view" );
	made.made.planting.folded = 0x1Fu;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( !planting_row ( made, "height" ), "a folded group hides its rows" );
	made.made.planting.folded = 0;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );

	for ( int32_t i = 0; i < TREE_FIELDS_ALL; i++ )
		report.expect ( models::trees_field_name ( i ).empty ( ) || planting_row ( made, models::trees_field_name ( i ).get ( ) ), stock::writer ( ).add ( models::trees_field_name ( i ) ).add ( " has a row" ).take ( ).get ( ) );

	int32_t counted = 0;

	for ( const workshop::tree_group& one : workshop::tree_groups )
		counted += one.count;

	report.same ( counted, TREE_FIELDS, "and each stands in one group" );
	made.made.planting.folded = 0x1Fu;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_click ( made, mixing_within ( made, planting_row ( made, "bark_picture" ), gui::node_kind::BUTTON, "Browse" ) );
	report.expect ( made.made.planting.browse == "bark_picture", "a picture is picked with the system's file dialog" );
	made.made.planting.path = stock::text ( "broken.tree" );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( made.made.planting.problem.find ( "height" ) >= 0 && !planting_row ( made, "bark_picture" ), "a file that cannot be read says why in place of its rows" );
	mixing_bench_close ( made );

}

void tests::planting_view_turns_grows_and_varies ( check& report ) {

	mixing_bench made;
	stock::text last;

	if ( !planting_bench ( report, made, "oak.tree" ) )
		return;

	planting_show ( made, 1920.0f, 1080.0f );

	const gui::node* seen = nullptr;

	for ( const gui::node& one : made.made.ui.nodes )
		if ( one.draw == workshop::views_tree_draw )
			seen = &one;

	if ( !report.expect ( seen && seen->height > 300.0f, "the tree is shown large beside its recipe" ) ) {

		mixing_bench_close ( made );

		return;

	}

	float x = seen->x + seen->width * 0.5f;
	float y = seen->y + seen->height * 0.5f;
	float yaw = made.made.planting.yaw;

	mixing_pointer ( made, x, y, false );
	mixing_pointer ( made, x, y, true );
	mixing_pointer ( made, x + 50.0f, y, true );
	mixing_pointer ( made, x + 50.0f, y, false );
	report.expect ( stock::abs ( made.made.planting.yaw - yaw - 0.5f ) < 0.01f, "dragging turns the tree" );
	mixing_click ( made, planting_button ( made, "2" ) );
	report.same ( made.made.planting.asked.level, 2, "a click shows a farther level of detail" );
	mixing_click ( made, planting_button ( made, "Five variants" ) );
	report.expect ( made.made.planting.row, "and another shows five variants side by side" );
	mixing_click ( made, planting_button ( made, "Grow" ) );
	report.expect ( made.made.planting.growing != 0 && workshop::views_tree_age ( made.made.planting ) < 1.0f, "Grow starts from a seedling" );
	mixing_click ( made, planting_button ( made, "Grow" ) );
	report.expect ( made.made.planting.growing == 0 && made.bench.doc.at == 0, "and stops, and looking is never a step" );
	made.made.planting.asked.variant = PLANTING_TESTS_MORE;
	mixing_pointer ( made, 0.0f, 0.0f, false );

	int32_t before = planting_models ( made, last );

	mixing_click ( made, planting_button ( made, "Place" ) );
	report.expect ( planting_models ( made, last ) == before + 1 && last == "oak.tree?variant=5", last.get ( ) );
	mixing_bench_close ( made );

}

void tests::planting_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 1000.0f } };

	if ( !planting_bench ( report, made, "oak.tree" ) )
		return;

	for ( const auto& size : sizes ) {

		stock::writer said;

		planting_show ( made, size [ 0 ], size [ 1 ] );

		int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

		report.expect ( notes == 0 && planting_row ( made, "seed" ), stock::writer ( ).add ( "at " ).number ( static_cast < int64_t > ( size [ 0 ] ) ).add ( ": " ).add ( notes == 0 ? "nothing is cut, overlaps or spills" : said.get ( ) ).take ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::planting_finds_files_beside_the_project ( check& report ) {

	mixing_bench made;

	if ( !planting_bench ( report, made, "art/oak.tree" ) )
		return;

	build_write ( made.root, "art/oak.tree", planting_file ( made, "oak.tree" ).get ( ) );
	made.game.folder = stock::path_join ( made.root, "project" );
	made.game.file = stock::path_join ( made.game.folder, "Grove.project" );
	planting_show ( made, 1920.0f, 1080.0f );
	report.expect ( made.made.planting.problem.empty ( ) && planting_row ( made, "height" ), made.made.planting.problem.empty ( ) ? "a tree is found beside the project's own folder, as the scene finds it" : made.made.planting.problem.get ( ) );
	workshop::shell_act ( made.made, "tree_set path=art/oak.tree field=height value=5" );
	report.expect ( !made.made.status_wrong && planting_file ( made, "art/oak.tree" ).find ( "height 5" ) >= 0, made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::planting_ships_the_recipe_and_its_pictures ( check& report ) {

	mixing_bench made;
	ship::ship_request asked;
	ship::ship_result result;
	content::asset_links links;
	models::model grown;
	stock::text why;
	const char* wanted [ 2 ] = { "trees/oak.tree", "trees/bark/old.png" };

	if ( !planting_bench ( report, made, "" ) )
		return;

	build_write ( made.root, "trees/oak.tree", planting_file ( made, "oak.tree" ).get ( ) );
	build_write ( made.root, "trees/bark/old.png", "a picture" );
	workshop::shell_act ( made.made, "tree_set path=trees/oak.tree field=bark_picture value=bark/old.png" );
	report.expect ( !made.made.status_wrong, made.made.status.get ( ) );
	build_write ( made.root, "main.scene", "lathe scene 1\n@1 entity\n@1 model_3d.path \"trees/oak.tree?variant=4&age=0.3\"\n" );
	content::links_scan ( links, made.root );

	int32_t tree = content::links_find ( links, stock::path_join ( links.root, wanted [ 0 ] ) );
	int32_t bark = content::links_find ( links, stock::path_join ( links.root, wanted [ 1 ] ) );

	report.expect ( tree >= 0 && !links.files [ tree ].users.empty ( ), "the scene counts as a user of the tree it shows a variant of" );
	report.expect ( tree >= 0 && bark >= 0 && links.files [ tree ].uses.find ( bark ) >= 0, "and the tree of its bark" );
	asked.content = made.root;
	asked.out = stock::path_join ( made.folder, "out" );
	asked.name = stock::text ( "Grove" );

	bool shipped = os::folder_ready ( asked.out ) && ship::ship_files ( asked, stock::text ( "lathe scene 1\n@1 entity\n@1 model_3d.path \"trees/oak.tree?variant=4&age=0.3\"\n" ), result ) && ship::ship_pack ( asked, result ) && ship::player_mount ( asked.out, asked.name, why );

	report.expect ( shipped, result.problem.empty ( ) ? why.get ( ) : result.problem.get ( ) );

	for ( const char* file : wanted )
		report.expect ( content::mounting_exists ( stock::path_join ( asked.out, file ) ), file );

	models::model_load ( stock::path_join ( asked.out, "trees/oak.tree?variant=4&age=0.3" ), grown, why );
	report.expect ( grown.indices.count ( ) > 0, why.empty ( ) ? "the shipped game grows the tree" : why.get ( ) );
	content::mounting_drop ( asked.out );
	mixing_bench_close ( made );

}

void tests::planting_tests ( suite& into ) {

	into.add ( "planting_actions_edit_the_file_and_undo", planting_actions_edit_the_file_and_undo );
	into.add ( "planting_actions_refuse_what_would_break_it", planting_actions_refuse_what_would_break_it );
	into.add ( "planting_places_a_grove_in_one_step", planting_places_a_grove_in_one_step );
	into.add ( "planting_view_drags_types_and_picks", planting_view_drags_types_and_picks );
	into.add ( "planting_view_turns_grows_and_varies", planting_view_turns_grows_and_varies );
	into.add ( "planting_finds_files_beside_the_project", planting_finds_files_beside_the_project );
	into.add ( "planting_ships_the_recipe_and_its_pictures", planting_ships_the_recipe_and_its_pictures );
	into.add ( "planting_view_measures_up", planting_view_measures_up );

}