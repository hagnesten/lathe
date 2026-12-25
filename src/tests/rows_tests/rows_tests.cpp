#include "tests/rows_tests/rows_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "workshop/revising/revising.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"
#include "workshop/views/curve/curve.h"

void tests::rows_change_with_undo ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text why;
	stock::text words;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;

	const char* steps [ ] [ 3 ] = {
		{ "table_create path=data/weapons.json columns=name,damage", "made data/weapons.json", "name\tdamage\nfirst\t\n" },
		{ "table_set path=data/weapons.json key=first column=damage value=2.5", "set damage of first to 2.5", "name\tdamage\nfirst\t2.5\n" },
		{ "table_set path=data/weapons.json key=first column=name value=sword", "set name of first to sword", "name\tdamage\nsword\t2.5\n" },
		{ "table_row_add path=data/weapons.json key=bow", "added bow to weapons.json", "name\tdamage\nsword\t2.5\nbow\t\n" },
		{ "table_row_add path=data/weapons.json key=axe after=sword like=sword", "added axe to weapons.json", "name\tdamage\nsword\t2.5\naxe\t2.5\nbow\t\n" },
		{ "table_column_add path=data/weapons.json column=offset.x", "added the column offset.x to weapons.json", "name\tdamage\toffset.x\nsword\t2.5\t\naxe\t2.5\t\nbow\t\t\n" },
		{ "table_set path=data/weapons.json key=axe column=offset.x value=3", "set offset.x of axe to 3", "name\tdamage\toffset.x\nsword\t2.5\t\naxe\t2.5\t3\nbow\t\t\n" },
		{ "table_column_remove path=data/weapons.json column=damage", "removed the column damage from weapons.json", "name\toffset.x\nsword\t\naxe\t3\nbow\t\n" },
		{ "table_row_remove path=data/weapons.json key=sword", "removed sword from weapons.json", "name\toffset.x\naxe\t3\nbow\t\n" }
	};

	for ( const auto& step : steps ) {

		workshop::action_result done = workshop::actions_command ( registry, at, step [ 0 ] );
		workshop::action_result read = workshop::actions_command ( registry, at, "table_read path=data/weapons.json" );

		report.expect ( done.fine && done.message == step [ 1 ], done.message.get ( ) );
		report.expect ( read.fine && read.value == step [ 2 ], read.fine ? read.value.get ( ) : read.message.get ( ) );

	}

	stock::text path = stock::path_join ( bench.game, "data/weapons.json" );

	workshop::revising_load ( path, words );
	report.expect ( words.find ( "\"x\": 3" ) > 0, "a number stays a number in JSON" );

	for ( int32_t i = 0; i < 7; i++ )
		workshop::journal_undo ( scene.doc );

	workshop::action_result read = workshop::actions_command ( registry, at, "table_read path=data/weapons.json" );

	report.expect ( read.value == steps [ 1 ] [ 2 ], read.value.get ( ) );

	for ( int32_t i = 0; i < 2; i++ )
		workshop::journal_undo ( scene.doc );

	report.expect ( !os::file_exists ( path ), "undo goes back to before the file was made" );
	report.expect ( workshop::journal_redo ( scene.doc ) && os::file_exists ( path ), "and redo makes it again" );

}

void tests::rows_say_what_is_wrong ( check& report ) {

	needs_bench bench;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text why;
	stock::text words;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	workshop::actions_builtin ( registry );
	at.game = &opened;
	build_write ( bench.game, "a.csv", "name,damage\nsword,1\nbow,2\n" );
	build_write ( bench.game, "noted.json", "[ { \"name\": \"a\" } ] // mine\n" );
	build_write ( bench.game, "empty.json", "[]" );

	const char* wrong [ ] [ 2 ] = {
		{ "table_read path=none.csv", "none.csv, it cannot be read" },
		{ "table_read path=../a.csv", "../a.csv is outside the game's folder" },
		{ "table_read path=module/rules.cpp", "rules.cpp is no table; a table is a .csv, .tsv, .json or .xml file" },
		{ "table_create path=a.csv", "a.csv is there already" },
		{ "table_create path=b.csv columns=a,,b", "a column cannot be named \"\"" },
		{ "table_create path=b.xml columns=a,1b", "a column cannot be named \"1b\"" },
		{ "table_set path=a.csv key=axe column=damage value=1", "a.csv has no row axe" },
		{ "table_set path=a.csv key=bow column=speed value=1", "a.csv has no column speed" },
		{ "table_set path=a.csv key=bow column=name value=sword", "line 3 has the same name as line 2: sword" },
		{ "table_set path=a.csv key=bow column=name", "line 3 has no name, the first column, which names the row" },
		{ "table_row_add path=a.csv key=bow", "line 4 has the same name as line 3: bow" },
		{ "table_row_add path=a.csv key=axe after=club", "a.csv has no row club" },
		{ "table_row_remove path=a.csv key=axe", "a.csv has no row axe" },
		{ "table_column_add path=a.csv column=damage", "two columns are named damage" },
		{ "table_column_add path=empty.json column=damage", "a .json or .xml table keeps its columns in its rows; add a row first" },
		{ "table_column_remove path=a.csv column=name", "the first column names the rows, so it stays" },
		{ "table_set path=noted.json key=a column=name value=b", "noted.json, the file has comments, which would be lost; edit it as text" }
	};

	for ( const auto& one : wrong ) {

		workshop::action_result done = workshop::actions_command ( registry, at, one [ 0 ] );

		report.expect ( !done.fine && done.message == one [ 1 ], done.message.get ( ) );

	}

	workshop::revising_load ( stock::path_join ( bench.game, "a.csv" ), words );
	report.expect ( words == "name,damage\nsword,1\nbow,2\n", "and nothing is written" );

}

void tests::rows_view_shows_and_changes_a_table ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	os::folder_create ( stock::path_join ( bench.game, "data" ) );
	build_write ( bench.game, "data/weapons.csv", "name,damage,rare,a very long name for a column of a table\nsword,12.5,true,x\nlong bow,7,false,y\n" );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	report.expect ( workshop::views_content_open_line ( stock::text ( "data/weapons.csv" ) ) == "table_open path=\"data/weapons.csv\"", "a double click opens a table" );
	workshop::shell_act ( made, "table_open path=data/weapons.csv" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "damage" ) && shell_field ( made, "sword" ) && shell_field ( made, "12.5" ), "the Table view shows the file" );

	int32_t flaws = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( flaws, 0, said.get ( ) );
	workshop::shell_act ( made, "table_set path=data/weapons.csv key=sword column=damage value=13" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "13" ) && !shell_field ( made, "12.5" ), "and what changes in it" );
	build_write ( bench.game, "data/weapons.csv", "name,damage\nsword,1\nsword,2\n" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "weapons.csv, line 3 has the same name as line 2: sword" ), "or what is wrong with it" );

}

const gui::node* tests::rows_curve_node ( const workshop::shell& made, bool small, int32_t skip ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_curve_draw && static_cast < const workshop::curve_seen* > ( one.given )->small == small && skip-- == 0 )
			return &one;

	return nullptr;

}

void tests::rows_view_draws_and_bends_curves ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	world::type_record record;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text words;
	stock::text why;
	fonts::face font;
	int32_t type = TYPES_NONE;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	record.name = stock::text ( "test::recoil" );
	record.size = static_cast < int32_t > ( sizeof ( world::curve ) );
	record.align = 4;
	record.role = world::type_role::ROW;
	record.roster = stock::text ( "data/recoil.csv" );
	record.fields.push ( world::field_make ( "climb", world::field_kind::RECORD, 0, 1, scene.doc.in->types.curve ) );

	if ( !report.expect ( world::types_add ( scene.doc.in->types, record, type, why ), why.get ( ) ) )
		return;

	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	os::folder_create ( stock::path_join ( bench.game, "data" ) );
	build_write ( bench.game, "data/recoil.csv", "name,climb\nrifle,0:0 1:1\npistol,\n" );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::shell_act ( made, "table_open path=data/recoil.csv" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* cell = rows_curve_node ( made, true, 0 );

	if ( !report.expect ( cell && rows_curve_node ( made, true, 1 ) && !rows_curve_node ( made, false, 0 ), "every row draws its curve, and none is open" ) )
		return;

	float x = cell->x + cell->width * 0.5f;
	float y = cell->y + cell->height * 0.5f;

	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, false );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* graph = rows_curve_node ( made, false, 0 );

	if ( !report.expect ( graph && shell_field ( made, "0:0 1:1" ), "a click opens the curve, with its keys as words" ) )
		return;

	int32_t flaws = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( flaws, 0, said.get ( ) );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	graph = rows_curve_node ( made, false, 0 );

	float middle = graph->x + graph->width * 0.5f;
	float top = graph->y + CURVE_INSET;

	shell_frame_point ( made, middle, top, false );
	shell_frame_point ( made, middle, top, true );
	shell_frame_point ( made, middle, top, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	workshop::revising_load ( stock::path_join ( bench.game, "data/recoil.csv" ), words );
	report.expect ( words == "name,climb\nrifle,0:0 0.5:1 1:1\npistol,\n", words.get ( ) );
	report.same ( made.bending.selected, 1, "the new key goes between the others and stays picked" );

	for ( int32_t i = 0; i < 2; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	graph = rows_curve_node ( made, false, 0 );

	float left = graph->x + CURVE_INSET;
	float bottom = graph->y + graph->height - CURVE_INSET;

	report.close ( graph->y + CURVE_INSET, top, 0.01f, "the graph stays where it is when the numbers of a key come up" );

	shell_frame_point ( made, left, bottom, false );
	shell_frame_point ( made, left, bottom, true );
	shell_frame_point ( made, left, top, true );
	workshop::revising_load ( stock::path_join ( bench.game, "data/recoil.csv" ), words );
	report.expect ( words == "name,climb\nrifle,0:0 0.5:1 1:1\npistol,\n", "a drag writes nothing before it ends" );
	shell_frame_point ( made, left, top, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	workshop::revising_load ( stock::path_join ( bench.game, "data/recoil.csv" ), words );
	report.expect ( words == "name,climb\nrifle,0:1 0.5:1 1:1\npistol,\n", words.get ( ) );
	workshop::journal_undo ( scene.doc );
	workshop::journal_undo ( scene.doc );
	workshop::revising_load ( stock::path_join ( bench.game, "data/recoil.csv" ), words );
	report.expect ( words == "name,climb\nrifle,0:0 1:1\npistol,\n", "two undos take back the drag and the new key" );

}

void tests::rows_view_keeps_long_tables_quick ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer lines;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	lines.add ( "name,value\n" );

	for ( int32_t i = 0; i < 20000; i++ )
		lines.add ( "row " ).number ( i ).letter ( ',' ).number ( i * 7 ).letter ( '\n' );

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	build_write ( bench.game, "long.csv", lines.get ( ) );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	workshop::shell_act ( made, "table_open path=long.csv" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t parts = made.ui.nodes.count ( );

	report.expect ( shell_field ( made, "row 0" ) && parts < 3000, stock::writer ( ).add ( "20,000 rows take " ).number ( parts ).add ( " parts of the window, since only the ones in sight are made" ).get ( ) );
	made.table_file.find = stock::text ( "row 19999" );

	for ( int32_t i = 0; i < 2; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( shell_field ( made, "row 19999" ) && !shell_field ( made, "row 0" ), "and a search finds the last" );

}

void tests::rows_tests ( suite& into ) {

	into.add ( "rows_change_with_undo", rows_change_with_undo );
	into.add ( "rows_say_what_is_wrong", rows_say_what_is_wrong );
	into.add ( "rows_view_shows_and_changes_a_table", rows_view_shows_and_changes_a_table );
	into.add ( "rows_view_draws_and_bends_curves", rows_view_draws_and_bends_curves );
	into.add ( "rows_view_keeps_long_tables_quick", rows_view_keeps_long_tables_quick );

}