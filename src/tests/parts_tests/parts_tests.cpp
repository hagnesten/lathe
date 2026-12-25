#include "tests/parts_tests/parts_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/flaws_tests/flaws_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/tailing_tests/tailing_tests.h"
#include "content/packs/mounting/mounting.h"
#include "content/parts/parts.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/manifest/manifest.h"
#include "ship/player/player.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"

void tests::parts_are_read_and_checked ( check& report ) {

	stock::list < content::game_part > all;
	stock::text why;

	report.expect ( content::parts_add ( all, stock::text ( "forest" ), stock::text ( "art/forest/" ), why ) && content::parts_add ( all, stock::text ( "sea" ), stock::text ( "art/sea" ), why ) && all [ 0 ].folder == "art/forest", why.get ( ) );
	report.expect ( content::parts_of ( all, stock::text ( "art/Forest/tree.png" ) ) == 0 && content::parts_of ( all, stock::text ( "art/forester.png" ) ) == -1 && content::parts_of ( all, stock::text ( "art/sea/deep/fish.png" ) ) == 1, "a file belongs to the part whose folder it is in" );

	report.expect ( content::parts_name ( all, stock::text ( "levels/My sea" ) ) == "My-sea" && content::parts_name ( all, stock::text ( "levels/Sea" ) ) == "Sea_2", "a name is made from a folder's" );

	const char* wrong [ ] [ 3 ] = {
		{ "Forest", "levels", "two parts named" },
		{ "deep", "art/sea/deep", "inside each other" },
		{ "all", "art", "inside each other" },
		{ "out", "../else", "inside the game's folder" },
		{ "whole", ".", "inside the game's folder" },
		{ "disk", "C:/else", "inside the game's folder" },
		{ "a/b", "levels", "letters, digits" },
		{ "", "levels", "letters, digits" }
	};

	for ( const auto& one : wrong )
		report.expect ( !content::parts_add ( all, stock::text ( one [ 0 ] ), stock::text ( one [ 1 ] ), why ) && why.find ( one [ 2 ] ) >= 0 && all.count ( ) == 2, stock::writer ( ).add ( one [ 1 ] ).add ( ": " ).add ( why ).get ( ) );

	workshop::project game;
	workshop::project again;
	stock::lines_writer written;

	game.name = stock::text ( "Parts" );
	game.scene = stock::text ( "parts.scene" );
	game.module = stock::text ( "../module" );
	game.parts = all;
	game.host = stock::text ( "http://files.example.com/parts" );
	workshop::project_write ( game, written );
	report.expect ( workshop::project_read ( written.out.get ( ), written.out.size ( ), again, why ) && again.parts.count ( ) == 2 && again.parts [ 1 ].name == "sea" && again.parts [ 1 ].folder == "art/sea" && again.host == game.host, "a project keeps its parts and where they come from" );

	const char* bad = "lathe project 1\nname \"P\"\nscene \"p.scene\"\nmodule \"m\"\npart \"forest\"\n";

	report.expect ( !workshop::project_read ( bad, stock::length ( bad ), again, why ) && why.find ( "a name and a folder" ) >= 0, why.get ( ) );

}

bool tests::parts_ship ( const ship::ship_request& asked, const char* scene, ship::ship_result& made ) {

	made = ship::ship_result ( );

	return ship::ship_files ( asked, stock::text ( scene ), made ) && ship::ship_pack ( asked, made );

}

void tests::parts_ship_in_packs_of_their_own ( check& report ) {

	stock::text root;
	stock::text why;
	ship::ship_request asked;
	ship::ship_result made;
	stock::list < uint8_t > read;

	if ( !report.expect ( os::folder_temp_make ( "lathe-parts", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );
	const char* scene = "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"hero.png\"\n";

	os::folder_ready ( stock::path_join ( game, "forest" ) );
	build_write ( game, "hero.png", "a hero" );
	build_write ( game, "spare.png", "nothing uses this" );
	build_write ( game, "forest/tree.png", "a tree" );
	build_write ( game, "forest/notes.cpp", "code stays behind" );
	asked.name = stock::text ( "Walk" );
	asked.content = game;
	asked.out = stock::path_join ( root, "out" );
	content::parts_add ( asked.parts, stock::text ( "wood" ), stock::text ( "forest" ), why );

	asked.host = stock::text ( "http://files.example.com/walk" );

	stock::text wood = stock::path_join ( asked.out, "parts/wood.billet" );
	stock::text tree = stock::path_join ( asked.out, "forest/tree.png" );
	stock::text hero = stock::path_join ( asked.out, "hero.png" );

	report.expect ( parts_ship ( asked, scene, made ) && made.files.count ( ) == 2 && os::file_exists ( wood ), made.problem.empty ( ) ? "the game and its part are two packs" : made.problem.get ( ) );
	ship::game_manifest game_file;
	ship::game_manifest again;
	stock::lines_writer written;

	game_file.scene = stock::text ( "walk.scene" );
	game_file.module = stock::text ( "game.dll" );
	game_file.parts = asked.parts;
	report.expect ( ship::ship_pack_sums ( asked, game_file, made ) && game_file.packs.count ( ) == 1, "the game lists the packs of its parts" );
	ship::manifest_write ( game_file, written );
	report.expect ( ship::manifest_read ( written.out.get ( ), written.out.size ( ), again, why ) && again.host == asked.host && again.packs.count ( ) == 1 && again.packs [ 0 ].size == game_file.packs [ 0 ].size && stock::bytes_equal ( again.packs [ 0 ].sum, game_file.packs [ 0 ].sum, MANIFEST_SUM ), why.empty ( ) ? "with where they come from, their sizes and their sums" : why.get ( ) );
	report.expect ( ship::player_mount ( asked.out, asked.name, why ) && content::mounting_exists ( hero ) && !content::mounting_exists ( tree ) && !content::mounting_exists ( stock::path_join ( asked.out, "spare.png" ) ), "the game's own pack plays without the part and lacks what nothing uses" );
	report.expect ( ship::player_mount ( asked.out, stock::text ( "wood" ), why, stock::text ( "wood" ) ) && content::mounting_load ( tree, read ) == os::file_error::NONE && read.count ( ) == 6 && content::mounting_exists ( hero ), why.empty ( ) ? "the part brings its files, used or not" : why.get ( ) );
	report.expect ( !content::mounting_exists ( stock::path_join ( asked.out, "forest/notes.cpp" ) ), "and no code" );
	content::mounting_drop ( asked.out );

	asked.server = true;
	asked.out = stock::path_join ( root, "server" );
	report.expect ( parts_ship ( asked, scene, made ) && !os::file_exists ( stock::path_join ( asked.out, "parts/wood.billet" ) ), "a server has no parts" );
	asked.server = false;
	asked.out = stock::path_join ( root, "bare" );
	report.expect ( parts_ship ( asked, "lathe scene 1\n", made ) && os::file_exists ( ship::player_pack ( asked.out, asked.name, 0 ) ), "a game with all its files in parts still has a pack to patch" );
	asked.since = asked.out;
	report.expect ( parts_ship ( asked, "lathe scene 1\n", made ), made.problem.empty ( ) ? "and is patched" : made.problem.get ( ) );
	asked.since = stock::text ( );
	asked.parts.clear ( );
	content::parts_add ( asked.parts, stock::text ( "sea" ), stock::text ( "sea" ), why );
	report.expect ( !parts_ship ( asked, scene, made ) && made.problem.starts ( "there is no folder for the part sea" ), made.problem.get ( ) );
	os::folder_create ( stock::path_join ( game, "sea" ) );
	report.expect ( !parts_ship ( asked, scene, made ) && made.problem.starts ( "there is nothing to ship" ), made.problem.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::parts_patch_on_their_own ( check& report ) {

	stock::text root;
	stock::text why;
	ship::ship_request asked;
	ship::ship_result made;
	stock::list < uint8_t > read;
	const char* scene = "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"hero.png\"\n";

	if ( !report.expect ( os::folder_temp_make ( "lathe-parts", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );

	os::folder_ready ( stock::path_join ( game, "forest" ) );
	os::folder_ready ( stock::path_join ( game, "sea" ) );
	build_write ( game, "hero.png", "a hero" );
	build_write ( game, "forest/tree.png", "a tree" );
	build_write ( game, "forest/leaf.png", "a leaf" );
	build_write ( game, "sea/fish.png", "a fish" );
	asked.name = stock::text ( "Walk" );
	asked.content = game;
	asked.out = stock::path_join ( root, "1.0" );
	content::parts_add ( asked.parts, stock::text ( "forest" ), stock::text ( "forest" ), why );
	content::parts_add ( asked.parts, stock::text ( "sea" ), stock::text ( "sea" ), why );
	report.expect ( parts_ship ( asked, scene, made ) && made.files.count ( ) == 3, made.problem.empty ( ) ? "three packs" : made.problem.get ( ) );

	build_write ( game, "hero.png", "a taller hero" );
	build_write ( game, "forest/tree.png", "a taller tree" );
	os::file_remove ( stock::path_join ( game, "forest/leaf.png" ) );
	asked.since = asked.out;
	asked.out = stock::path_join ( root, "1.1" );
	report.expect ( parts_ship ( asked, scene, made ) && made.pack.changed == 2 && made.pack.gone == 1, made.problem.empty ( ) ? stock::writer ( ).number ( made.pack.changed ).add ( " changed and " ).number ( made.pack.gone ).add ( " went" ).get ( ) : made.problem.get ( ) );

	stock::text parts = stock::path_join ( asked.out, PARTS_FOLDER );
	stock::text tree = stock::path_join ( asked.out, "forest/tree.png" );
	stock::text fish = stock::path_join ( asked.out, "sea/fish.png" );
	stock::text forest ( "forest" );
	stock::text sea ( "sea" );

	report.expect ( os::file_exists ( ship::player_pack ( parts, forest, 1 ) ) && os::file_exists ( ship::player_pack ( parts, sea, 0 ) ) && !os::file_exists ( ship::player_pack ( parts, sea, 1 ) ), "a part that did not change gets no patch" );
	report.expect ( ship::player_mount ( asked.out, asked.name, why ) && ship::player_mount ( asked.out, sea, why, sea ) && content::mounting_exists ( fish ) && !content::mounting_exists ( tree ), why.empty ( ) ? "one part plays without the other" : why.get ( ) );
	report.expect ( ship::player_mount ( asked.out, forest, why, forest ) && content::mounting_load ( tree, read ) == os::file_error::NONE && read.count ( ) == 13 && content::mounting_exists ( fish ), why.empty ( ) ? "a part put in last has its patch too" : why.get ( ) );
	report.expect ( !content::mounting_exists ( stock::path_join ( asked.out, "forest/leaf.png" ) ), "and what the patch took out is gone" );
	content::mounting_drop ( asked.out );
	os::folder_remove_tree ( root );

}

void tests::parts_store_a_shared_file_once ( check& report ) {

	stock::text root;
	stock::text why;
	ship::ship_request asked;
	ship::ship_result made;
	stock::list < uint8_t > read;
	stock::writer noise;
	stock::writer other;
	stock::random_state dice = stock::random_seeded ( 286 );
	const char* scene = "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"hero.png\"\n";

	if ( !report.expect ( os::folder_temp_make ( "lathe-parts", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( int32_t i = 0; i < 40000; i++ ) {

		noise.letter ( static_cast < char > ( 33 + stock::random_unit ( dice ) * 90.0f ) );
		other.letter ( static_cast < char > ( 33 + stock::random_unit ( dice ) * 90.0f ) );

	}

	stock::text rock = noise.take ( );
	stock::text moss = other.take ( );
	stock::text game = stock::path_join ( root, "game" );
	stock::text forest ( "forest" );
	stock::text sea ( "sea" );

	os::folder_ready ( stock::path_join ( game, "forest" ) );
	os::folder_ready ( stock::path_join ( game, "sea" ) );
	build_write ( game, "hero.png", "a hero" );
	build_write ( game, "forest/rock.png", rock.get ( ) );
	build_write ( game, "forest/moss.png", moss.get ( ) );
	build_write ( game, "sea/reef.png", rock.get ( ) );
	asked.name = stock::text ( "Walk" );
	asked.content = game;
	asked.out = stock::path_join ( root, "1.0" );
	content::parts_add ( asked.parts, forest, forest, why );
	content::parts_add ( asked.parts, sea, sea, why );

	if ( !report.expect ( parts_ship ( asked, scene, made ) && made.files.count ( ) == 3 && made.pack.files == 4, made.problem.empty ( ) ? "four files ship in three packs" : made.problem.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::text parts = stock::path_join ( asked.out, PARTS_FOLDER );
	int64_t whole_size = 0;
	int64_t forest_size = 0;
	int64_t sea_size = 0;

	os::file_size ( ship::player_pack ( asked.out, asked.name, 0 ), whole_size );
	os::file_size ( ship::player_pack ( parts, forest, 0 ), forest_size );
	os::file_size ( ship::player_pack ( parts, sea, 0 ), sea_size );
	report.expect ( whole_size > 30000 && whole_size < 45000 && sea_size < 1000 && forest_size > 30000 && forest_size < 45000, stock::writer ( ).add ( "a file in both parts is stored once, in the game's own pack: " ).number ( whole_size ).add ( ", " ).number ( forest_size ).add ( " and " ).number ( sea_size ).add ( " bytes" ).get ( ) );

	stock::text reef = stock::path_join ( asked.out, "sea/reef.png" );
	stock::text stone = stock::path_join ( asked.out, "forest/rock.png" );

	report.expect ( ship::player_mount ( asked.out, asked.name, why ) && !content::mounting_exists ( reef ) && !content::mounting_exists ( stone ), why.empty ( ) ? "without the parts the game does not have the file" : why.get ( ) );
	report.expect ( ship::player_mount ( asked.out, sea, why, sea ) && content::mounting_load ( reef, read ) == os::file_error::NONE && read.count ( ) == rock.size ( ) && stock::bytes_equal ( read.data ( ), rock.get ( ), rock.size ( ) ) && !content::mounting_exists ( stone ), why.empty ( ) ? "one part brings it whole without the other" : why.get ( ) );
	report.expect ( ship::player_mount ( asked.out, forest, why, forest ) && content::mounting_load ( stone, read ) == os::file_error::NONE && read.count ( ) == rock.size ( ) && stock::bytes_equal ( read.data ( ), rock.get ( ), rock.size ( ) ), why.empty ( ) ? "and so does the other" : why.get ( ) );
	content::mounting_drop ( asked.out );

	build_write ( game, "sea/weed.png", moss.get ( ) );
	asked.since = asked.out;
	asked.out = stock::path_join ( root, "1.1" );
	report.expect ( parts_ship ( asked, scene, made ) && made.pack.changed == 1, made.problem.empty ( ) ? "a patch that puts a file of one part into the other changes one file" : made.problem.get ( ) );
	parts = stock::path_join ( asked.out, PARTS_FOLDER );

	stock::text weed = stock::path_join ( asked.out, "sea/weed.png" );

	report.expect ( !os::file_exists ( ship::player_pack ( parts, forest, 1 ) ) && ship::player_mount ( asked.out, asked.name, why ) && ship::player_mount ( asked.out, sea, why, sea ) && content::mounting_load ( weed, read ) == os::file_error::NONE && read.count ( ) == moss.size ( ) && stock::bytes_equal ( read.data ( ), moss.get ( ), moss.size ( ) ), why.empty ( ) ? "and it is there without the part it came from" : why.get ( ) );
	content::mounting_drop ( asked.out );
	os::folder_remove_tree ( root );

}

void tests::parts_arrive_while_a_game_runs ( check& report ) {

	stock::text root;
	ship::ship_result made;

	if ( !tailing_ship ( report, "parts_arrive_while_a_game_runs", root, made, "art" ) ) {

		if ( !root.empty ( ) )
			os::folder_remove_tree ( root );

		return;

	}

	ship::player_state played;
	stock::text folder = stock::path_parent ( made.game );
	stock::text pack = stock::path_join ( folder, "parts/art.billet" );
	stock::text why;
	stock::list < uint8_t > bytes;
	stock::list < stock::text > came;

	report.expect ( os::file_load ( pack, bytes ) == os::file_error::NONE && os::file_remove ( pack ) == os::file_error::NONE, "the part is a pack of its own" );
	report.expect ( ship::player_open ( played, made.game, why ) && ship::player_ticks ( played, 3, nullptr ) && played.trouble.empty ( ), why.empty ( ) ? "the game plays without it" : why.get ( ) );
	report.expect ( !content::mounting_exists ( stock::path_join ( folder, "art/hero.png" ) ), "its picture is not there" );
	report.expect ( played.play.in && !world::patterns_ready ( *played.play.in, "art/post.pattern" ), "and neither is its pattern" );
	ship::player_parts ( played, played.parts_looked + PLAYER_PARTS_EVERY, came, why );
	report.expect ( came.empty ( ) && why.empty ( ), "and nothing comes from nowhere" );
	os::file_replace ( pack, bytes.data ( ), bytes.count ( ) );
	ship::player_parts ( played, played.parts_looked + 1, came, why );
	report.expect ( came.empty ( ), "the folder is looked at once a second" );
	ship::player_parts ( played, played.parts_looked + PLAYER_PARTS_EVERY, came, why );
	report.expect ( came.count ( ) == 2 && came.find ( stock::text ( "art/hero.png" ) ) >= 0 && why.empty ( ) && content::mounting_exists ( stock::path_join ( folder, "art/hero.png" ) ), "a part that arrives is taken in while the game runs" );
	report.expect ( played.play.in && world::assets_find ( *played.play.in, stock::text ( "art/hero.png" ) ) != 0 && ship::player_ticks ( played, 3, nullptr ), "the game knows its files by name and goes on" );
	report.expect ( played.play.in && world::patterns_ready ( *played.play.in, "art/post.pattern" ), "and can place the patterns that came with it" );
	ship::player_close ( played );
	os::file_replace ( pack, bytes.data ( ), bytes.count ( ) - 3 );
	report.expect ( ship::player_open ( played, made.game, why ) && played.trouble.starts ( "the part art cannot be used: " ) && ship::player_ticks ( played, 1, nullptr ), played.trouble.get ( ) );
	came.clear ( );
	ship::player_parts ( played, played.parts_looked + PLAYER_PARTS_EVERY, came, why );
	report.expect ( came.empty ( ) && why.empty ( ), "a pack that is not whole is told of once" );
	os::file_replace ( pack, bytes.data ( ), bytes.count ( ) );
	ship::player_parts ( played, played.parts_looked + PLAYER_PARTS_EVERY, came, why );
	report.expect ( came.count ( ) == 2 && why.empty ( ), "and used as soon as it is" );
	ship::player_close ( played );
	os::folder_remove_tree ( root );

}

void tests::parts_that_may_be_missing_are_told ( check& report ) {

	needs_bench bench;
	content::asset_links links;
	stock::list < content::game_part > parts;
	stock::list < content::check_finding > found;
	stock::text why;

	if ( !needs_make ( bench, report ) || !report.expect ( content::links_scan ( links, bench.game ), "the game's folder is read" ) )
		return;

	content::parts_add ( parts, stock::text ( "shapes" ), stock::text ( "models" ), why );
	content::checking_apart ( links, parts, found );
	report.expect ( found.count ( ) == 1 && flaws_has ( found, content::check_rule::APART, "project/bench.scene", "box.gltf of the part shapes" ), found.empty ( ) ? "nothing was found" : found [ 0 ].words.get ( ) );
	found.clear ( );
	content::checking_apart ( links, stock::list < content::game_part > ( ), found );
	report.expect ( found.empty ( ), "a game of one piece has nothing to tell" );

}

void tests::parts_are_set_in_the_ship_view ( check& report ) {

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

	workshop::action_result art = workshop::actions_command ( registry, at, "part_set folder=art" );
	workshop::action_result named = workshop::actions_command ( registry, at, "part_set folder=models name=shapes" );
	workshop::action_result lost = workshop::actions_command ( registry, at, "part_set folder=nowhere" );
	workshop::action_result turned = workshop::actions_command ( registry, at, "part_set folder=art name=looks was=art" );
	workshop::action_result listed = workshop::actions_command ( registry, at, "part_list" );

	report.expect ( art.fine && named.fine && turned.fine && listed.value == "looks\tart\nshapes\tmodels\n", listed.value.get ( ) );
	report.expect ( !lost.fine && lost.message == "there is no folder nowhere in the game's folder" && opened.parts.count ( ) == 2, lost.message.get ( ) );
	workshop::shell_show ( made, workshop::dock_view::SHIP );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	int32_t uneven = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( uneven, 0, said.get ( ) );

	gui::node browse;

	shell_frame_at ( made, nullptr, false );

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::BUTTON && one.words == "Browse..." )
			browse = one;

	shell_frame_at ( made, &browse, false );
	shell_frame_at ( made, &browse, true );
	shell_frame_at ( made, &browse, false );
	report.expect ( made.ship_browse_asked == workshop::ship_browse::PART && made.ship_part.empty ( ), "the last row picks a folder for a new part" );

	workshop::action_result dropped = workshop::actions_command ( registry, at, "part_drop name=looks" );

	report.expect ( dropped.fine && workshop::project_open ( bench.project_file, again, why ) && again.parts.count ( ) == 1 && again.parts [ 0 ].name == "shapes", dropped.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "part_drop name=looks" ).fine, "a part is dropped once" );

}

void tests::parts_tests ( suite& into ) {

	into.add ( "parts_are_read_and_checked", parts_are_read_and_checked );
	into.add ( "parts_ship_in_packs_of_their_own", parts_ship_in_packs_of_their_own );
	into.add ( "parts_patch_on_their_own", parts_patch_on_their_own );
	into.add ( "parts_store_a_shared_file_once", parts_store_a_shared_file_once );
	into.add ( "parts_arrive_while_a_game_runs", parts_arrive_while_a_game_runs );
	into.add ( "parts_that_may_be_missing_are_told", parts_that_may_be_missing_are_told );
	into.add ( "parts_are_set_in_the_ship_view", parts_are_set_in_the_ship_view );

}