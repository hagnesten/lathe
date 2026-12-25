#include "tests/flaws_tests/flaws_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/cooking_tests/cooking_tests.h"
#include "tests/font_file_tests/font_file_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "graphics/pictures/pictures.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/bundle/bundle.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/output/output.h"

int32_t tests::flaws_count ( const stock::list < content::check_finding >& found, content::check_rule rule ) {

	int32_t count = 0;

	for ( const content::check_finding& one : found )
		count += one.rule == rule ? 1 : 0;

	return count;

}

bool tests::flaws_has ( const stock::list < content::check_finding >& found, content::check_rule rule, const char* path, const char* words ) {

	for ( const content::check_finding& one : found )
		if ( one.rule == rule && one.path.ends ( path ) && one.words.ends ( words ) )
			return true;

	return false;

}

void tests::flaws_are_found_by_every_rule ( check& report ) {

	needs_bench bench;
	content::asset_links links;
	content::check_levels levels;
	content::check_memory memory;
	stock::list < content::check_finding > found;

	if ( !needs_make ( bench, report ) )
		return;

	cooking_stripes ( stock::path_join ( bench.game, "art/hero.png" ) );
	cooking_stripes ( stock::path_join ( bench.game, "art/twin.png" ) );
	build_write ( bench.game, "project/lit.scene", "lathe scene 1\n@1 entity\n@1 light_3d.shade \"\"\n" );
	build_write ( bench.game, "sounds/halt.captions", "lathe captions 1\nspeech \"halt\" at 1\n" );
	build_write ( bench.game, "sounds/door.captions", "lathe captions 1\nsound\n" );
	levels.of [ static_cast < int32_t > ( content::check_rule::COPIES ) ] = content::check_level::SAY;
	report.expect ( content::links_scan ( links, bench.game ), "the game's folder is read" );
	content::checking_run ( links, levels, memory, found );
	report.expect ( flaws_has ( found, content::check_rule::MISSING, "project/bench.scene", "art/lost.png" ) && flaws_has ( found, content::check_rule::MISSING, "module/rules.cpp", "art/gone.png" ), "a name that leads nowhere is found in a scene and in code" );
	report.expect ( !flaws_has ( found, content::check_rule::MISSING, "project/lit.scene", "" ), "the field of a light is not taken for a file" );
	report.expect ( flaws_has ( found, content::check_rule::LETTERS, "project/bench.scene", "art/hero.png" ) && flaws_count ( found, content::check_rule::LETTERS ) == 1, "Hero.png is not hero.png on every system, and nothing else is misspelled" );
	report.expect ( flaws_has ( found, content::check_rule::UNREADABLE, "art/tiles.png", "" ) && flaws_has ( found, content::check_rule::UNREADABLE, "sounds/coin.wav", "" ) && !flaws_has ( found, content::check_rule::UNREADABLE, "art/hero.png", "" ), "a picture and a sound that do not open are found, and one that opens is not" );
	report.expect ( flaws_has ( found, content::check_rule::UNREADABLE, "sounds/door.captions", "" ) && !flaws_has ( found, content::check_rule::UNREADABLE, "sounds/halt.captions", "" ), "a captions file with a mistake is found, and a good one is not" );
	report.expect ( flaws_has ( found, content::check_rule::COPIES, "art/twin.png", "art/hero.png" ) && !flaws_has ( found, content::check_rule::COPIES, "sounds/coin.wav", "" ), "copies of one kind are found once" );

	for ( content::check_level& one : levels.of )
		one = content::check_level::OFF;

	content::checking_run ( links, levels, memory, found );
	report.expect ( found.empty ( ), "a rule that is off says nothing" );
	report.expect ( content::checking_spelled ( stock::text ( "Art/hero.png" ), stock::text ( "C:/game/art/hero.png" ) ) == false && content::checking_spelled ( stock::text ( "../ART.old/hero.png" ), stock::text ( "C:/game/art/hero.png" ) ), "folders are compared letter by letter too, and only when they are the same folder" );

}

void tests::flaws_open_only_what_changed ( check& report ) {

	needs_bench bench;
	content::check_run run;
	content::check_levels levels;

	if ( !needs_make ( bench, report ) )
		return;

	const char* pictures [ ] = { "art/hero.png", "art/tiles.png", "models/my skin.png", "models/wood (1).png" };

	for ( const char* one : pictures )
		cooking_stripes ( stock::path_join ( bench.game, one ) );

	content::checking_start ( run, bench.game, levels );
	report.expect ( !content::checking_start ( run, bench.game, levels ), "one look at a time" );
	run.worker.join ( );
	report.expect ( content::checking_take ( run ) && run.fine && run.memory.read >= 8, "the first look opens every file" );

	int32_t damaged = flaws_count ( run.found, content::check_rule::UNREADABLE );

	content::checking_start ( run, bench.game, levels );
	run.worker.join ( );
	content::checking_take ( run );
	report.same ( run.memory.read, damaged, "the next opens only those that did not open" );
	build_write ( bench.game, "art/hero.png", "not a picture any more" );
	content::checking_start ( run, bench.game, levels );
	run.worker.join ( );
	content::checking_take ( run );
	report.expect ( run.memory.read == damaged + 1 && flaws_has ( run.found, content::check_rule::UNREADABLE, "art/hero.png", "" ), "and one that changed is opened again" );

}

void tests::flaws_stop_a_ship_when_asked ( check& report ) {

	needs_bench bench;
	ship::ship_request asked;
	ship::ship_result made;

	if ( !needs_make ( bench, report ) )
		return;

	asked.content = bench.game;
	report.expect ( ship::ship_check ( asked, made ) && made.problem.empty ( ), "a rule that only says so never stops a ship" );
	asked.checks.of [ static_cast < int32_t > ( content::check_rule::MISSING ) ] = content::check_level::STOP;

	bool refused = !ship::ship_check ( asked, made );

	report.expect ( refused && made.problem.find ( "project/bench.scene names art/lost.png, which is not there" ) > 0 && made.problem.find ( "bumps.png" ) < 0, made.problem.get ( ) );

}

void tests::flaws_name_letters_no_font_has ( check& report ) {

	needs_bench bench;
	content::asset_links links;
	content::check_levels levels;
	content::check_memory memory;
	stock::list < content::check_finding > found;
	stock::list < uint8_t > font;
	ship::ship_request asked;
	ship::ship_result made;

	if ( !needs_make ( bench, report ) || !report.expect ( font_sample_bytes ( font, false ), "a font is made" ) )
		return;

	os::file_save ( stock::path_join ( bench.game, "art/title.ttf" ), font );
	build_write ( bench.game, "project/bench.lathe", "lathe project 1\nname \"Bench\"\nscene \"bench.scene\"\nmodule \"../module\"\nstyle \"../look.style\"\nstrings \"../strings\"\n" );
	build_write ( bench.game, "look.style", "lathe style 1\nfont title \"art/title.ttf\"\n" );
	build_write ( bench.game, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring title \"ABC DE\"\n" );
	build_write ( bench.game, "strings/pl.strings", "lathe strings 1\nlanguage pl \"Polski\"\nstring title \"A\xC4\x85 \xC5\x82\"\n" );
	report.expect ( content::links_scan ( links, bench.game ), "the game's folder is read" );
	content::checking_run ( links, levels, memory, found );
	report.expect ( flaws_has ( found, content::check_rule::LACKING, "strings/pl.strings", "2 characters that no font of look.style has: \xC4\x85 \xC5\x82" ), found.empty ( ) ? "nothing was found" : found.back ( ).words.get ( ) );
	report.same ( flaws_count ( found, content::check_rule::LACKING ), 1, "a language the font can show is fine" );
	asked.content = bench.game;
	asked.checks.of [ static_cast < int32_t > ( content::check_rule::LACKING ) ] = content::check_level::STOP;

	bool refused = !ship::ship_check ( asked, made );

	report.expect ( refused && made.problem.find ( "strings/pl.strings uses 2 characters that no font of look.style has" ) > 0, made.problem.get ( ) );

}

void tests::flaws_show_in_the_output_and_settings ( check& report ) {

	needs_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::project again;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !needs_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), "the project opens" ) )
		return;

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );

	workshop::action_result listed = workshop::actions_command ( registry, at, "content_check" );

	report.expect ( listed.fine && listed.value.find ( "missing\tproject/bench.scene\tproject/bench.scene names art/lost.png, which is not there\n" ) >= 0, listed.value.get ( ) );

	workshop::action_result set = workshop::actions_command ( registry, at, "project_set field=check_missing value=stop" );
	workshop::action_result wrong = workshop::actions_command ( registry, at, "project_set field=check_missing value=loud" );

	report.expect ( set.fine && workshop::project_open ( bench.project_file, again, why ) && again.checks.of [ 0 ] == content::check_level::STOP && again.checks.of [ 1 ] == content::check_level::SAY, set.message.get ( ) );
	report.expect ( !wrong.fine && wrong.message == "a check is off, say or stop", wrong.message.get ( ) );
	workshop::shell_show ( made, workshop::dock_view::OUTPUT );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.output_checks.count ( ) > 0 && shell_node ( made, gui::node_kind::TEXT, "names art/lost.png, which is not there" ), "the Output view says what is wrong" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "project/bench.scene" ), "the Output view names the file" );

	int32_t uneven = shell_audit_notes ( made, 1920.0f, 1080.0f, said );

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Missing files" ), "a wide Output view names the check" );
	uneven += shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( uneven, 0, said.get ( ) );

}

void tests::flaws_name_the_size_of_large_files ( check& report ) {

	stock::text root;
	const char* names [ ] = { "crate.glb", "crate.obj", "crate.fbx", "wall.png" };

	if ( !report.expect ( os::folder_temp_make ( "lathe-large", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( const char* name : names ) {

		content::link_file one;
		content::check_file found;
		models::model model;
		stock::list < uint8_t > pixels;
		stock::text why;
		os::file made;
		int32_t width = 0;
		int32_t height = 0;
		bool picture = stock::text ( name ).ends ( ".png" );
		stock::text said = stock::writer ( ).add ( name ).add ( " is 3.0 GB; " ).add ( picture ? "a picture" : "a model" ).add ( " is at most 1.0 GB" ).take ( );

		one.path = stock::path_join ( root, name );
		one.kind = picture ? content::asset_kind::PICTURE : content::asset_kind::MODEL;
		report.expect ( made.open ( one.path, os::file_mode::WRITE ) == os::file_error::NONE && made.truncate ( FLAWS_LARGE ) == os::file_error::NONE, "a file of 3 GB with nothing in it is made" );
		made.close ( );

		bool fine = picture ? graphics::pictures_load ( one.path, PICTURES_SIDE, width, height, pixels, &why ) : models::model_load ( one.path, model, why );

		report.expect ( !fine && why == said, why.get ( ) );
		content::checking_read ( one, found );
		report.expect ( !found.fine && found.why == said, found.why.get ( ) );
		os::file_remove ( one.path );

	}

	os::folder_remove_tree ( root );

}

void tests::flaws_tests ( suite& into ) {

	into.add ( "flaws_are_found_by_every_rule", flaws_are_found_by_every_rule );
	into.add ( "flaws_open_only_what_changed", flaws_open_only_what_changed );
	into.add ( "flaws_stop_a_ship_when_asked", flaws_stop_a_ship_when_asked );
	into.add ( "flaws_name_letters_no_font_has", flaws_name_letters_no_font_has );
	into.add ( "flaws_show_in_the_output_and_settings", flaws_show_in_the_output_and_settings );
	into.add ( "flaws_name_the_size_of_large_files", flaws_name_the_size_of_large_files );

}