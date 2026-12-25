#include "tests/speaking_tests/speaking_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "content/speaking/speaking.h"
#include "gui/languages/strings/strings.h"
#include "image/picture/picture.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/interface/interface.h"
#include "play/session/session.h"
#include "ship/bundle/bundle.h"
#include "sound/formats/wav/wav.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

void tests::speaking_tone ( const stock::text& path, int32_t frames ) {

	sound::clip tone;
	stock::list < uint8_t > bytes;

	tone.make ( 1, HEARING_RATE, frames );
	sound::wav_write ( tone, sound::wav_kind::FLOAT_32, bytes );
	os::folder_ready ( stock::path_parent ( path ) );
	os::file_replace ( path, bytes.data ( ), bytes.count ( ) );

}

void tests::speaking_finds_files_by_language ( check& report ) {

	content::spoken_files files;
	stock::text root;
	stock::text sign = stock::text ( "art/sign.png" );
	stock::text door = stock::text ( "art/door.png" );

	if ( !report.expect ( os::folder_temp_make ( "lathe-speaking", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	build_write ( root, "strings/pt/art/sign.png", "one" );
	build_write ( root, "strings/pt/art/door.png", "two" );
	build_write ( root, "strings/pt-BR/art/sign.png", "three" );

	stock::text strings = stock::path_normalize ( stock::path_join ( root, "strings" ) );

	report.expect ( content::speaking_look ( files, root, stock::text ( "strings" ), stock::text ( "pt-BR" ) ), "a new language is looked up" );
	report.expect ( !content::speaking_look ( files, root, stock::text ( "strings" ), stock::text ( "pt-BR" ) ), "and only once" );
	report.expect ( content::speaking_place ( files, sign ) == stock::path_join ( strings, "pt-BR/art/sign.png" ), "a file of the language itself comes first" );
	report.expect ( content::speaking_place ( files, door ) == stock::path_join ( strings, "pt/art/door.png" ), "then one of the language without its country" );
	report.expect ( content::speaking_place ( files, stock::text ( "art/wall.png" ) ) == "art/wall.png", "and a file no language has stays the game's own" );

	uint32_t before = files.version;

	report.expect ( content::speaking_look ( files, stock::path_join ( root, "project" ), stock::text ( "../strings" ), stock::text ( "pt" ) ) && files.version != before, "another language makes a new version" );
	report.expect ( content::speaking_place ( files, sign ) == stock::path_join ( strings, "pt/art/sign.png" ), "a text folder above the project's is found too" );
	content::speaking_look ( files, root, stock::text ( "strings" ), stock::text ( "fr" ) );
	report.expect ( content::speaking_place ( files, sign ) == sign, "a language without a folder uses the game's own files" );
	content::speaking_look ( files, root, stock::text ( ), stock::text ( "pt" ) );
	report.expect ( content::speaking_place ( files, sign ) == sign, "and so does a game without texts" );
	os::folder_remove_tree ( root );

}

void tests::speaking_changes_a_sound ( check& report ) {

	play::play_state play;
	stock::text root;
	stock::text hello = stock::text ( "sounds/hello.wav" );
	stock::text bell = stock::text ( "sounds/bell.wav" );

	if ( !report.expect ( os::folder_temp_make ( "lathe-speaking", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	build_write ( root, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring go \"Go\"\n" );
	build_write ( root, "strings/fr.strings", "lathe strings 1\nlanguage fr \"French\"\nstring go \"Allez\"\n" );
	speaking_tone ( stock::path_join ( root, hello ), 100 );
	speaking_tone ( stock::path_join ( root, bell ), 300 );
	speaking_tone ( stock::path_join ( root, "strings/fr/sounds/hello.wav" ), 200 );
	play.hearing.root = root;
	play::interface_strings_load ( play.stage, root, stock::text ( "strings" ), stock::text ( "en" ) );
	play::play_speak ( play );

	const sound::clip* first = play::hearing_clip_of ( play.hearing, hello, true );
	const sound::clip* ring = play::hearing_clip_of ( play.hearing, bell, true );

	report.expect ( first && first->frames == 100 && ring && ring->frames == 300, "in English both sounds are the game's own" );
	report.expect ( gui::strings_pick ( play.stage.languages, "fr" ), "the game is switched to French" );
	play::play_speak ( play );

	const sound::clip* second = play::hearing_clip_of ( play.hearing, hello, true );

	report.expect ( second && second->frames == 200, "the line is now the French one" );
	report.expect ( play::hearing_clip_of ( play.hearing, bell, true ) == ring, "and a sound every language shares is not read again" );
	gui::strings_pick ( play.stage.languages, "en" );
	play::play_speak ( play );

	const sound::clip* third = play::hearing_clip_of ( play.hearing, hello, true );

	report.expect ( third && third->frames == 100, "switching back brings the first one back" );
	os::folder_remove_tree ( root );

}

bool tests::speaking_sign ( const stock::text& path, uint8_t red, uint8_t green ) {

	image::picture made;
	stock::list < uint8_t > encoded;

	made.create ( 16, 16, image::layout::RGBA8 );

	for ( int64_t i = 0; i < made.bytes ( ); i += 4 ) {

		made.pixels [ i ] = red;
		made.pixels [ i + 1 ] = green;
		made.pixels [ i + 2 ] = 0;
		made.pixels [ i + 3 ] = 255;

	}

	return os::folder_ready ( stock::path_parent ( path ) ) && image::png_write ( made, encoded ) && os::file_replace ( path, encoded.data ( ), encoded.count ( ) ) == os::file_error::NONE;

}

void tests::speaking_middle ( const stock::text& path, uint8_t* color ) {

	stock::list < uint8_t > bytes;
	image::picture back;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE || image::png_read ( bytes.data ( ), bytes.count ( ), back ) != image::status::OK )
		return;

	const uint8_t* middle = back.pixels + ( back.height / 2 * back.width + back.width / 2 ) * image::layout_channels ( back.form );

	color [ 0 ] = middle [ 0 ];
	color [ 1 ] = middle [ 1 ];

}

void tests::speaking_changes_a_picture ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	play::play_state play;
	stock::list < code::module_entry > modules;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-speaking", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	build_write ( root, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring go \"Go\"\n" );
	build_write ( root, "strings/fr.strings", "lathe strings 1\nlanguage fr \"French\"\nstring go \"Allez\"\n" );
	report.expect ( speaking_sign ( stock::path_join ( root, "art/sign.png" ), 255, 0 ) && speaking_sign ( stock::path_join ( root, "strings/fr/art/sign.png" ), 0, 255 ), "a red sign and a green French one are written" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	game.folder = root;
	game.file = stock::path_join ( root, "game.lathe" );
	game.strings = stock::text ( "strings" );
	game.language = stock::text ( "en" );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;
	at.game = &game;

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, one, "scale.value", "1 1 1" );
	workshop::journal_set ( bench.doc, one, "sprite_2d.picture", "\"art/sign.png\"" );
	workshop::journal_set ( bench.doc, one, "sprite_2d.size", "4 4" );
	report.expect ( workshop::actions_command ( registry, at, "play_start paused=true" ).fine, "the game starts" );

	const char* codes [ 3 ] = { "en", "fr", "en" };

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::writer line;
		stock::text path = stock::path_join ( root, "shot.png" );
		uint8_t color [ 2 ] = { };

		line.add ( "game_language language=" ).add ( codes [ i ] );
		report.expect ( workshop::actions_command ( registry, at, line.get ( ) ).fine, codes [ i ] );
		line.clear ( );
		line.add ( "play_picture out=\"" ).add ( path ).add ( "\" width=64 height=64" );

		workshop::action_result taken = workshop::actions_command ( registry, at, line.get ( ) );

		report.expect ( taken.fine, taken.message.get ( ) );
		speaking_middle ( path, color );
		report.expect ( i == 1 ? color [ 0 ] < 40 && color [ 1 ] > 200 : color [ 0 ] > 200 && color [ 1 ] < 40, i == 1 ? "in French the sign is the green one" : "in English it is the red one" );

	}

	workshop::actions_command ( registry, at, "play_stop" );
	os::folder_remove_tree ( root );

}

void tests::speaking_files_are_shipped ( check& report ) {

	ship::ship_request asked;
	ship::ship_result result;
	ship::game_manifest game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-speaking", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	build_write ( root, "strings/fr.strings", "lathe strings 1\nlanguage fr \"French\"\nstring go \"Allez\"\n" );
	build_write ( root, "strings/fr/sounds/street/hello.wav", "one" );
	build_write ( root, "strings/notes/todo.txt", "two" );
	asked.strings = stock::path_join ( root, "strings" );
	asked.out = stock::path_join ( root, "out" );

	stock::text out = stock::path_join ( asked.out, stock::text ( BUNDLE_STRINGS ) );

	report.expect ( ship::ship_strings ( asked, game, result ), result.problem.get ( ) );
	report.expect ( os::file_exists ( stock::path_join ( out, "fr.strings" ) ) && os::file_exists ( stock::path_join ( out, "fr/sounds/street/hello.wav" ) ), "a language's own files go beside its texts" );
	report.expect ( !os::file_is_folder ( stock::path_join ( out, "notes" ) ), "and a folder that is no language's stays out" );
	os::folder_remove_tree ( root );

}

void tests::speaking_tests ( suite& into ) {

	into.add ( "speaking_finds_files_by_language", speaking_finds_files_by_language );
	into.add ( "speaking_changes_a_sound", speaking_changes_a_sound );
	into.add ( "speaking_changes_a_picture", speaking_changes_a_picture );
	into.add ( "speaking_files_are_shipped", speaking_files_are_shipped );

}