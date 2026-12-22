#include "tests/level_tests/level_tests.h"
#include "match/levels/levels.h"
#include "net/sessions/fetching/fetching.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/binary/binary.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::level_bench::open ( check& report ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-level", root ) == os::file_error::NONE, "a temporary folder is made" ) || !at.open ( report ) )
		return false;

	at.game.given = &root;
	at.game.load = level_load;
	at.game.game.root = root;

	return true;

}

tests::level_bench::~level_bench ( ) {

	match::online_drop ( at.game, 0 );
	os::folder_remove_tree ( root );

}

void tests::level_bench::ask ( lathe::online_act act, const stock::text& address, const char* level ) {

	lathe::online_request asking;

	asking.act = act;
	asking.address = address.get ( );
	asking.port = 0;
	asking.only_here = true;
	asking.level = level;
	match::online_hear ( &at.game, asking );

}

lathe::network tests::level_bench::network ( ) const {

	lathe::network told;

	if ( at.alone.in )
		stock::bytes_copy ( &told, world::resource_read ( *at.alone.in, at.alone.in->types.network ), sizeof ( told ) );

	return told;

}

bool tests::level_load ( void* given, const stock::text& scene, stock::list < uint8_t >& world, stock::text& why ) {

	stock::list < uint8_t > bytes;
	world::world authored;
	world::scene_set set;

	world::world_start ( authored );
	world::scenes_start ( set, 1 );

	if ( os::file_load ( stock::path_join ( *static_cast < const stock::text* > ( given ), scene ), bytes ) != os::file_error::NONE || world::scenes_load ( authored, set, scene.get ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) == SCENE_NONE )
		return false;

	world::binary_write ( authored, world );

	return true;

}

bool tests::level_write ( const stock::text& root, const char* path, const stock::list < uint8_t >& bytes ) {

	stock::text full = stock::path_join ( root, stock::text ( path ) );

	return os::folder_ready ( stock::path_parent ( full ) ) && os::file_save ( full, bytes ) == os::file_error::NONE;

}

void tests::level_arena ( const stock::text& root ) {

	const char* scene = "lathe scene 1\n@7 entity\n@7 position.value 3.0 0.0 0.0\n";
	stock::random_state random = stock::random_seeded ( 5 );
	stock::list < uint8_t > bytes;

	bytes.add ( reinterpret_cast < const uint8_t* > ( scene ), stock::length ( scene ) );
	level_write ( root, "levels/arena/arena.scene", bytes );
	bytes.clear ( );
	level_write ( root, "levels/arena/empty.png", bytes );

	for ( int32_t i = 0; i < LEVEL_TEST_BLOB; i++ )
		bytes.push ( static_cast < uint8_t > ( stock::random_below ( random, 256 ) ) );

	level_write ( root, "levels/arena/models/tower.glb", bytes );
	level_write ( root, "levels/arena/run.exe", bytes );

}

void tests::a_level_the_player_lacks_is_fetched_and_played ( check& report ) {

	level_bench host;
	level_bench guest;
	online_bench* both [ 2 ] = { &host.at, &guest.at };
	int64_t now = 1000000000ll;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	level_arena ( host.root );
	host.ask ( lathe::online_act::HOST, stock::text ( ), "arena" );
	online_steps ( both, 2, now, 50 );

	if ( !report.expect ( host.at.game.playing, host.at.game.problem.empty ( ) ? "a level in the game's levels folder is hosted by its name" : host.at.game.problem.get ( ) ) )
		return;

	guest.ask ( lathe::online_act::JOIN, host.at.door ( ), nullptr );
	online_steps ( both, 2, now, 100 );

	lathe::network told = guest.network ( );
	stock::text folder = stock::path_join ( guest.root, "levels" );

	report.expect ( !guest.at.game.player && told.ended == lathe::NETWORK_END_LEVEL && told.level_files == 3 && told.level_bytes == LEVEL_TEST_BLOB + LEVEL_TEST_SCENE, stock::writer ( ).add ( "a player without the level is told what it takes: " ).number ( told.level_files ).add ( " files, " ).number ( told.level_bytes ).add ( " bytes" ).get ( ) );
	report.expect ( !os::file_exists ( folder ), "and nothing is written before the player agrees" );
	guest.ask ( lathe::online_act::FETCH, stock::text ( ), nullptr );

	int64_t from = now;
	bool halfway = false;

	while ( now - from < 20000000000ll && !guest.at.game.playing && ( guest.at.game.fetch || guest.at.game.player || now == from ) ) {

		online_steps ( both, 2, now, 1 );
		told = guest.network ( );
		halfway = halfway || ( told.joining && told.level_got > 0 && told.level_got < told.level_bytes );

	}

	if ( !report.expect ( guest.at.game.playing, guest.at.game.problem.empty ( ) ? "once asked the level is fetched and joined" : guest.at.game.problem.get ( ) ) )
		return;

	stock::list < uint8_t > sent;
	stock::list < uint8_t > got;

	os::file_load ( stock::path_join ( host.root, "levels/arena/models/tower.glb" ), sent );
	os::file_load ( stock::path_join ( guest.root, "levels/arena/models/tower.glb" ), got );
	report.expect ( halfway, stock::writer ( ).add ( "the game is told how far it is on the way, " ).fixed ( ( now - from ) / 1.0e9, 1 ).add ( " s" ).get ( ) );
	report.expect ( got.count ( ) == LEVEL_TEST_BLOB && stock::bytes_equal ( got.data ( ), sent.data ( ), got.count ( ) ) && os::file_exists ( stock::path_join ( guest.root, "levels/arena/empty.png" ) ), "every file is the server's, byte for byte" );
	report.expect ( !os::file_exists ( stock::path_join ( guest.root, "levels/arena/run.exe" ) ), "and a program in the folder is not part of the level" );
	report.expect ( host.at.game.served->server.level_sent == LEVEL_TEST_BLOB + LEVEL_TEST_SCENE, "nothing is sent twice" );
	guest.ask ( lathe::online_act::LEAVE, stock::text ( ), nullptr );
	online_steps ( both, 2, now, 50 );
	guest.ask ( lathe::online_act::JOIN, host.at.door ( ), nullptr );
	online_steps ( both, 2, now, 150 );
	report.expect ( guest.at.game.playing && host.at.game.served->server.level_sent == LEVEL_TEST_BLOB + LEVEL_TEST_SCENE, "the next time the player joins without being asked" );
	got.clear ( );
	level_write ( guest.root, "levels/arena/empty.png", sent );
	guest.ask ( lathe::online_act::JOIN, host.at.door ( ), nullptr );
	online_steps ( both, 2, now, 150 );
	told = guest.network ( );
	report.expect ( told.ended == lathe::NETWORK_END_LEVEL && told.level_files == 1 && told.level_bytes == 0, "when one fetched file has changed, only that one is asked for" );

}

void tests::a_level_that_differs_from_the_games_own_is_refused ( check& report ) {

	level_bench host;
	level_bench guest;
	online_bench* both [ 2 ] = { &host.at, &guest.at };
	int64_t now = 1000000000ll;
	stock::list < uint8_t > own;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	own.fill ( 10, 7 );
	level_arena ( host.root );
	level_arena ( guest.root );
	level_write ( guest.root, "levels/arena/models/tower.glb", own );
	host.ask ( lathe::online_act::HOST, stock::text ( ), "arena" );
	online_steps ( both, 2, now, 50 );
	guest.ask ( lathe::online_act::JOIN, host.at.door ( ), nullptr );
	online_steps ( both, 2, now, 100 );
	report.expect ( guest.network ( ).ended == lathe::NETWORK_END_FAILED && guest.at.game.problem == "the server's level arena is not the same as this game's own", guest.at.game.problem.get ( ) );
	guest.ask ( lathe::online_act::FETCH, stock::text ( ), nullptr );
	online_steps ( both, 2, now, 100 );
	own.clear ( );
	os::file_load ( stock::path_join ( guest.root, "levels/arena/models/tower.glb" ), own );
	report.same ( own.count ( ), 10, "asking to fetch it all the same leaves the game's own file as it was" );
	host.ask ( lathe::online_act::HOST, stock::text ( ), "nowhere" );
	online_steps ( both, 2, now, 5 );
	report.expect ( host.at.game.problem == stock::writer ( ).add ( "there is no level nowhere in " ).add ( host.root ).add ( "/levels/" ).take ( ), host.at.game.problem.get ( ) );

}

void tests::a_level_cannot_name_files_outside_its_folder ( check& report ) {

	const char* bad [ 17 ] = {
		"levels/arena/../../game.dll", "levels/arena/..", "levels/arena/", "levels/arena//a.png", "levels/other/a.png", "/levels/arena/a.png", "C:/levels/arena/a.png", "levels/arena/a.png:hidden", "levels/arena/a\\..\\b.png", "levels/arena/con", "levels/arena/NUL.png", "levels/arena/com1.png",
		"levels/arena/lpt9", "levels/arena/a.png.", "levels/arena/a.png ", "levels/arena/con .png", "levels/arena/.hidden"
	};
	const char* fine [ 5 ] = { "levels/arena/a.png", "levels/arena/deep/er/b-1_2 c.glb", "levels/arena/console.png", "levels/arena/com10.png", "levels/arena/a..b.png" };
	stock::text name ( "arena" );

	for ( const char* one : bad )
		report.expect ( !net::levels_path_fine ( name, stock::text ( one ) ), one );

	for ( const char* one : fine )
		report.expect ( net::levels_path_fine ( name, stock::text ( one ) ), one );

	report.expect ( !net::levels_name_fine ( stock::text ( ".." ) ) && !net::levels_name_fine ( stock::text ( "a/b" ) ) && !net::levels_name_fine ( stock::text ( ) ) && net::levels_name_fine ( stock::text ( "Old Town 2" ) ), "a level's name is one plain word or several" );
	const char* animated [ ] = { "levels/arena/hero.machine", "levels/arena/hero.ragdoll", "levels/arena/hero.rig", "levels/arena/hero.rove", "levels/arena/hero.stances", "levels/arena/hero.body", "levels/arena/hero.motions" };

	for ( const char* one : animated )
		report.expect ( match::level_carries ( stock::text ( one ) ), one );

	report.expect ( !match::level_carries ( stock::text ( "levels/arena/game.dll" ) ) && !match::level_carries ( stock::text ( "levels/arena/start.bat" ) ) && match::level_carries ( stock::text ( "levels/arena/arena.scene" ) ), "only scenes and content are carried" );

}

void tests::damaged_level_messages_do_no_harm ( check& report ) {

	net::level_pack pack;
	net::level_pack got;
	stock::pack_writer whole;
	stock::text why;
	stock::random_state random = stock::random_seeded ( 31 );

	pack.name = stock::text ( "arena" );
	pack.files.resize ( 3 );
	pack.files [ 0 ].path = stock::text ( "levels/arena/arena.scene" );
	pack.files [ 0 ].size = 20000;
	pack.files [ 1 ].path = stock::text ( "levels/arena/a.png" );
	pack.files [ 1 ].size = LEVELS_PIECE;
	pack.files [ 2 ].path = stock::text ( "levels/arena/b.png" );

	if ( !report.expect ( net::levels_seal ( pack, why ), why.get ( ) ) )
		return;

	net::levels_write ( pack, whole );

	stock::pack_reader reader ( whole.bytes.data ( ), whole.bytes.count ( ) );

	report.expect ( net::levels_read ( reader, got ) && stock::bytes_equal ( got.hash, pack.hash, SHA256_SIZE ) && got.files.count ( ) == 3, "a level's list arrives with the same name by hash" );

	int32_t taken = 0;

	for ( int32_t cut = 0; cut < whole.bytes.count ( ); cut++ ) {

		stock::pack_reader short_one ( whole.bytes.data ( ), cut );

		taken += net::levels_read ( short_one, got ) ? 1 : 0;

	}

	report.same ( taken, 0, "a list cut short anywhere is refused" );
	taken = 0;

	for ( int32_t i = 0; i < 20000; i++ ) {

		stock::list < uint8_t > bad = whole.bytes;

		bad [ static_cast < int32_t > ( stock::random_below ( random, bad.count ( ) ) ) ] ^= static_cast < uint8_t > ( 1 + stock::random_below ( random, 255 ) );

		stock::pack_reader damaged ( bad.data ( ), bad.count ( ) );

		taken += net::levels_read ( damaged, got ) && stock::bytes_equal ( got.hash, pack.hash, SHA256_SIZE ) ? 1 : 0;

	}

	report.same ( taken, 0, "a changed list never passes for the one that was offered" );

	const net::level_place places [ 6 ] = { { 0, 0 }, { 0, LEVELS_PIECE }, { 1, 0 }, { 0, LEVELS_PIECE * 2 }, { 1, LEVELS_PIECE }, { 2, 0 } };

	for ( int32_t i = 0; i < 6; i++ ) {

		stock::pack_writer asking;
		net::level_place where;

		net::levels_ask_write ( places [ i ], asking );

		stock::pack_reader asked ( asking.bytes.data ( ), asking.bytes.count ( ) );

		report.expect ( net::levels_ask_read ( asked, pack, where ) == ( i < 3 ), stock::writer ( ).add ( i < 3 ? "a piece of a file is asked for: " : "nothing past the end of a file is: " ).number ( i ).get ( ) );

	}

	report.expect ( net::levels_piece_size ( pack, places [ 0 ] ) == 16384 && net::levels_piece_size ( pack, places [ 1 ] ) == 3616, "20000 bytes go as 16384 and 3616" );

	stock::text folder;
	net::level_fetch from;

	if ( !report.expect ( os::folder_temp_make ( "lathe-level", folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::list < uint8_t > wrong;
	stock::pack_writer piece;

	wrong.fill ( LEVELS_PIECE, 9 );
	from.wanted = pack;
	from.root = folder;
	from.missing.push ( 1 );
	from.asked = LEVELS_PIECE;
	from.state = net::fetch_state::FETCHING;
	net::levels_piece_write ( { 1, 0 }, wrong.data ( ), wrong.count ( ), piece );
	net::fetching_message ( from, piece.bytes );
	report.expect ( from.state == net::fetch_state::FAILED && from.problem == "levels/arena/a.png arrived damaged" && !os::file_exists ( stock::path_join ( folder, "levels/arena/a.png" ) ), "a file whose hash is not the one named is thrown away before it is written" );
	os::folder_remove_tree ( folder );

}

void tests::level_tests ( suite& into ) {

	into.add ( "a_level_the_player_lacks_is_fetched_and_played", a_level_the_player_lacks_is_fetched_and_played );
	into.add ( "a_level_that_differs_from_the_games_own_is_refused", a_level_that_differs_from_the_games_own_is_refused );
	into.add ( "a_level_cannot_name_files_outside_its_folder", a_level_cannot_name_files_outside_its_folder );
	into.add ( "damaged_level_messages_do_no_harm", damaged_level_messages_do_no_harm );

}