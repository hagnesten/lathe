#include "tests/handling_tests/handling_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "os/files/files/files.h"
#include "program/preferring/preferring.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "workshop/declaring/declaring.h"
#include "workshop/inking/inking.h"
#include "workshop/views/code/code.h"
#include "workshop/views/coding/coding.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/adding/adding.h"
#include "workshop/views/tabbing/tabbing.h"

void tests::handling_press ( workshop::shell& made, float x, float y, bool right, bool middle ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	pointer.down = !right && !middle;
	pointer.right = right;
	pointer.middle = middle;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	pointer.down = false;
	pointer.right = false;
	pointer.middle = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

void tests::handling_makes_and_moves_files ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	workshop::action_registry registry;
	workshop::action_context at;

	workshop::actions_builtin ( registry );
	at.game = &opened;
	build_write ( stock::path_join ( game, "project" ), "worn.material", "lathe material 1\npicture \"art/hero.png\"\n" );
	report.expect ( workshop::actions_command ( registry, at, "content_new path=module/extra/extra.h" ).fine && os::file_exists ( stock::path_join ( game, "module/extra/extra.h" ) ), "a new file is made with the folders it needs" );
	report.expect ( !workshop::actions_command ( registry, at, "content_new path=module/rules.h" ).fine, "a file that is there is not written over" );
	report.expect ( !workshop::actions_command ( registry, at, "content_new path=art/what?.txt" ).fine && !workshop::actions_command ( registry, at, "content_new path=../outside.txt" ).fine, "bad names and places outside the game are refused" );
	report.expect ( workshop::actions_command ( registry, at, "content_folder path=notes" ).fine && os::file_is_folder ( stock::path_join ( game, "notes" ) ), "a new folder is made" );
	report.expect ( workshop::actions_command ( registry, at, "content_duplicate path=art/hero.png" ).fine && os::file_exists ( stock::path_join ( game, "art/hero 2.png" ) ), "a copy gets a free name" );
	report.expect ( workshop::actions_command ( registry, at, "content_rename path=art/hero.png name=knight.png" ).fine && os::file_exists ( stock::path_join ( game, "art/knight.png" ) ) && !os::file_exists ( stock::path_join ( game, "art/hero.png" ) ), "a file is renamed" );
	report.expect ( workshop::actions_command ( registry, at, "content_delete path=\"art/hero 2.png\"" ).fine && !os::file_exists ( stock::path_join ( game, "art/hero 2.png" ) ), "a file is deleted" );
	report.expect ( workshop::actions_command ( registry, at, "content_restore" ).fine && os::file_exists ( stock::path_join ( game, "art/hero 2.png" ) ), "and comes back where it was" );
	report.expect ( !workshop::actions_command ( registry, at, "content_restore" ).fine, "with nothing deleted there is nothing to bring back" );
	report.expect ( workshop::actions_command ( registry, at, "content_delete path=module" ).fine && !os::file_is_folder ( stock::path_join ( game, "module" ) ) && workshop::actions_command ( registry, at, "content_restore" ).fine && os::file_exists ( stock::path_join ( game, "module/extra/extra.h" ) ), "a whole folder goes and comes back" );
	report.expect ( !workshop::actions_command ( registry, at, "content_delete path=project" ).fine && os::file_exists ( project_file ), "the project's own file stays" );
	os::folder_remove_tree ( root );

}

void tests::handling_drags_flat_things ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t far = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position_2d.value", "2 1" );
	workshop::journal_set ( bench.doc, far, "position_2d.value", "12 7" );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	gui::node view;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::VIEWPORT, nullptr ), "the scene", view ) )
		return;

	float x = 0.0f;
	float y = 0.0f;
	float unit = static_cast < float > ( made.scene.camera.scale );
	int32_t steps = bench.doc.steps.count ( );
	double at [ 3 ] = { };

	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 2.0, 1.0, x, y );
	shell_pointer ( made, x, y, false, false, 0.0f );
	report.same ( made.cursor, SHELL_CURSOR_MOVE, "over something that can be dragged the cursor says so" );

	shell_pointer ( made, x, y, true, false, 0.0f );
	shell_pointer ( made, x + unit * 0.5f, y, true, false, 0.0f );
	shell_pointer ( made, x + unit, y - unit, true, false, 0.0f );
	report.same ( made.cursor, SHELL_CURSOR_MOVE, "and keeps saying so while it is dragged" );

	shell_pointer ( made, x + unit, y - unit, false, false, 0.0f );
	workshop::views_scene_local ( bench.game, world::scenes_find ( bench.game, one ), at [ 0 ], at [ 1 ], at [ 2 ] );
	report.close ( at [ 0 ], 3.0, 0.01, "dragging moves a flat position across" );
	report.close ( at [ 1 ], 2.0, 0.01, "and up" );

	stock::text saved = journal_text ( bench );

	report.expect ( saved.find ( "position_2d.value" ) >= 0 && saved.find ( " position.value" ) < 0, "the drag writes the flat position and adds no other" );
	report.same ( bench.doc.steps.count ( ), steps + 1, "as one step" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );
	shell_pointer ( made, x + 30.0f, y, false, false, 0.0f );
	shell_pointer ( made, x + 30.0f, y, true, false, 0.0f );
	shell_pointer ( made, x + 30.0f + unit * 0.5f, y - unit, true, false, 0.0f );
	shell_pointer ( made, x + 30.0f + unit, y - unit, true, false, 0.0f );
	shell_pointer ( made, x + 30.0f + unit, y - unit, false, false, 0.0f );
	workshop::views_scene_local ( bench.game, world::scenes_find ( bench.game, one ), at [ 0 ], at [ 1 ], at [ 2 ] );
	report.close ( at [ 0 ], 3.0, 0.01, "the arrow across moves it across" );
	report.close ( at [ 1 ], 1.0, 0.0001, "and never up" );

}

void tests::handling_lists_components ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "2" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* add = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.kind == gui::node_kind::FIELD && node.hint == "Add component" )
			add = &node;

	if ( !report.expect ( add != nullptr, "the inspector has the Add component field" ) )
		return;

	gui::node field = *add;

	handling_press ( made, field.x + field.width * 0.5f, field.y + field.height * 0.5f, false, false );
	report.expect ( made.adding.open && shell_node ( made, gui::node_kind::MENU_ITEM, "Camera 2D" ) && shell_node ( made, gui::node_kind::MENU_ITEM, "Animation" ), "a click on it lists the components there are" );

	stock::list < workshop::adding_hit > hits;
	bool held = false;

	workshop::views_adding_hits ( made, bench.game, "", hits );

	for ( const workshop::adding_hit& hit : hits )
		held = held || hit.type == "health";

	report.expect ( !held && hits.count ( ) > 3, "without those the entity has already" );

	workshop::journal_set ( bench.doc, one, "position_2d.value", "1 1" );
	workshop::views_adding_hits ( made, bench.game, "", hits );

	int32_t flat = -1;
	int32_t deep = -1;

	for ( int32_t i = 0; i < hits.count ( ); i++ ) {

		flat = hits [ i ].type.ends ( "_2d" ) ? i : flat;
		deep = deep < 0 && hits [ i ].type.ends ( "_3d" ) ? i : deep;

	}

	report.expect ( flat >= 0 && deep > flat, "for a flat entity the 2D ones come before the 3D ones" );

	made.ui.keys.typed = stock::text ( "lab" );
	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, false );
	report.expect ( made.adding.best == "label", "typing narrows the list to the best name" );

	made.ui.keys.enter = true;
	shell_frame_at ( made, &field, false );
	report.expect ( world::world_has ( bench.game, world::scenes_find ( bench.game, one ), bench.types.label ), "and Enter adds it from part of its name" );

}

void tests::handling_closes_and_opens_tabs ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	int32_t console = static_cast < int32_t > ( workshop::dock_view::CONSOLE );
	int32_t group = DOCK_NONE;
	int32_t index = 0;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	gui::node tab;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TAB, "Console" ), "the Console tab", tab ) )
		return;

	handling_press ( made, tab.x + tab.width * 0.5f, tab.y + tab.height * 0.5f, false, true );
	report.expect ( !workshop::dock_where ( made.layout, console, group, index ) && !shell_node ( made, gui::node_kind::TAB, "Console" ), "a middle click closes a tab" );

	gui::node more;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::BUTTON, "Open a view" ), "a button that opens views", more ) )
		return;

	handling_press ( made, more.x + more.width * 0.5f, more.y + more.height * 0.5f, false, false );
	report.expect ( made.tabbing.open && made.tabbing.listing, "the button after the tabs lists every view" );

	workshop::views_tabbing_open ( made, console );
	shell_frame_at ( made, nullptr, false );
	report.expect ( workshop::dock_where ( made.layout, console, group, index ) && shell_node ( made, gui::node_kind::TAB, "Console" ), "and picking one opens it again" );

	made.tabbing = workshop::tabbing_view ( );
	shell_frame_at ( made, nullptr, false );

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TAB, "Console" ), "the Console tab", tab ) )
		return;

	handling_press ( made, tab.x + tab.width * 0.5f, tab.y + tab.height * 0.5f, true, false );
	report.expect ( made.tabbing.open && shell_node ( made, gui::node_kind::MENU_ITEM, "Close other tabs" ), "a right click on a tab has a menu that closes it or the others" );

}

void tests::handling_finds_declarations ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-declaring", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	build_write ( root, "game.h", "#pragma once\n\nstruct player {\n\n\tfloat speed = 1.0f;\n\n};\n\nvoid jump ( player& who );" );
	build_write ( root, "game.cpp", "#include \"game.h\"\n\nvoid jump ( player& who ) {\n\n\tfloat height = who.speed;\n\n\twho.speed = height;\n\n}\n\nvoid play ( player& who ) {\n\n\tjump ( who );\n\n}" );

	stock::text header = stock::path_join ( root, "game.h" );
	stock::text source = stock::path_join ( root, "game.cpp" );
	stock::list < stock::text > files;
	stock::list < workshop::declared_place > places;

	files.push ( header );
	files.push ( source );
	workshop::declaring_find ( files, nullptr, stock::text ( "jump" ), places );

	int32_t defined = workshop::declaring_best ( places, workshop::declared_kind::DEFINITION, source, 13 );
	int32_t declared = workshop::declaring_best ( places, workshop::declared_kind::DECLARATION, source, 13 );

	report.expect ( defined >= 0 && places [ defined ].file == source && places [ defined ].line == 3, "a call leads to the function's body" );
	report.expect ( declared >= 0 && places [ declared ].file == header && places [ declared ].line == 9, "and to where the header declares it" );

	places.clear ( );
	workshop::declaring_find ( files, nullptr, stock::text ( "player" ), places );
	defined = workshop::declaring_best ( places, workshop::declared_kind::DEFINITION, source, 11 );
	report.expect ( defined >= 0 && places [ defined ].file == header && places [ defined ].line == 3, "a type leads to its struct" );

	places.clear ( );
	workshop::declaring_find ( files, nullptr, stock::text ( "speed" ), places );
	defined = workshop::declaring_best ( places, workshop::declared_kind::DEFINITION, source, 5 );
	report.expect ( defined >= 0 && places [ defined ].file == header && places [ defined ].line == 5, "a field to its line in the struct" );

	workshop::text_document doc;
	workshop::text_spot spot;
	const char* words = "void first ( ) { }\n\nvoid second ( int32_t many ) {\n\n\tint32_t sum = 0;\n\n\tauto add = [ & ] ( int32_t one ) {\n\n\t\tif ( one ) {\n\n\t\t\tsum += many;\n\t\t\tfirst ( );\n\n\t\t}\n\n\t};\n\n}";

	workshop::writing_set ( doc, words, stock::length ( words ) );
	report.expect ( workshop::declaring_local ( doc.lines, workshop::text_spot { 10, 4 }, stock::text ( "sum" ), spot ) && spot.line == 4, "a local is found from inside a lambda and a block" );
	report.expect ( workshop::declaring_local ( doc.lines, workshop::text_spot { 10, 11 }, stock::text ( "many" ), spot ) && spot.line == 2, "and so is a parameter" );
	report.expect ( !workshop::declaring_local ( doc.lines, workshop::text_spot { 11, 4 }, stock::text ( "first" ), spot ), "but another function in the file is no local" );

	places.clear ( );
	workshop::declaring_find ( files, nullptr, stock::text ( "nothing" ), places );
	report.same ( workshop::declaring_best ( places, workshop::declared_kind::DEFINITION, source, 1 ), -1, "and a name nobody wrote leads nowhere" );
	os::folder_remove_tree ( root );

}

void tests::handling_goes_to_code ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-going", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, "module" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	build_write ( stock::path_join ( root, "module" ), "game.h", "#pragma once\n\nvoid jump ( float high );" );
	build_write ( stock::path_join ( root, "module" ), "game.cpp", "#include \"game.h\"\n\nvoid jump ( float high ) {\n\n\tfloat twice = high * 2.0f;\n\n}\n\nvoid play ( ) {\n\n\tjump ( 1.0f );\n\n}" );
	game.file = stock::path_join ( root, "project/game.lathe" );
	game.folder = stock::path_join ( root, "project" );
	game.name = stock::text ( "Game" );
	game.module = stock::text ( "../module" );
	shell_bench_start ( bench );
	bench.at.game = &game;
	shell_bench_open ( bench );
	workshop::views_code_open ( made, stock::path_normalize ( stock::path_join ( root, "module/game.cpp" ) ), 11 );

	if ( !report.expect ( made.code.docs.count ( ) == 1, "the source is open" ) )
		return;

	made.code.docs [ 0 ].caret = workshop::text_spot { 10, 3 };
	made.code.docs [ 0 ].anchor = made.code.docs [ 0 ].caret;
	workshop::views_coding_run ( made, workshop::coding_act::DEFINITION );
	report.expect ( made.code.active == 0 && made.code.docs [ 0 ].caret.line == 2, "Go to Definition moves to the body in the same file" );

	workshop::views_coding_run ( made, workshop::coding_act::BACK );
	report.expect ( made.code.docs [ 0 ].caret.line == 10 && made.code.docs [ 0 ].caret.column == 3, "Go back returns to where it was asked" );

	workshop::views_coding_run ( made, workshop::coding_act::DECLARATION );
	report.expect ( made.code.docs.count ( ) == 2 && made.code.docs [ made.code.active ].name == "game.h" && made.code.docs [ made.code.active ].caret.line == 2, "Go to Declaration opens the header" );

	workshop::views_coding_run ( made, workshop::coding_act::PAIR );
	report.expect ( made.code.docs [ made.code.active ].name == "game.cpp", "and the header switches to its source" );

	workshop::text_document& doc = made.code.docs [ made.code.active ];

	doc.caret = workshop::text_spot { 4, 17 };
	doc.anchor = doc.caret;
	workshop::views_coding_run ( made, workshop::coding_act::DEFINITION );
	report.same ( made.code.docs [ made.code.active ].caret.line, 2, "a parameter leads to the function that takes it" );

	bench.at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::handling_opens_the_code_menu ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::text_document doc;
	const char* words = "void play ( ) {\n\n\tint32_t lives = 3;\n\n}";

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	workshop::writing_set ( doc, words, stock::length ( words ) );
	doc.name = stock::text ( "game.cpp" );
	made.code.docs.push ( doc );
	made.code.active = 0;
	workshop::shell_show ( made, workshop::dock_view::CODE );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = nullptr;

	for ( const gui::node& one : made.ui.nodes )
		if ( one.id == made.code.editor )
			found = &one;

	if ( !report.expect ( found != nullptr, "the code is shown" ) )
		return;

	gui::node page = *found;

	handling_press ( made, page.x + page.width * 0.5f, page.y + 60.0f, true, false );
	report.expect ( made.code.menu.open && shell_node ( made, gui::node_kind::MENU_ITEM, "Go to Definition" ) && shell_node ( made, gui::node_kind::MENU_ITEM, "Find All References" ), "a right click in the code opens its menu" );

	shell_click ( made, gui::node_kind::MENU_ITEM, "Select all" );
	report.expect ( !made.code.menu.open && workshop::writing_selected ( made.code.docs [ 0 ] ), "picking a row runs it and closes the menu" );

	handling_press ( made, page.x + page.width * 0.5f, page.y + 60.0f, true, false );
	made.ui.keys.escape = true;
	shell_frame_at ( made, nullptr, false );
	report.expect ( !made.code.menu.open, "and Escape closes it" );

}

void tests::handling_changes_code_colors ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text root;
	float color [ 4 ] = { };
	float own [ 4 ] = { };

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "code_color kind=comment color=#FF0000 theme=dark" ).fine, "a kind of word can be given a color" );
	made.dark = true;
	workshop::views_coding_color ( made, workshop::code_tone::COMMENT, color );
	report.expect ( color [ 0 ] == 1.0f && color [ 1 ] == 0.0f && color [ 2 ] == 0.0f, "the editor draws it so" );

	made.dark = false;
	workshop::views_coding_color ( made, workshop::code_tone::COMMENT, color );
	workshop::coloring_color ( 0, workshop::code_tone::COMMENT, false, own );
	report.expect ( color [ 0 ] == own [ 0 ] && color [ 1 ] == own [ 1 ] && color [ 2 ] == own [ 2 ], "and the other theme keeps its own" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "code_color kind=comment color=reddish" ).fine, "words that are no color are refused" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "code_colors_use set=harbor" ).fine && made.code_paint.scheme == 1 && made.code_paint.colors [ 0 ] [ static_cast < int32_t > ( workshop::code_tone::COMMENT ) ] == 0, "another set of colors can be picked, which drops the changed ones" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "code_text_size size=18" ).fine && made.code_paint.text == 18.0f, "the text can be larger" );

	float advance = 0.0f;
	float line = 0.0f;

	workshop::views_code_metrics ( made, advance, line );
	report.expect ( line > static_cast < float > ( CODE_LINE ), "and its lines grow with it" );

	if ( report.expect ( os::folder_temp_make ( "lathe-inking", root ) == os::file_error::NONE, "a temporary folder is made" ) ) {

		stock::text file = stock::path_join ( root, PREFERRING_FILE );
		program::preference_values kept = program::preferring_of ( made );
		program::preference_values read;

		program::preferring_keep ( file, kept );
		program::preferring_read ( file, read );
		report.expect ( read.code_paint == made.code_paint, "both are kept with the other settings" );
		os::folder_remove_tree ( root );

	}

	workshop::actions_command ( bench.registry, bench.at, "code_colors_reset" );
	report.expect ( made.code_paint == workshop::code_look ( ), "and one action brings everything back" );

}

void tests::handling_changes_editor_colors ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text root;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	made.theme_mode = ARRANGING_THEME_DARK;
	shell_frame_at ( made, nullptr, false );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "editor_color part=accent color=#FF8000 theme=dark" ).fine, "a part of the window can be given a color" );
	shell_frame_at ( made, nullptr, false );

	const float* accent = gui::style_color ( made.look, gui::tone::ACCENT );
	const float* soft = gui::style_color ( made.look, gui::tone::ACCENT_SOFT );
	const gui::theme own = gui::style_dark ( );

	report.expect ( accent [ 0 ] == 1.0f && accent [ 2 ] == 0.0f, "the next frame is drawn with it" );
	report.expect ( soft [ 0 ] == accent [ 0 ] && soft [ 2 ] == accent [ 2 ] && soft [ 3 ] == gui::style_color ( own, gui::tone::ACCENT_SOFT ) [ 3 ], "and what is selected takes a softer shade of it" );
	made.theme_mode = ARRANGING_THEME_LIGHT;
	shell_frame_at ( made, nullptr, false );
	report.expect ( gui::style_color ( made.look, gui::tone::ACCENT ) [ 0 ] == gui::style_color ( gui::style_light ( ), gui::tone::ACCENT ) [ 0 ], "the light theme keeps its own" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "editor_color part=accent color=orange" ).fine, "words that are no color are refused" );

	if ( report.expect ( os::folder_temp_make ( "lathe-livery", root ) == os::file_error::NONE, "a temporary folder is made" ) ) {

		stock::text file = stock::path_join ( root, PREFERRING_FILE );
		program::preference_values read;

		program::preferring_keep ( file, program::preferring_of ( made ) );
		program::preferring_read ( file, read );
		report.expect ( read.editor_paint == made.editor_paint, "the colors are kept with the other settings" );
		os::folder_remove_tree ( root );

	}

	workshop::actions_command ( bench.registry, bench.at, "editor_colors_reset" );
	made.theme_mode = ARRANGING_THEME_DARK;
	shell_frame_at ( made, nullptr, false );
	report.expect ( gui::style_color ( made.look, gui::tone::ACCENT ) [ 0 ] == gui::style_color ( own, gui::tone::ACCENT ) [ 0 ], "and one action brings Lathe's own back" );

}

void tests::handling_tests ( suite& into ) {

	into.add ( "handling_makes_and_moves_files", handling_makes_and_moves_files );
	into.add ( "handling_drags_flat_things", handling_drags_flat_things );
	into.add ( "handling_lists_components", handling_lists_components );
	into.add ( "handling_closes_and_opens_tabs", handling_closes_and_opens_tabs );
	into.add ( "handling_finds_declarations", handling_finds_declarations );
	into.add ( "handling_goes_to_code", handling_goes_to_code );
	into.add ( "handling_opens_the_code_menu", handling_opens_the_code_menu );
	into.add ( "handling_changes_code_colors", handling_changes_code_colors );
	into.add ( "handling_changes_editor_colors", handling_changes_editor_colors );

}