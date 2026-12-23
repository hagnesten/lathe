#include "tests/tailing_tests/tailing_tests.h"
#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "content/following/following.h"
#include "content/ids/ids.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/ranging/ranging.h"
#include "content/sidecars/sidecars.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "program/tailing/tailing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::tailing_ship ( check& report, const char* name, stock::text& root, ship::ship_result& made, const char* part ) {

	code::toolset tools;
	ship::ship_request asked;
	content::sidecar side;
	stock::text why;

	if ( !driver_prepare ( name, tools, asked.sdk, root ) )
		return false;

	stock::text game = stock::path_join ( root, "game" );
	stock::text module = stock::path_join ( game, "module" );

	os::folder_create ( game );
	os::folder_create ( module );
	os::folder_create ( stock::path_join ( game, "art" ) );
	os::folder_create ( stock::path_join ( game, "project" ) );
	build_write ( module, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component]] sign { lathe::asset front; int32_t seen = 0; };\n}\n" );
	build_write ( module, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid look ( lathe::query < sign& > signs, lathe::parts parts ) {\n\tif ( parts.state ( \"art\" ) == lathe::part_state::ABSENT )\n\t\tparts.fetch ( \"art\" );\n\tfor ( auto [ one ] : signs )\n\t\tone.seen++;\n}\n}\n" );
	build_write ( game, "project/sign.lathe", "lathe project 1\nname \"Sign\"\nscene \"sign.scene\"\nmodule \"../module\"\nwindow 320 200\n" );
	build_write ( game, "project/sign.scene", "lathe scene 1\nasset \"art/hero.png\" \"" TAILING_HERO "\"\n@7 entity\n@7 game::sign.front \"art/hero.png\"\n" );
	assets_png ( stock::path_join ( game, "art/hero.png" ), 4, 4, 90 );
	content::ids_read ( TAILING_HERO, IDS_LETTERS, side.id );
	side.kind = content::asset_kind::PICTURE;
	content::sidecars_save ( stock::path_join ( game, "art/hero.png" ), side, why );

	if ( part )
		build_write ( game, "art/post.pattern", "lathe scene 1\n@7 entity\n@7 position.value 1.0 0.0 0.0\n" );

	os::program_path ( asked.program );
	asked.name = stock::text ( "Sign" );
	asked.scene = stock::path_join ( game, "project/sign.scene" );
	asked.module = module;
	asked.content = game;
	asked.out = stock::path_join ( root, "shipped" );
	asked.build = stock::path_join ( root, "objects" );

	if ( part && !content::parts_add ( asked.parts, stock::text ( part ), stock::text ( part ), why ) )
		return report.expect ( false, why.get ( ) );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );

	return report.expect ( shipped, said.get ( ) );

}

void tests::following_stands_in_for_packed_files ( check& report ) {

	stock::text root;
	ship::ship_result made;

	if ( !tailing_ship ( report, "following_stands_in_for_packed_files", root, made ) ) {

		if ( !root.empty ( ) )
			os::folder_remove_tree ( root );

		return;

	}

	stock::text game = stock::path_join ( root, "game" );
	stock::text folder = stock::path_parent ( made.game );
	stock::text packed = stock::path_join ( folder, "art/hero.png" );
	stock::text why;
	stock::list < uint8_t > first;
	stock::list < uint8_t > second;
	int64_t size = 0;

	report.expect ( ship::player_mount ( folder, stock::path_stem ( made.game ), why ) && content::mounting_load ( packed, first ) == os::file_error::NONE && content::mounting_holds ( packed ), "the shipped picture is read from its pack" );
	assets_png ( stock::path_join ( game, "art/hero.png" ), 8, 8, 200 );
	assets_png ( stock::path_join ( game, "art/new.png" ), 2, 2, 5 );
	content::following_start ( folder, game );

	content::mounted_range* opened = content::ranging_open ( stock::path_join ( folder, "art/new.png" ) );
	uint8_t byte = 0;
	int64_t got = 0;

	report.expect ( content::mounting_load ( packed, second ) == os::file_error::NONE && second.count ( ) != first.count ( ) && !content::mounting_holds ( packed ) && content::mounting_size ( packed, size ) == os::file_error::NONE && size == second.count ( ), "following the game's folder, the file there stands in for it" );
	report.expect ( content::mounting_exists ( stock::path_join ( folder, "art/new.png" ) ) && opened && content::ranging_read ( opened, 0, &byte, 1, got ) == os::file_error::NONE && byte == 0x89, "a file made since it shipped is there too, whole or read in pieces" );
	content::ranging_drop ( opened );
	os::file_remove ( stock::path_join ( game, "art/hero.png" ) );
	report.expect ( content::mounting_load ( packed, second ) == os::file_error::NONE && second.count ( ) == first.count ( ) && stock::bytes_equal ( first.data ( ), second.data ( ), first.count ( ) ), "one the folder lacks still comes from the pack" );
	content::following_stop ( folder );
	report.expect ( !content::mounting_exists ( stock::path_join ( folder, "art/new.png" ) ), "and it ends with the following" );
	content::mounting_drop ( folder );
	os::folder_remove_tree ( root );

}

void tests::tailing_reloads_a_shipped_game ( check& report ) {

	stock::text root;
	ship::ship_result made;

	if ( !tailing_ship ( report, "tailing_reloads_a_shipped_game", root, made ) ) {

		if ( !root.empty ( ) )
			os::folder_remove_tree ( root );

		return;

	}

	stock::text game = stock::path_join ( root, "game" );
	stock::text why;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		ship::player_state played;
		program::tailing_state tail;
		graphics::canvas paint;
		stock::text said;
		stock::list < os::watch_event > changes;
		bool started = graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM );

		report.expect ( !program::tailing_start ( tail, stock::path_join ( root, "nothing" ), made.game, why ) && !why.empty ( ), why.get ( ) );
		started = started && program::tailing_start ( tail, stock::path_join ( game, "project/sign.lathe" ), made.game, why ) && ship::player_open ( played, made.game, why );

		if ( report.expect ( started, started ? "the shipped game starts and follows its project" : why.get ( ) ) ) {

			paint.content_root = played.folder;

			int32_t slot = graphics::pictures_full ( paint.pictures, on, stock::text ( "art/hero.png" ), played.folder );

			report.expect ( slot >= 0 && paint.pictures.slots [ slot ].width == 4, "it shows the picture it shipped with" );
			assets_png ( stock::path_join ( game, "art/hero.png" ), 8, 2, 40 );

			int32_t taken = 0;
			int64_t until = os::clock_now ( ) + 10000000000ll;

			while ( taken == 0 && os::clock_now ( ) < until ) {

				taken = program::tailing_frame ( tail, played, paint, said );
				os::thread_yield ( );

			}

			report.expect ( taken == 1 && said == "reloaded hero.png" && paint.pictures.slots [ slot ].width == 8 && paint.pictures.slots [ slot ].height == 2, said.get ( ) );
			build_write ( game, "art/import.defaults", "" );

			os::watch_event defaults;
			os::watch_event gone;

			defaults.path = stock::text ( "art/import.defaults" );
			gone.change = os::watch_change::REMOVED;
			gone.path = stock::text ( "art/hero.png" );
			changes.push ( gone );
			report.same ( program::tailing_take ( tail, changes, played, paint, said ), 0, "a removed file reloads nothing" );
			changes [ 0 ] = defaults;
			report.same ( program::tailing_take ( tail, changes, played, paint, said ), 1, "changed defaults of a folder reload what is in it" );

			stock::list < stock::text > names;

			build_write ( game, "art/crate.obj", "mtllib crate.mtl\nusemtl wood\n" );
			build_write ( game, "art/crate.mtl", "newmtl wood\nmap_Kd hero.png\n" );
			names.push ( stock::text ( "art/hero.png" ) );
			program::tailing_models ( tail, names );
			report.expect ( names.count ( ) == 2 && names [ 1 ] == "art/crate.obj", "a changed picture brings along the model that wears it" );
			report.expect ( ship::player_ticks ( played, 3, nullptr ) && played.play.ticks == 3, "and the game plays on through all of it" );

		}

		ship::player_close ( played );
		program::tailing_stop ( tail );
		graphics::canvas_stop ( paint );
		gpu::device_close ( on );

	}

	os::folder_remove_tree ( root );

}

void tests::tailing_tests ( suite& into ) {

	into.add ( "following_stands_in_for_packed_files", following_stands_in_for_packed_files );
	into.add ( "tailing_reloads_a_shipped_game", tailing_reloads_a_shipped_game );

}