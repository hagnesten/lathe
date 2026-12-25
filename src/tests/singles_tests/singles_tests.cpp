#include "tests/singles_tests/singles_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/enrolling_tests/enrolling_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "program/editing/editing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"
#include "workshop/revising/revising.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"
#include "workshop/views/filing/filing.h"

bool tests::singles_make ( singles_bench& bench, check& report ) {

	stock::text why;

	if ( !needs_make ( bench.files, report ) || !report.expect ( workshop::project_open ( bench.files.project_file, bench.opened, why ), why.get ( ) ) )
		return false;

	journal_bench_start ( bench.scene );

	if ( !report.expect ( enrolling_add ( *bench.scene.doc.in, why ), why.get ( ) ) )
		return false;

	world::type_registry& types = bench.scene.doc.in->types;

	types.types [ world::types_find ( types, "test::weapon" ) ].roster = stock::text ( "data/weapons/" );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.scene.doc;
	bench.at.game = &bench.opened;
	fonts::pixel_font_open ( bench.bytes, bench.font );

	return report.expect ( os::folder_ready ( stock::path_join ( bench.files.game, "data/weapons" ) ), "the folder of objects is made" );

}

stock::text tests::singles_words ( const singles_bench& bench, const char* relative ) {

	stock::text words;

	workshop::revising_load ( stock::path_join ( bench.files.game, relative ), words );

	return words;

}

void tests::objects_keep_only_what_differs ( check& report ) {

	singles_bench bench;

	if ( !singles_make ( bench, report ) )
		return;

	const char* steps [ ] [ 2 ] = {
		{ "object_create type=weapon name=sword", "{}\n" },
		{ "object_set path=data/weapons/sword.json field=damage values=12.5", "{\n  \"damage\": 12.5\n}\n" },
		{ "object_set path=data/weapons/sword.json field=rare values=true", "{\n  \"damage\": 12.5,\n  \"rare\": true\n}\n" },
		{ "object_set path=data/weapons/sword.json field=element values=ICE", "{\n  \"damage\": 12.5,\n  \"rare\": true,\n  \"element\": \"ICE\"\n}\n" },
		{ "object_reset path=data/weapons/sword.json field=damage", "{\n  \"rare\": true,\n  \"element\": \"ICE\"\n}\n" },
		{ "object_set path=data/weapons/sword.json field=title values=\"The long blade\"", "{\n  \"rare\": true,\n  \"element\": \"ICE\",\n  \"title\": \"The long blade\"\n}\n" }
	};

	for ( const auto& one : steps ) {

		workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, one [ 0 ] );
		stock::text words = singles_words ( bench, "data/weapons/sword.json" );

		report.expect ( said.fine && words == one [ 1 ], stock::writer ( ).add ( one [ 0 ] ).add ( ": " ).add ( said.message ).letter ( '\n' ).add ( words ).take ( ).get ( ) );

	}

	report.expect ( workshop::actions_command ( bench.registry, bench.at, "object_create type=weapon name=bows/long like=sword" ).fine && singles_words ( bench, "data/weapons/bows/long.json" ) == steps [ 5 ] [ 1 ], "a copy starts with the values of the object it copies" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "object_create type=weapon" ).fine && workshop::actions_command ( bench.registry, bench.at, "object_create type=weapon" ).fine, "an object without a name takes a free one" );
	report.expect ( os::file_exists ( stock::path_join ( bench.files.game, "data/weapons/new.json" ) ) && os::file_exists ( stock::path_join ( bench.files.game, "data/weapons/new 2.json" ) ), "and the next one the name after it" );

}

void tests::objects_refuse_what_does_not_fit ( check& report ) {

	singles_bench bench;

	if ( !singles_make ( bench, report ) )
		return;

	const char* noted = "{\n\t// heavy\n\t\"damage\": 3\n}\n";
	const char* plain = "{\n  \"damage\": 3\n}\n";

	build_write ( bench.files.game, "data/weapons/noted.json", noted );
	build_write ( bench.files.game, "data/weapons/sword.json", plain );

	const char* bad [ ] = {
		"object_create type=shield name=round",
		"object_create type=weapon name=sword",
		"object_create type=weapon name=../out",
		"object_set path=data/weapons/sword.json field=damage values=much",
		"object_set path=data/weapons/sword.json field=level values=128",
		"object_set path=data/weapons/sword.json field=element values=earth",
		"object_set path=data/weapons/sword.json field=nothing values=1",
		"object_set path=data/weapons/noted.json field=damage values=4",
		"object_set path=data/other.json field=damage values=4",
		"object_reset path=data/weapons/sword.json field=rare"
	};

	for ( const char* line : bad ) {

		workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, line );

		report.expect ( !said.fine && !said.message.empty ( ), line );

	}

	report.expect ( singles_words ( bench, "data/weapons/sword.json" ) == plain && singles_words ( bench, "data/weapons/noted.json" ) == noted, "and no file changes" );

}

void tests::objects_are_edited_in_the_inspector ( check& report ) {

	singles_bench bench;
	workshop::shell made;
	stock::writer said;
	gui::node field;

	if ( !singles_make ( bench, report ) )
		return;

	build_write ( bench.files.game, "data/weapons/sword.json", "{\n  \"title\": \"Edge\"\n}\n" );
	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	report.expect ( workshop::shell_act ( made, "object_show path=data/weapons/sword.json" ).fine, "the action shows an object" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "sword" ) && shell_node ( made, gui::node_kind::TEXT, "Damage" ) && shell_node ( made, gui::node_kind::TEXT, "Element" ), "the inspector lists the struct's fields" );

	int32_t flaws = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( flaws, 0, said.get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !shell_take ( report, shell_field ( made, "Edge" ), "the title's field", field ) )
		return;

	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, true );
	shell_frame_at ( made, &field, false );
	made.ui.keys.end = true;
	shell_frame_at ( made, &field, false );
	made.ui.keys.typed = stock::text ( " of dawn" );
	shell_frame_at ( made, &field, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &field, false );
	report.expect ( singles_words ( bench, "data/weapons/sword.json" ) == "{\n  \"title\": \"Edge of dawn\"\n}\n", singles_words ( bench, "data/weapons/sword.json" ).get ( ) );
	workshop::shell_act ( made, "edit_undo" );
	report.expect ( singles_words ( bench, "data/weapons/sword.json" ) == "{\n  \"title\": \"Edge\"\n}\n", "one undo takes the edit back" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Changed from the code's value; reset" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( singles_words ( bench, "data/weapons/sword.json" ) == "{}\n" && shell_field ( made, "no title" ), "the arrow gives the field back to the code" );
	build_write ( bench.files.game, "data/weapons/sword.json", "{ \"damage\": \"much\" }" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.single.problem.find ( "takes a number" ) >= 0, made.single.problem.get ( ) );

}

void tests::objects_are_made_and_opened_in_content ( check& report ) {

	singles_bench bench;
	workshop::shell made;

	if ( !singles_make ( bench, report ) )
		return;

	stock::text folder = stock::path_join ( bench.files.game, "data/weapons" );

	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	workshop::shell_act ( made, workshop::action_line ( "content_show" ).text ( "folder", folder ) );
	workshop::views_filing_ask ( made, folder, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::MENU_ITEM, "New data object" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( singles_words ( bench, "data/weapons/new.json" ) == "{}\n", "the menu makes an object in the folder" );
	report.expect ( made.single.relative == "data/weapons/new.json" && shell_node ( made, gui::node_kind::TEXT, "Damage" ), "and the inspector shows it" );
	build_write ( bench.files.game, "data/weapons/sword.json", "{ }" );
	report.expect ( content_open_tile ( made, "sword" ), "the Content view lists the objects" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.single.relative == "data/weapons/sword.json", "a double click opens one" );
	report.expect ( workshop::views_content_opener ( made, stock::path_join ( bench.files.game, "art/hero.json" ) ).starts ( "entity_create_sheet" ), "and a sprite sheet is still a sprite sheet" );

}

void tests::objects_are_picked_in_a_field ( check& report ) {

	singles_bench bench;
	workshop::shell made;
	world::type_record record;
	stock::text why;
	int32_t type = TYPES_NONE;

	if ( !singles_make ( bench, report ) )
		return;

	record.name = stock::text ( "test::guard" );
	record.size = 8;
	record.align = 8;
	record.fields.push ( world::field_make ( "weapon", world::field_kind::ASSET, 0 ) );
	record.fields [ 0 ].object = stock::text ( "test::weapon" );

	if ( !report.expect ( world::types_add ( bench.scene.doc.in->types, record, type, why ), why.get ( ) ) )
		return;

	build_write ( bench.files.game, "data/weapons/sword.json", "{ }" );
	build_write ( bench.files.game, "data/weapons/bows/long.json", "{ }" );
	build_write ( bench.files.game, "data/other.json", "{ }" );

	uint64_t guard = workshop::journal_create ( bench.scene.doc );

	if ( !report.expect ( workshop::journal_add ( bench.scene.doc, guard, "test::guard" ), "the guard gets its component" ) )
		return;

	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	assets_settle ( made );
	made.selected = guard;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Pick" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::list < workshop::find_hit > hits;
	stock::list < stock::text > files;

	workshop::finding_files ( bench.files.game, files );
	workshop::finding_search_for ( bench.scene.doc.in, 0, files, made.finder.target, "", hits );
	report.expect ( hits.count ( ) == 3 && made.finder.target.active, stock::writer ( ).add ( "the finder lists none and the struct's two objects, not " ).number ( hits.count ( ) ).take ( ).get ( ) );

	for ( const workshop::find_hit& one : hits )
		if ( one.words == "long" )
			workshop::shell_reference_pick ( made, one );

	report.expect ( journal_text ( bench.scene ).find ( "test::guard.weapon \"data/weapons/bows/long.json\"" ) >= 0, journal_text ( bench.scene ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Open object" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.single.relative == "data/weapons/bows/long.json", "the button beside it opens the object in the inspector" );

}

void tests::objects_in_fields_name_a_folder_struct ( check& report ) {

	const char* wanted = "lathe::object names a struct whose lathe::row is a folder";

	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::object ( nobody )]] lathe::asset x; };", "", wanted ), "a struct nobody wrote is refused" );
	report.expect ( generator_refuses ( "struct [[lathe::row ( \"data/b.csv\" )]] b { int32_t x = 0; }; struct [[lathe::component]] a { [[lathe::object ( b )]] lathe::asset x; };", "", wanted ), "and one whose rows are in a table" );
	report.expect ( generator_refuses ( "struct [[lathe::row ( \"data/b/\" )]] b { int32_t x = 0; }; struct [[lathe::component]] a { [[lathe::object ( b )]] float x; };", "", wanted ), "and a field that holds no file" );

}

float tests::singles_damage ( const world::world& in, const char* path ) {

	int32_t type = world::types_find ( in.types, "test::weapon" );
	const world::roster* found = world::rosters_at ( in, type );
	int32_t row = found ? world::rosters_held ( *found, stock::text ( path ) ) : -1;
	float damage = -1.0f;

	if ( row >= 0 )
		stock::bytes_copy ( &damage, found->first + static_cast < int64_t > ( row ) * found->size + in.types.types [ type ].fields [ 1 ].offset, 4 );

	return damage;

}

void tests::objects_change_while_the_game_plays ( check& report ) {

	singles_bench bench;
	program::doing_state state;
	workshop::shell made;
	stock::list < os::watch_event > changes;
	os::watch_event gone;

	if ( !singles_make ( bench, report ) )
		return;

	stock::text sword ( "data/weapons/sword.json" );
	stock::text axe ( "data/weapons/axe.json" );

	build_write ( bench.files.game, sword.get ( ), "{ \"damage\": 7 }" );
	state.game = bench.scene.doc.in;
	state.opened = bench.opened;
	report.expect ( program::doing_tables ( state, stock::text ( ) ), "the objects are read when the project opens" );
	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	workshop::shell_play ( made, true );

	if ( !report.expect ( made.play.playing && made.play.in, made.status.get ( ) ) )
		return;

	stock::text why;

	if ( !report.expect ( enrolling_add ( *made.play.in, why ), why.get ( ) ) )
		return;

	made.play.in->types.types [ world::types_find ( made.play.in->types, "test::weapon" ) ].roster = stock::text ( "data/weapons/" );
	world::assets_share ( *state.game, *made.play.in );
	report.expect ( singles_damage ( *made.play.in, sword.get ( ) ) == 7.0f, "the game starts with them" );
	build_write ( bench.files.game, sword.get ( ), "{ \"damage\": 9 }" );
	report.expect ( program::editing_tables ( state, made, sword ) && singles_damage ( *made.play.in, sword.get ( ) ) == 9.0f, "a changed object reaches the running game" );
	build_write ( bench.files.game, sword.get ( ), "{ \"damage\": " );
	report.expect ( !program::editing_tables ( state, made, sword ) && made.status_wrong && singles_damage ( *made.play.in, sword.get ( ) ) == 9.0f, "a broken one is said and the values from before stay" );
	build_write ( bench.files.game, sword.get ( ), "{ \"damage\": 9 }" );
	build_write ( bench.files.game, axe.get ( ), "{ }" );
	report.expect ( program::editing_tables ( state, made, axe ) && singles_damage ( *made.play.in, axe.get ( ) ) == 5.0f, "a new one joins the game" );
	report.expect ( os::file_remove ( stock::path_join ( bench.files.game, sword ) ) == os::file_error::NONE, "one is deleted" );
	gone.change = os::watch_change::REMOVED;
	gone.path = sword;
	changes.push ( gone );
	program::editing_tables_gone ( state, made, changes );
	report.expect ( singles_damage ( *made.play.in, sword.get ( ) ) == -1.0f && singles_damage ( *made.play.in, axe.get ( ) ) == 5.0f, "a deleted one leaves it and the others stay" );
	workshop::shell_play ( made, false );

}

void tests::singles_tests ( suite& into ) {

	into.add ( "objects_keep_only_what_differs", objects_keep_only_what_differs );
	into.add ( "objects_refuse_what_does_not_fit", objects_refuse_what_does_not_fit );
	into.add ( "objects_are_edited_in_the_inspector", objects_are_edited_in_the_inspector );
	into.add ( "objects_are_made_and_opened_in_content", objects_are_made_and_opened_in_content );
	into.add ( "objects_are_picked_in_a_field", objects_are_picked_in_a_field );
	into.add ( "objects_in_fields_name_a_folder_struct", objects_in_fields_name_a_folder_struct );
	into.add ( "objects_change_while_the_game_plays", objects_change_while_the_game_plays );

}