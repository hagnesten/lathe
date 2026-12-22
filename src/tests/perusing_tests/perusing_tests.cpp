#include "tests/perusing_tests/perusing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "content/holding/holding.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "play/perusing/perusing.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"

void tests::perusing_reads_any_file ( check& report ) {

	stock::text root;
	play::perusal all;
	int64_t size = 0;
	int32_t owner = 0;
	const uint8_t raw [ 5 ] = { 7, 0, 255, 0, 9 };

	content::holding_stop ( );
	content::holding_grace ( 0 );

	if ( !report.expect ( os::folder_temp_make ( "lathe-read", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text story = stock::path_join ( root, "story.txt" );
	stock::text map = stock::path_join ( root, "map.raw" );
	stock::text none = stock::path_join ( root, "none.txt" );

	os::file_save ( story, "once", 4 );
	os::file_save ( map, raw, 5 );
	os::file_save ( none, "", 0 );

	const uint8_t* words = play::perusing_read ( all, story, false, size );

	report.expect ( words && size == 4 && stock::equal ( reinterpret_cast < const char* > ( words ), "once" ), "text ends with a zero after its size" );
	content::holding_ask ( map, play::perusing_kind, &owner );

	const uint8_t* bytes = play::perusing_read ( all, map, true, size );

	report.expect ( bytes && size == 5 && stock::bytes_equal ( bytes, raw, 5 ), "a file asked for beforehand is read as it is" );
	report.expect ( play::perusing_read ( all, none, false, size ) != nullptr && size == 0, "an empty file is there, with nothing in it" );
	report.expect ( !play::perusing_read ( all, stock::path_join ( root, "lost.txt" ), false, size ) && size == 0, "a file that is not there is nothing" );
	os::file_save ( story, "twice", 5 );
	report.expect ( play::perusing_read ( all, story, false, size ) == words && size == 4, "a file is read from disk once" );
	report.expect ( play::perusing_forget ( all, story ) && !play::perusing_forget ( all, story ) && stock::equal ( reinterpret_cast < const char* > ( words ), "once" ), "until it is let go, and what was given stays for the rest of the tick" );
	words = play::perusing_read ( all, story, false, size );
	report.expect ( words && size == 5 && stock::equal ( reinterpret_cast < const char* > ( words ), "twice" ), "then it is read again" );
	play::perusing_sweep ( all );
	report.expect ( all.gone.empty ( ) && all.files.count ( ) == 4, "and the old one is freed" );
	content::holding_stop ( );
	os::folder_remove_tree ( root );

}

void tests::perusing_reaches_game_code_and_ships ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "perusing_reaches_game_code_and_ships", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "data" ) );
	build_write ( module, "game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] reader { int32_t size = 0; int32_t first = 0; int32_t lost = 0; int32_t ready = 0; };\n"
		"}\n" );
	build_write ( module, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void read_story ( lathe::query < reader& > readers, lathe::assets files ) {\n"
		"\tlathe::asset story = files.find ( \"data/story.txt\" );\n"
		"\tlathe::file_data words = files.read ( story );\n"
		"\tfor ( auto [ one ] : readers ) {\n"
		"\t\tone.size = static_cast < int32_t > ( words.size );\n"
		"\t\tone.first = words.text ( ) [ 0 ];\n"
		"\t\tone.lost = files.read ( files.find ( \"data/lost.txt\" ) ).valid ( ) ? 1 : 0;\n"
		"\t}\n"
		"}\n"
		"}\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 game::reader.size 0\n" );
	build_write ( root, "data/story.txt", "Once upon a time" );
	build_write ( root, "data/draft.txt", "not named anywhere" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Story" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Story" );
	asked.build = stock::path_join ( root, "objects" );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );

	if ( report.expect ( shipped, said.get ( ) ) ) {

		ship::player_state played;
		bool opened = ship::player_open ( played, made.game, why );
		stock::text beside = stock::path_parent ( made.game );

		if ( report.expect ( opened, opened ? "the shipped game opens" : why.get ( ) ) ) {

			world::entity reader = world::scenes_find ( *played.play.in, 7 );
			int32_t type = world::types_find ( played.play.in->types, "game::reader" );
			int32_t counts [ 3 ] = { };

			ship::player_ticks ( played, 1, nullptr );
			stock::bytes_copy ( counts, world::world_read ( *played.play.in, reader, type ), 12 );
			report.expect ( counts [ 0 ] == 16 && counts [ 1 ] == 'O' && counts [ 2 ] == 0, "game code reads a text file out of the pack" );
			report.expect ( content::mounting_exists ( stock::path_join ( beside, "data/story.txt" ) ) && !content::mounting_exists ( stock::path_join ( beside, "data/draft.txt" ) ), "which ships because the code names it" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::perusing_tests ( suite& into ) {

	into.add ( "perusing_reads_any_file", perusing_reads_any_file );
	into.add ( "perusing_reaches_game_code_and_ships", perusing_reaches_game_code_and_ships );

}