#include "tests/inlaying_tests/inlaying_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/ship_tests/ship_tests.h"
#include "code/loader/load/load.h"
#include "ship/bundle/bundle.h"
#include "ship/inlaying/inlaying.h"
#include "ship/player/player.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/inside/inside.h"
#include "os/process/machine/machine.h"
#include "os/process/spawn/spawn.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::inlaying_module ( check& report, const char* name, const char* code, stock::text& root, stock::text& library ) {

	code::toolset tools;
	code::build_request asked;
	code::build_result made;

	if ( !driver_prepare ( name, tools, asked.sdk, root ) )
		return false;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", code );
	asked.name = stock::text ( "game" );
	asked.folder = stock::path_join ( root, "objects" );
	asked.optimize = true;
	asked.debug_info = false;

	bool built = code::build_gather_folder ( module, asked ) && code::build_module ( tools, asked, made );
	stock::writer said;

	code::problems_write ( made.report, said );
	library = made.library;

	if ( report.expect ( built, built ? "the module builds" : said.get ( ) ) )
		return true;

	os::folder_remove_tree ( root );

	return false;

}

void tests::inlaying_puts_code_into_the_program ( check& report ) {

	stock::text root;
	stock::text library;
	stock::text self;
	stock::text why;

	if ( !inlaying_module ( report, "inlaying_puts_code_into_the_program", driver_code ( false ), root, library ) )
		return;

	stock::text game = stock::path_join ( root, stock::writer ( ).add ( "Joined" ).add ( os::program_suffix ( ) ).take ( ) );
	bool ready = os::program_path ( self ) == os::file_error::NONE && os::file_copy ( self, game, true ) == os::file_error::NONE;
	bool joined = ready && ship::inlay_file ( game, library, why );

	report.expect ( joined, why.empty ( ) ? "the code goes into a copy of the program" : why.get ( ) );
	os::file_remove ( library );

	{

		code::loaded_module held;
		bool found = joined && code::load_in_place ( game, held, why );

		report.expect ( found && held.entry, found ? "its entry is found in the program" : why.get ( ) );

	}

	os::spawn_settings settings;
	os::process child;

	settings.program = game;
	settings.folder = root;
	settings.arguments.push ( stock::text ( "--version" ) );

	bool ran = joined && child.start ( settings ) && child.wait ( INLAYING_WAIT ) && child.exit_code ( ) == 0;

	report.expect ( ran, ran ? "and the program still runs" : child.output_text ( ).get ( ) );
	child.close ( );
	os::folder_remove_tree ( root );

}

void tests::inlaying_moves_every_address ( check& report ) {

	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"constinit double slow = 1.0;\n"
		"constinit double fast = 3.0;\n"
		"constinit double* paces [ 4 ] = { &slow, &fast, &slow, &fast };\n"
		"[[lathe::system ( tick )]]\n"
		"void move ( lathe::query < lathe::position&, const mover& > things, const lathe::tick& now ) {\n"
		"\tfor ( auto [ at, how ] : things )\n"
		"\t\tat.value.x += *paces [ how.lane & 3 ] * now.step;\n"
		"\tpaces [ 2 ] = &slow;\n"
		"}\n"
		"}\n";
	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "inlaying_moves_every_address", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", code );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 0.0 0.0 0.0\n@7 game::mover.lane 1\n@8 entity\n@8 position.value 0.0 0.0 0.0\n@8 game::mover.lane 2\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Paces" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.out = stock::path_join ( root, "Paces" );
	asked.build = stock::path_join ( root, "objects" );

	bool shipped = ship::ship_make ( asked, tools, made );
	stock::writer said;

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );
	report.expect ( shipped && made.apart.empty ( ), shipped ? made.apart.get ( ) : said.get ( ) );

	if ( shipped ) {

		ship::player_state played;
		bool opened = ship::player_open ( played, made.game, why ) && ship::player_ticks ( played, BUNDLE_CHECK_TICKS, nullptr );
		double quick = opened ? ship_mover_x ( played, 7 ) : 0.0;
		double calm = opened ? ship_mover_x ( played, 8 ) : 0.0;

		report.expect ( quick > 2.999 && quick < 3.001 && calm > 0.999 && calm < 1.001, opened ? "a table of pointers leads to the numbers it names" : why.get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::inlaying_says_what_it_cannot_join ( check& report ) {

	stock::text root;
	stock::text library;
	stock::text self;
	stock::text why;
	stock::list < uint8_t > program;
	stock::list < uint8_t > module;

	if ( !inlaying_module ( report, "inlaying_says_what_it_cannot_join", driver_code ( false ), root, library ) )
		return;

	bool ready = os::program_path ( self ) == os::file_error::NONE && os::file_load ( self, program ) == os::file_error::NONE && os::file_load ( library, module ) == os::file_error::NONE;

	os::folder_remove_tree ( root );

	if ( !report.expect ( ready, "the program and the module can be read" ) )
		return;

	stock::list < uint8_t > words;
	stock::list < uint8_t > into = program;

	words.fill ( 200, 'a' );
	report.expect ( !ship::inlay_program ( into, words, why ) && !why.empty ( ) && into.count ( ) == program.count ( ), "a file that is not code is refused and the program is left alone" );

	if ( os::system_now ( ) != os::system_kind::WINDOWS ) {

		report.expect ( ship::inlay_program ( into, module, why ), why.get ( ) );

		int32_t size = into.count ( );

		report.expect ( ship::inlay_program ( into, module, why ) && into.count ( ) == size, "joining again replaces the code that was there" );

		return;

	}

	report.expect ( ship::inlay_program ( into, module, why ), why.get ( ) );
	report.expect ( !ship::inlay_program ( into, module, why ) && why == "the program already holds a game's code", why.get ( ) );

	ship::pe_layout from;
	uint32_t tables [ 3 ] = { INLAY_IMPORTS, INLAY_THREAD_VARIABLES, INLAY_UNWINDING };
	const char* reasons [ 3 ] = { "the game's code uses other libraries", "the game's code has thread_local variables", "the game's code has an unwind table" };

	ship::stamping_layout ( module, from );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < uint8_t > other = module;

		into = program;
		ship::stamping_put32 ( other, from.optional + 116 + tables [ i ] * 8, 20 );
		report.expect ( !ship::inlay_program ( into, other, why ) && why == reasons [ i ] && into.count ( ) == program.count ( ), why.get ( ) );

	}

}

void tests::inlaying_survives_damage ( check& report ) {

	stock::text root;
	stock::text library;
	stock::text self;
	stock::list < uint8_t > program;
	stock::list < uint8_t > module;

	if ( !inlaying_module ( report, "inlaying_survives_damage", driver_code ( false ), root, library ) )
		return;

	bool ready = os::program_path ( self ) == os::file_error::NONE && os::file_load ( self, program ) == os::file_error::NONE && os::file_load ( library, module ) == os::file_error::NONE;

	os::folder_remove_tree ( root );

	if ( !report.expect ( ready, "the program and the module can be read" ) )
		return;

	uint32_t seed = 9176;
	int32_t head = module.count ( ) < 1024 ? module.count ( ) : 1024;

	program.cut ( program.count ( ) < 65536 ? program.count ( ) : 65536 );

	for ( int32_t i = 0; i < 4000; i++ ) {

		stock::list < uint8_t > hurt = module;
		stock::list < uint8_t > into = module;
		stock::text why;

		seed = seed * 1664525u + 1013904223u;
		hurt [ static_cast < int32_t > ( ( seed >> 8 ) % static_cast < uint32_t > ( i % 2 == 0 ? head : hurt.count ( ) ) ) ] = static_cast < uint8_t > ( seed >> 24 );

		if ( i % 5 == 0 )
			hurt.cut ( static_cast < int32_t > ( ( seed >> 4 ) % static_cast < uint32_t > ( hurt.count ( ) ) ) );

		ship::inlay_program ( into, hurt, why );
		into = program;
		ship::inlay_program ( into, hurt, why );

	}

	os::inside_mark mark;
	uint8_t bytes [ 64 ] = { };

	report.expect ( !os::inside_read ( bytes, 64, mark ) && !os::inside_read ( bytes, 8, mark ), "a file without a mark holds nothing inside" );
	mark.name = INSIDE_NAME;
	mark.offset = 0x7FFFFFFFFFFFFFF0ll;
	mark.size = 0x7FFFFFFFFFFFFFF0ll;
	report.expect ( !os::inside_fits ( mark, 4096 ), "nor does one whose mark points outside it" );

}

void tests::inlaying_replaces_an_older_ship ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::text root;

	if ( !driver_prepare ( "inlaying_replaces_an_older_ship", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	stock::text beside = stock::writer ( ).add ( BUNDLE_MODULE ).add ( os::library_suffix ( ) ).take ( );

	os::folder_create ( module );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", driver_code ( false ) );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n@7 position.value 0.0 0.0 0.0\n@7 game::mover.speed 4\n" );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Mover" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.out = stock::path_join ( root, "Mover" );
	asked.build = stock::path_join ( root, "objects" );
	os::folder_ready ( asked.out );
	build_write ( asked.out, beside.get ( ), "someone else's file" );

	bool shipped = ship::ship_make ( asked, tools, made );

	report.expect ( shipped && os::file_exists ( stock::path_join ( asked.out, beside ) ), shipped ? "a file no ship made stays where it is" : made.problem.get ( ) );
	build_write ( asked.out, "Mover.game", stock::writer ( ).add ( "lathe game 1\nscene \"level.scene\"\nmodule \"" ).add ( beside ).add ( "\"\n" ).get ( ) );
	shipped = ship::ship_make ( asked, tools, made );
	report.expect ( shipped && !os::file_exists ( stock::path_join ( asked.out, beside ) ), shipped ? "the library of an older ship is taken away" : made.problem.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::inlaying_tests ( suite& into ) {

	into.add ( "inlaying_puts_code_into_the_program", inlaying_puts_code_into_the_program );
	into.add ( "inlaying_moves_every_address", inlaying_moves_every_address );
	into.add ( "inlaying_says_what_it_cannot_join", inlaying_says_what_it_cannot_join );
	into.add ( "inlaying_survives_damage", inlaying_survives_damage );
	into.add ( "inlaying_replaces_an_older_ship", inlaying_replaces_an_older_ship );

}