#include "tests/parcels_tests/parcels_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "content/links/links.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

bool tests::parcels_send ( const stock::text& root, const char* picked, const stock::text& to, check& report ) {

	content::asset_links links;
	stock::list < stock::text > files;
	stock::list < content::parcel_item > items;
	content::billet_report made;
	stock::text why;

	files.push ( stock::text ( picked ) );

	bool fine = content::links_scan ( links, root ) && content::parcels_gather ( links, files, items, why ) && content::parcels_write ( links.root, items, to, made, why );

	return report.expect ( fine, fine ? "the parcel is written" : why.get ( ) );

}

int32_t tests::parcels_left ( const stock::list < content::import_result >& done, content::import_left why ) {

	int32_t count = 0;

	for ( const content::import_result& one : done )
		count += one.left == why ? 1 : 0;

	return count;

}

stock::text tests::parcels_read ( const stock::text& folder, const char* name ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( folder, name ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::parcels_carry_what_a_file_needs ( check& report ) {

	needs_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	if ( !needs_make ( bench, report ) )
		return;

	site.root = stock::path_join ( bench.root, "other" );
	os::folder_create ( site.root );
	build_write ( bench.game, "models/box.body", "{\"borrow\":[\"models/crate.obj\"]}" );
	files.push ( stock::path_join ( bench.root, "box.parcel" ) );

	if ( !parcels_send ( bench.game, "models/box.gltf", files [ 0 ], report ) )
		return;

	const char* wanted [ ] = { "models/box.gltf", "models/box.bin", "models/my skin.png", "models/box.body", "models/crate.obj", "models/crate.mtl", "models/wood (1).png" };
	int32_t brought = content::importing_files ( files, site.root, done, nullptr, &site );

	report.same ( brought, static_cast < int64_t > ( sizeof ( wanted ) / sizeof ( wanted [ 0 ] ) ), "a model brings its buffers, pictures, body and the models that names, and no more" );

	for ( const char* one : wanted )
		report.expect ( parcels_read ( site.root, one ) == parcels_read ( bench.game, one ), one );

	brought = content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( brought == 0 && parcels_left ( done, content::import_left::SAME ) == done.count ( ), "a second import finds every file already there" );

	if ( parcels_send ( bench.game, "art", files [ 0 ], report ) )
		brought = content::importing_files ( files, site.root, done, nullptr, &site );

	report.expect ( brought == 3 && os::file_exists ( stock::path_join ( site.root, "art/level.tmx" ) ), "a folder goes whole" );
	os::folder_remove_tree ( bench.root );

}

void tests::parcels_carry_ids_and_settings ( check& report ) {

	needs_bench bench;
	content::import_site site;
	content::asset_database base;
	content::asset_scan scan;
	content::sidecar before;
	content::sidecar after;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	stock::text why;

	if ( !needs_make ( bench, report ) )
		return;

	site.root = stock::path_join ( bench.root, "other" );
	os::folder_create ( site.root );
	build_write ( bench.game, "art/import.defaults", "lathe defaults 1\npicture largest \"512\"\n" );
	report.expect ( content::database_scan ( base, bench.game, scan, why ), why.empty ( ) ? "the game's files get their ids" : why.get ( ) );
	content::sidecars_load ( stock::path_join ( bench.game, "art/hero.png" ), before, why );
	content::sidecars_set ( before, "edges", "yes" );
	content::sidecars_save ( stock::path_join ( bench.game, "art/hero.png" ), before, why );
	files.push ( stock::path_join ( bench.root, "hero.parcel" ) );

	if ( !parcels_send ( bench.game, "art/hero.png", files [ 0 ], report ) )
		return;

	content::importing_files ( files, site.root, done, nullptr, &site );

	bool there = content::sidecars_load ( stock::path_join ( site.root, "art/hero.png" ), after, why );

	report.expect ( there && after.id == before.id, "a file keeps its id in the other project" );
	report.expect ( stock::equal ( content::sidecars_setting ( after, "edges", "" ), "yes" ) && stock::equal ( content::sidecars_setting ( after, "largest", "" ), "512" ), "with its own settings and those its folder gave it" );
	report.expect ( content::database_scan ( base, site.root, scan, why ), why.empty ( ) ? "the other project is read" : why.get ( ) );
	os::folder_create ( stock::path_join ( site.root, "kept" ) );
	os::file_rename ( stock::path_join ( site.root, "art/hero.png" ), stock::path_join ( site.root, "kept/hero.png" ) );
	os::file_rename ( content::sidecars_path ( stock::path_join ( site.root, "art/hero.png" ) ), content::sidecars_path ( stock::path_join ( site.root, "kept/hero.png" ) ) );
	site.base = &base;
	content::importing_files ( files, site.root, done, nullptr, &site );
	there = content::sidecars_load ( stock::path_join ( site.root, "art/hero.png" ), after, why );
	report.expect ( there && !( after.id == before.id ), "brought again beside a moved copy, it gets an id of its own" );
	os::folder_remove_tree ( bench.root );

}

void tests::parcels_stop_keep_or_take ( check& report ) {

	needs_bench bench;
	content::import_site site;
	content::sidecar mine;
	content::sidecar now;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	stock::text why;

	if ( !needs_make ( bench, report ) )
		return;

	site.root = stock::path_join ( bench.root, "other" );
	os::folder_create ( site.root );
	os::folder_create ( stock::path_join ( site.root, "art" ) );
	build_write ( site.root, "art/hero.png", "mine" );
	content::ids_make ( mine.id );
	mine.kind = content::asset_kind::PICTURE;
	content::sidecars_save ( stock::path_join ( site.root, "art/hero.png" ), mine, why );
	files.push ( stock::path_join ( bench.root, "art.parcel" ) );

	if ( !parcels_send ( bench.game, "art", files [ 0 ], report ) )
		return;

	int32_t brought = content::importing_files ( files, site.root, done, nullptr, &site );

	report.expect ( brought == 0 && parcels_left ( done, content::import_left::CLASH ) == 1 && parcels_left ( done, content::import_left::WAITING ) == 2 && !os::file_exists ( stock::path_join ( site.root, "art/tiles.png" ) ), "a file that differs stops the import before anything is written" );
	site.clash = content::import_clash::KEEP;
	brought = content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( brought == 2 && parcels_read ( site.root, "art/hero.png" ) == "mine", "keep brings the others and leaves it alone" );
	site.clash = content::import_clash::TAKE;
	brought = content::importing_files ( files, site.root, done, nullptr, &site );
	content::sidecars_load ( stock::path_join ( site.root, "art/hero.png" ), now, why );
	report.expect ( brought == 1 && parcels_read ( site.root, "art/hero.png" ) == "bytes" && now.id == mine.id, "take brings it under the id the game knows" );
	report.expect ( parcels_read ( site.root, ".lathe/replaced/art/hero.png" ) == "mine", "and the game's own is kept aside" );
	os::folder_remove_tree ( bench.root );

}

void tests::parcels_leave_code_out ( check& report ) {

	needs_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	if ( !needs_make ( bench, report ) )
		return;

	site.root = stock::path_join ( bench.root, "other" );
	os::folder_create ( site.root );
	build_write ( bench.game, "module/build.bat", "echo\n" );
	files.push ( stock::path_join ( bench.root, "code.parcel" ) );

	if ( !parcels_send ( bench.game, "module", files [ 0 ], report ) )
		return;

	int32_t brought = content::importing_files ( files, site.root, done, nullptr, &site );

	report.expect ( brought == 0 && parcels_left ( done, content::import_left::CODE ) == 2 && !os::file_exists ( stock::path_join ( site.root, "module" ) ), "code and programs stay out unless asked for" );
	site.code = true;
	brought = content::importing_files ( files, site.root, done, nullptr, &site );
	report.expect ( brought == 2 && parcels_read ( site.root, "module/rules.cpp" ) == parcels_read ( bench.game, "module/rules.cpp" ), "and come when they are" );
	os::folder_remove_tree ( bench.root );

}

void tests::parcels_refuse_unsafe_places ( check& report ) {

	const char* wrong [ ] = { "", "/a.png", "../a.png", "a/../b.png", "a/..", "C:/a.png", "a\\b.png", ".git/config", "art/.hidden", "art//a.png", "art/a.png.", "art/a.png ", "CON", "art/nul.png", "art/com1.txt", "Lpt9", "art/a?.png", "art/a\n.png", "art/a.png:other" };
	const char* right [ ] = { "a.png", "art/hero one.png", "art/console.png", "com/a.png", "art/comet.png", "art/a.b.png" };

	for ( const char* one : wrong )
		report.expect ( !content::parcels_fits ( stock::text ( one ) ), one );

	for ( const char* one : right )
		report.expect ( content::parcels_fits ( stock::text ( one ) ), one );

}

void tests::parcels_survive_damage ( check& report ) {

	needs_bench bench;
	content::import_site site;
	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	stock::list < uint8_t > whole;
	stock::list < os::folder_entry > outside;
	stock::random_state chance = stock::random_seeded ( 283 );
	int32_t refused = 0;

	if ( !needs_make ( bench, report ) )
		return;

	stock::text good = stock::path_join ( bench.root, "good.parcel" );

	site.root = stock::path_join ( bench.root, "box/other" );
	os::folder_ready ( site.root );
	site.clash = content::import_clash::TAKE;
	files.push ( stock::path_join ( bench.root, "bad.parcel" ) );

	if ( !parcels_send ( bench.game, "art", good, report ) )
		return;

	os::file_load ( good, whole );

	for ( int32_t i = 0; i < PARCELS_TESTS_DAMAGED; i++ ) {

		stock::list < uint8_t > bytes = whole;
		int32_t flips = static_cast < int32_t > ( stock::random_range ( chance, 1, 8 ) );

		for ( int32_t n = 0; n < flips; n++ )
			bytes [ static_cast < int32_t > ( stock::random_range ( chance, 0, bytes.count ( ) - 1 ) ) ] = static_cast < uint8_t > ( stock::random_range ( chance, 0, 255 ) );

		if ( i % 3 == 0 )
			bytes.resize ( static_cast < int32_t > ( stock::random_range ( chance, 0, bytes.count ( ) ) ) );

		os::file_save ( files [ 0 ], bytes );
		content::importing_files ( files, site.root, done, nullptr, &site );

		for ( const content::import_result& one : done )
			refused += one.why.empty ( ) ? 0 : 1;

	}

	os::folder_list ( stock::path_join ( bench.root, "box" ), outside );
	report.expect ( refused >= PARCELS_TESTS_DAMAGED / 2 && outside.count ( ) == 1, "damaged parcels are refused and write nothing outside the game" );
	os::folder_remove_tree ( bench.root );

}

void tests::parcels_run_as_actions ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text why;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;

	workshop::action_result sent = workshop::actions_command ( registry, at, "content_export files=\"art|module\"" );

	report.expect ( sent.fine && sent.value.ends ( "build/exports/art.parcel" ) && os::file_exists ( sent.value ), sent.message.get ( ) );
	build_write ( bench.game, "art/hero.png", "changed" );

	stock::text line = stock::writer ( ).add ( "content_import files=" ).add ( workshop::actions_quoted ( sent.value ) ).take ( );
	workshop::action_result stopped = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( !stopped.fine && stopped.message.find ( "hero.png" ) >= 0 && stopped.message.find ( "clash=take" ) >= 0, stopped.message.get ( ) );

	workshop::action_result taken = workshop::actions_command ( registry, at, stock::writer ( ).add ( line ).add ( " clash=take" ).get ( ) );

	report.expect ( taken.fine && taken.message.find ( "1 code file left out" ) >= 0 && parcels_read ( bench.game, "art/hero.png" ) == "bytes", taken.message.get ( ) );
	sent = workshop::actions_command ( registry, at, "content_export files=\"art/nothing.png\"" );
	report.expect ( !sent.fine && sent.message.find ( "art/nothing.png" ) >= 0, sent.message.get ( ) );
	os::folder_remove_tree ( bench.root );

}

void tests::parcels_tests ( suite& into ) {

	into.add ( "parcels_carry_what_a_file_needs", parcels_carry_what_a_file_needs );
	into.add ( "parcels_carry_ids_and_settings", parcels_carry_ids_and_settings );
	into.add ( "parcels_stop_keep_or_take", parcels_stop_keep_or_take );
	into.add ( "parcels_leave_code_out", parcels_leave_code_out );
	into.add ( "parcels_refuse_unsafe_places", parcels_refuse_unsafe_places );
	into.add ( "parcels_survive_damage", parcels_survive_damage );
	into.add ( "parcels_run_as_actions", parcels_run_as_actions );

}