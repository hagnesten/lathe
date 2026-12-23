#include "tests/assets_tests/assets_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/content_tests/content_tests.h"
#include "content/ids/ids.h"
#include "content/kinds/kinds.h"
#include "content/naming/naming.h"
#include "world/assets/assets.h"
#include "world/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "content/sidecars/sidecars.h"
#include "content/database/database.h"
#include "content/importing/importing.h"
#include "workshop/actions/actions.h"
#include "workshop/imports/imports.h"
#include "workshop/listing/listing.h"
#include "workshop/project/project.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/models_tests/models_tests.h"
#include "workshop/shell/shell.h"
#include "gpu/frames/frames.h"
#include "gpu/resources/resources.h"
#include "os/time/clock/clock.h"
#include "graphics/meshes/meshes.h"
#include "image/png/png.h"
#include "image/picture/picture.h"
#include "os/files/watching/watching.h"
#include "os/random/entropy/entropy.h"
#include "os/window/dialogs/dialogs.h"
#include "os/windows/dialogs/dialogs.h"
#include "workshop/querying/querying.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::assets_bench ( stock::text& root, stock::text& game ) {

	if ( os::folder_temp_make ( "lathe-assets", root ) != os::file_error::NONE )
		return false;

	game = stock::path_normalize ( stock::path_join ( root, "Game" ) );

	const char* folders [ 7 ] = { "", "art", "sounds", "module", ".hidden", "build", "art/deep" };

	for ( const char* folder : folders )
		os::folder_create ( folder [ 0 ] ? stock::path_join ( game, folder ) : game );

	build_write ( game, "art/hero.png", "hero" );
	build_write ( game, "art/tiles.PNG", "tiles" );
	build_write ( game, "art/deep/coin.png", "coin" );
	build_write ( game, "sounds/jump.wav", "jump" );
	build_write ( game, "module/rules.cpp", "int rules;\n" );
	build_write ( game, ".hidden/secret.png", "kept out" );
	build_write ( game, "build/made.png", "kept out" );

	return true;

}

void tests::asset_ids_are_random_and_read_back ( check& report ) {

	uint8_t first [ 64 ] = { };
	uint8_t second [ 64 ] = { };
	bool differ = false;

	report.expect ( os::entropy_fill ( first, 64 ) && os::entropy_fill ( second, 64 ), "the system gives random bytes" );

	for ( int32_t i = 0; i < 64; i++ )
		differ = differ || first [ i ] != second [ i ];

	report.expect ( differ && os::entropy_fill ( first, 0 ) && !os::entropy_fill ( nullptr, 4 ), "two draws differ, an empty draw is fine and no buffer is refused" );

	content::asset_id a;
	content::asset_id b;
	content::asset_id back;

	content::ids_make ( a );
	content::ids_make ( b );

	stock::text written = content::ids_text ( a );

	report.expect ( !content::ids_empty ( a ) && !( a == b ) && written.size ( ) == IDS_LETTERS, "ids are 128 random bits written as 32 hex digits" );
	report.expect ( content::ids_read ( written.get ( ), written.size ( ), back ) && back == a, "and read back the same" );
	report.expect ( content::ids_text ( content::asset_id { 0x0123456789abcdefull, 0x1ull } ) == "0123456789abcdef0000000000000001", "the high word comes first with leading zeros kept" );
	report.expect ( !content::ids_read ( "0123", 4, back ) && !content::ids_read ( "0123456789abcdef000000000000000g", 32, back ) && !content::ids_read ( "00000000000000000000000000000000", 32, back ), "short text, a letter that is not hex and the empty id are refused" );

	content::asset_id mesh = content::ids_part ( a, stock::text ( "mesh Body" ) );

	report.expect ( mesh == content::ids_part ( a, stock::text ( "mesh Body" ) ) && !( mesh == content::ids_part ( a, stock::text ( "mesh Head" ) ) ) && !( mesh == content::ids_part ( b, stock::text ( "mesh Body" ) ) ), "a part's id comes from its file's id and its name, the same every time" );

}

void tests::asset_sidecars_round_trip_and_refuse_bad_text ( check& report ) {

	content::sidecar made;
	content::sidecar back;
	stock::text why;

	made.id = content::asset_id { 0xfeedfacecafebeefull, 0x0011223344556677ull };
	made.kind = content::asset_kind::PICTURE;
	content::sidecars_set ( made, "filter", "pixel" );
	content::sidecars_set ( made, "note", "a \"quoted\" word" );
	content::sidecars_set ( made, "filter", "smooth" );

	stock::text written = content::sidecars_text ( made );

	report.same ( written, "lathe asset 1\nid \"feedfacecafebeef0011223344556677\"\nkind picture\nsetting filter \"smooth\"\nsetting note \"a \\\"quoted\\\" word\"\n", "an asset file is lines: its id, kind and settings, a setting set twice kept once" );
	report.expect ( content::sidecars_parse ( written.get ( ), written.size ( ), back, why ) && back.id == made.id && back.kind == content::asset_kind::PICTURE && back.settings.count ( ) == 2, why.get ( ) );
	report.expect ( stock::text ( content::sidecars_setting ( back, "note", "" ) ) == "a \"quoted\" word" && stock::text ( content::sidecars_setting ( back, "gone", "fallback" ) ) == "fallback", "settings read back, and one that is not there gives the fallback" );

	const char* crlf = "lathe asset 1\r\nid \"feedfacecafebeef0011223344556677\"\r\nkind sound\r\n";

	report.expect ( content::sidecars_parse ( crlf, stock::length ( crlf ), back, why ) && back.kind == content::asset_kind::SOUND, "Windows line ends are read too" );

	const char* wrong [ 5 ] = { "", "lathe scene 1\nid \"feedfacecafebeef0011223344556677\"\n", "lathe asset 2\nid \"feedfacecafebeef0011223344556677\"\n", "lathe asset 1\nkind picture\n", "lathe asset 1\nid \"feed\"\n" };
	bool refused = true;

	for ( const char* one : wrong )
		refused = refused && !content::sidecars_parse ( one, stock::length ( one ), back, why ) && !why.empty ( );

	report.expect ( refused, "no header, another header or version, no id or a short id are refused with a reason" );
	report.expect ( content::sidecars_path ( stock::text ( "art/hero.png" ) ) == "art/hero.png.asset" && content::sidecars_is ( stock::text ( "art/hero.png.asset" ) ) && !content::sidecars_is ( stock::text ( ".asset" ) ) && content::sidecars_source ( stock::text ( "art/hero.png.asset" ) ) == "art/hero.png", "an asset file sits beside its file with .asset added" );

}

void tests::asset_kinds_come_from_endings ( check& report ) {

	const char* names [ 12 ] = { "a.png", "b.JPG", "c.jpeg", "d.tga", "e.bmp", "f.hdr", "g.gltf", "h.GLB", "i.wav", "j.ttf", "k.otf", "l.ttc" };
	content::asset_kind kinds [ 12 ] = { content::asset_kind::PICTURE, content::asset_kind::PICTURE, content::asset_kind::PICTURE, content::asset_kind::PICTURE, content::asset_kind::PICTURE, content::asset_kind::PICTURE, content::asset_kind::MODEL, content::asset_kind::MODEL, content::asset_kind::SOUND, content::asset_kind::FONT, content::asset_kind::FONT, content::asset_kind::FONT };
	bool fine = true;

	for ( int32_t i = 0; i < 12; i++ )
		fine = fine && content::kinds_of ( stock::text ( names [ i ] ) ) == kinds [ i ];

	report.expect ( fine, "pictures, models, sounds and fonts are known by their endings in any case" );
	report.expect ( content::kinds_of ( stock::text ( "rules.cpp" ) ) == content::asset_kind::NONE && content::kinds_of ( stock::text ( "hero.png.asset" ) ) == content::asset_kind::NONE && content::kinds_of ( stock::text ( "png" ) ) == content::asset_kind::NONE && content::kinds_of ( stock::text ( ".png" ) ) == content::asset_kind::NONE, "code, asset files and names with no ending are not assets" );
	report.expect ( content::kinds_of ( stock::text ( "a.machine" ) ) == content::asset_kind::MACHINE && content::kinds_of ( stock::text ( "b.Ragdoll" ) ) == content::asset_kind::RAGDOLL && content::kinds_of ( stock::text ( "c.rig" ) ) == content::asset_kind::RIG && content::kinds_of ( stock::text ( "d.rove" ) ) == content::asset_kind::ROVE && content::kinds_of ( stock::text ( "e.stances" ) ) == content::asset_kind::STANCES, "the files that animate a character are assets of their own kinds" );
	report.expect ( content::kinds_named ( "model", 5 ) == content::asset_kind::MODEL && content::kinds_named ( "rock", 4 ) == content::asset_kind::NONE && stock::text ( content::kinds_name ( content::asset_kind::FONT ) ) == "font", "kinds have names that read back" );

}

void tests::content_scan_keeps_asset_ids ( check& report ) {

	stock::text root;
	stock::text game;
	stock::text why;

	if ( !report.expect ( assets_bench ( root, game ), "a game folder is made to scan" ) )
		return;

	content::asset_database base;
	content::asset_scan scan;

	report.expect ( content::database_scan ( base, game, scan, why ) && scan.found == 4 && scan.made == 4 && base.records.count ( ) == 4, why.get ( ) );

	stock::text hero = stock::path_join ( game, "art/hero.png" );
	stock::text tiles = stock::path_join ( game, "art/tiles.PNG" );
	stock::text jump = stock::path_join ( game, "sounds/jump.wav" );

	report.expect ( os::file_exists ( content::sidecars_path ( hero ) ) && os::file_exists ( content::sidecars_path ( jump ) ) && os::file_exists ( content::sidecars_path ( stock::path_join ( game, "art/deep/coin.png" ) ) ), "every picture and sound gets an asset file" );
	report.expect ( !os::file_exists ( content::sidecars_path ( stock::path_join ( game, "module/rules.cpp" ) ) ) && !os::file_exists ( content::sidecars_path ( stock::path_join ( game, ".hidden/secret.png" ) ) ) && !os::file_exists ( content::sidecars_path ( stock::path_join ( game, "build/made.png" ) ) ), "but not code, hidden folders or the build folder" );

	const content::asset_record* found = content::database_at ( base, hero );

	if ( !report.expect ( found && found->kind == content::asset_kind::PICTURE, "the database finds an asset by its path" ) )
		return;

	content::asset_id hero_id = found->id;
	int64_t written = 0;
	int64_t later = 0;

	report.expect ( content::database_find ( base, hero_id ) == found, "and by its id" );
	os::file_modified ( content::sidecars_path ( hero ), written );
	report.expect ( content::database_scan ( base, game, scan, why ) && scan.found == 4 && scan.made == 0 && scan.renewed == 0 && scan.read == 0 && content::database_at ( base, hero )->id == hero_id, "a second scan opens and writes no asset file and keeps every id" );
	os::file_modified ( content::sidecars_path ( hero ), later );
	report.expect ( later == written, "the asset file is not touched" );

	os::folder_create ( stock::path_join ( game, "art/heroes" ) );
	os::file_rename ( hero, stock::path_join ( game, "art/heroes/hero.png" ) );

	report.expect ( content::database_scan ( base, game, scan, why ) && scan.adopted == 1 && scan.made == 0 && scan.dropped == 0, "a file moved without its asset file takes the one it left behind" );
	found = content::database_at ( base, stock::path_join ( game, "art/heroes/hero.png" ) );
	report.expect ( found && found->id == hero_id && !os::file_exists ( content::sidecars_path ( hero ) ), "so it keeps its id, and the left one is gone" );

	stock::text copy = stock::path_join ( game, "art/tiles copy.png" );
	content::asset_id tiles_id = content::database_at ( base, tiles )->id;

	os::file_copy ( tiles, copy );
	os::file_copy ( content::sidecars_path ( tiles ), content::sidecars_path ( copy ) );
	report.expect ( content::database_scan ( base, game, scan, why ) && scan.renewed == 1 && scan.found == 5, "a file copied with its asset file gets a new id" );
	report.expect ( content::database_at ( base, copy ) && content::database_at ( base, tiles ) && !( content::database_at ( base, copy )->id == content::database_at ( base, tiles )->id ) && content::database_at ( base, tiles )->id == tiles_id, "the first one by name keeps the old id" );

	os::file_remove ( jump );
	report.expect ( content::database_scan ( base, game, scan, why ) && scan.dropped == 1 && scan.found == 4 && !os::file_exists ( content::sidecars_path ( jump ) ), "an asset file whose file is gone is removed" );

	os::file_save ( content::sidecars_path ( tiles ), "lathe asset 1\nid \"nonsense\"\n", 28 );
	report.expect ( content::database_scan ( base, game, scan, why ) && scan.renewed == 1 && scan.problems.count ( ) == 1 && scan.problems [ 0 ].find ( "new id" ) >= 0, "a broken asset file is reported and given a new id" );

	content::sidecar fixed;

	report.expect ( content::sidecars_load ( tiles, fixed, why ) && fixed.kind == content::asset_kind::PICTURE && !content::ids_empty ( fixed.id ), "and written again whole" );
	report.expect ( !content::database_scan ( base, stock::path_join ( game, "gone" ), scan, why ) && !why.empty ( ), "a folder that is not there cannot be scanned" );
	os::folder_remove_tree ( root );

}

void tests::content_import_copies_files_with_their_asset_files ( check& report ) {

	stock::text root;
	stock::text game;
	stock::text why;

	if ( !report.expect ( assets_bench ( root, game ), "a game folder is made to import into" ) )
		return;

	stock::text outside = stock::path_join ( root, "Downloads" );
	stock::text art = stock::path_join ( game, "art" );

	os::folder_create ( outside );
	os::folder_create ( stock::path_join ( outside, "pack" ) );
	os::folder_create ( stock::path_join ( outside, "pack/.git" ) );
	build_write ( outside, "rock.png", "rock" );
	build_write ( outside, "hero.png", "another hero" );
	build_write ( outside, "notes.txt", "notes" );
	build_write ( outside, "pack/tree.glb", "tree" );
	build_write ( outside, "pack/.git/head.png", "kept out" );
	build_write ( outside, "pack/ROCK.png", "another rock" );

	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	files.push ( stock::path_join ( outside, "rock.png" ) );
	files.push ( stock::path_join ( outside, "hero.png" ) );
	files.push ( stock::path_join ( outside, "notes.txt" ) );
	files.push ( stock::path_join ( outside, "pack" ) );
	files.push ( stock::path_join ( outside, "gone.png" ) );
	files.push ( stock::path_join ( outside, "pack/ROCK.png" ) );

	int32_t fine = content::importing_files ( files, art, done );

	report.same ( fine, 6, "six files come in and the missing one does not" );
	report.expect ( os::file_exists ( stock::path_join ( art, "ROCK 2.png" ) ), "two files brought together whose names differ only in case both come in" );
	report.expect ( os::file_exists ( stock::path_join ( art, "rock.png" ) ) && os::file_exists ( content::sidecars_path ( stock::path_join ( art, "rock.png" ) ) ), "a picture is copied with an asset file beside it" );
	report.expect ( os::file_exists ( stock::path_join ( art, "hero 2.png" ) ) && os::file_exists ( content::sidecars_path ( stock::path_join ( art, "hero 2.png" ) ) ), "a taken name gets a number" );
	report.expect ( os::file_exists ( stock::path_join ( art, "notes.txt" ) ) && !os::file_exists ( content::sidecars_path ( stock::path_join ( art, "notes.txt" ) ) ), "a file that is not an asset is copied as it is" );
	report.expect ( os::file_exists ( stock::path_join ( art, "pack/tree.glb" ) ) && os::file_exists ( content::sidecars_path ( stock::path_join ( art, "pack/tree.glb" ) ) ) && !os::file_exists ( stock::path_join ( art, "pack/.git" ) ), "a folder comes in whole, hidden folders left out" );

	bool missing = false;

	for ( const content::import_result& one : done )
		missing = missing || ( !one.fine && one.why.find ( "does not exist" ) >= 0 );

	report.expect ( missing, "a file that is not there is reported" );

	content::sidecar carried;

	carried.id = content::asset_id { 0x1111111111111111ull, 0x2222222222222222ull };
	carried.kind = content::asset_kind::PICTURE;
	content::sidecars_set ( carried, "filter", "pixel" );
	content::sidecars_save ( stock::path_join ( outside, "rock.png" ), carried, why );
	files.clear ( );
	files.push ( stock::path_join ( outside, "rock.png" ) );
	files.push ( content::sidecars_path ( stock::path_join ( outside, "rock.png" ) ) );
	report.same ( content::importing_files ( files, stock::path_join ( game, "sounds" ), done ), 1, "a file brought with its asset file comes in once" );

	content::sidecar kept;

	report.expect ( content::sidecars_load ( stock::path_join ( game, "sounds/rock.png" ), kept, why ) && kept.id == carried.id && stock::text ( content::sidecars_setting ( kept, "filter", "" ) ) == "pixel", "and keeps its id and settings" );

	files.clear ( );
	files.push ( stock::path_join ( art, "hero.png" ) );
	report.expect ( content::importing_files ( files, art, done ) == 1 && done [ 0 ].to == stock::path_join ( art, "hero.png" ) && os::file_exists ( content::sidecars_path ( stock::path_join ( art, "hero.png" ) ) ) && !os::file_exists ( stock::path_join ( art, "hero 3.png" ) ), "a file already in the folder is not copied, only given its asset file" );

	files.clear ( );
	files.push ( art );
	report.expect ( content::importing_files ( files, stock::path_join ( art, "deep" ), done ) == 0 && !done [ 0 ].fine && done [ 0 ].why.find ( "holds the folder" ) >= 0, "a folder is not imported into itself" );
	os::folder_remove_tree ( root );

}

void tests::asset_sidecars_start_once ( check& report ) {

	content::sidecar first;
	content::sidecar second;
	stock::list < os::folder_entry > entries;
	stock::text root;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sidecars", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text source = stock::path_join ( root, "coin.wav" );

	content::ids_make ( first.id );
	content::ids_make ( second.id );
	first.kind = second.kind = content::asset_kind::SOUND;
	content::sidecars_set ( first, "gain", "-6" );

	content::asset_id kept = first.id;

	report.expect ( content::sidecars_start ( source, first, why ) && first.id == kept, "a file without an asset file gets one" );
	report.expect ( content::sidecars_start ( source, second, why ) && second.id == kept && stock::equal ( content::sidecars_setting ( second, "gain", "" ), "-6" ), "whoever comes second takes what is there and overwrites nothing" );
	report.expect ( os::folder_list ( root, entries ) == os::file_error::NONE && entries.count ( ) == 1, "and nothing else is left behind" );
	os::folder_remove_tree ( root );

}

void tests::content_import_action_brings_files_into_the_game ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	stock::text outside = stock::path_join ( root, "Elsewhere" );
	workshop::action_registry registry;
	workshop::action_context at;
	stock::text shown;

	os::folder_create ( outside );
	build_write ( outside, "coin.png", "coin" );
	build_write ( outside, "theme.wav", "theme" );
	workshop::actions_builtin ( registry );
	at.game = &opened;

	stock::list < stock::text > files;

	files.push ( stock::path_join ( outside, "coin.png" ) );
	files.push ( stock::path_join ( outside, "theme.wav" ) );

	stock::text line = stock::text ( stock::writer ( ).add ( "content_import folder=sounds files=\"" ).add ( files [ 0 ] ).letter ( IMPORTS_SPLIT ).add ( files [ 1 ] ).letter ( '"' ).get ( ) );
	workshop::action_result done = workshop::actions_command ( registry, at, line.get ( ) );

	report.expect ( done.fine && done.message == "imported 2 files into sounds", done.message.get ( ) );
	report.expect ( done.value.starts ( stock::path_join ( game, "sounds/coin.png" ).get ( ) ) && done.value.find ( "\tpicture\t" ) > 0 && done.value.find ( "\tsound\t" ) > 0, done.value.get ( ) );

	at.content = &shown;
	shown = stock::path_join ( game, "art" );
	files.pop ( );
	done = workshop::actions_command ( registry, at, stock::writer ( ).add ( "content_import files=\"" ).add ( files [ 0 ] ).letter ( '"' ).get ( ) );
	report.expect ( done.fine && os::file_exists ( stock::path_join ( game, "art/coin.png" ) ), "with no folder named, files go to the folder the Content view shows" );

	stock::list < workshop::listing_entry > listed;

	report.expect ( workshop::listing_read ( stock::path_join ( game, "art" ), listed, why ) && listed.count ( ) == 2 && listed [ 0 ].name == "coin.png" && listed [ 1 ].name == "hero.png", "the Content view does not show asset files" );

	workshop::action_result outside_folder = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "content_import files=\"" ).add ( stock::path_join ( outside, "coin.png" ) ).add ( "\" folder=\"" ).add ( outside ).letter ( '"' ).get ( ) ).get ( ) );
	workshop::action_result nothing = workshop::actions_command ( registry, at, "content_import files=\" | \"" );
	workshop::action_result missing = workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "content_import files=\"" ).add ( stock::path_join ( outside, "gone.png" ) ).letter ( '"' ).get ( ) ).get ( ) );

	report.expect ( !outside_folder.fine && outside_folder.message.find ( "not inside the game's folder" ) >= 0, "files only go into the game" );
	report.expect ( !nothing.fine && nothing.message == "no files were named", "naming no files is refused" );
	report.expect ( !missing.fine && missing.message.starts ( "imported 0 of 1 file into " ) && missing.message.find ( "does not exist" ) > 0, missing.message.get ( ) );

	workshop::action_result scan = workshop::actions_command ( registry, at, "content_scan" );

	report.expect ( scan.fine && scan.message == "4 assets: 1 new, 0 moved, 0 given new ids, 0 left behind removed", scan.message.get ( ) );
	report.expect ( scan.value.find ( "\tpicture\tart/hero.png\n" ) >= IDS_LETTERS && scan.value.find ( "\tsound\tsounds/theme.wav\n" ) > 0, scan.value.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, "content_import_pick" ).fine, "picking files in a dialog needs the editor's window" );

	stock::list < stock::text > split;

	workshop::imports_split ( " a.png |b.wav||  c d.png ", split );
	report.expect ( split.count ( ) == 3 && split [ 0 ] == "a.png" && split [ 1 ] == "b.wav" && split [ 2 ] == "c d.png", "files are split by bars, spaces around them trimmed" );
	os::folder_remove_tree ( root );

}

bool tests::assets_png ( const stock::text& path, int32_t width, int32_t height, uint8_t red ) {

	image::picture made;
	stock::list < uint8_t > encoded;

	made.create ( width, height, image::layout::RGBA8 );

	for ( int64_t i = 0; i < made.bytes ( ); i += 4 ) {

		made.pixels [ i ] = red;
		made.pixels [ i + 1 ] = 10;
		made.pixels [ i + 2 ] = 20;
		made.pixels [ i + 3 ] = 255;

	}

	return image::png_write ( made, encoded ) && os::file_replace ( path, encoded.data ( ), encoded.count ( ) ) == os::file_error::NONE;

}

bool tests::assets_pictures_frame ( graphics::picture_cache& cache, gpu::device on ) {

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	bool fine = graphics::pictures_upload ( cache, on, list );

	gpu::commands_submit ( on, list );
	gpu::frame_end ( on );

	return fine;

}

int32_t tests::assets_thumbnail_wait ( graphics::picture_cache& cache, gpu::device on, const stock::text& path ) {

	int64_t late = os::clock_now ( ) + 20000000000ll;
	int32_t at = graphics::pictures_find ( cache, on, path );

	while ( cache.slots [ *cache.places.find ( path ) ].loading && os::clock_now ( ) < late ) {

		assets_pictures_frame ( cache, on );
		os::clock_rest ( 1000000 );
		at = graphics::pictures_find ( cache, on, path );

	}

	return at;

}

void tests::assets_thumbnails_come_a_few_a_frame ( check& report ) {

	stock::text root;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !report.expect ( os::folder_temp_make ( "lathe-thumbnails", root ) == os::file_error::NONE, "a folder is made for the files" ) )
		return;

	graphics::picture_cache cache;
	stock::list < stock::text > paths;
	int64_t late = os::clock_now ( ) + 20000000000ll;
	int32_t shown = 0;
	int32_t most = 0;

	cache.background = true;

	for ( int32_t i = 0; i < 40; i++ ) {

		paths.push ( stock::path_join ( root, stock::writer ( ).number ( i ).add ( ".png" ).take ( ) ) );
		assets_png ( paths [ i ], 8, 8, i );

	}

	while ( shown < 40 && os::clock_now ( ) < late ) {

		int32_t before = shown;

		shown = 0;

		for ( const stock::text& path : paths )
			shown += graphics::pictures_find ( cache, on, path ) >= 0 ? 1 : 0;

		most = stock::max ( most, shown - before );
		assets_pictures_frame ( cache, on );

	}

	report.same ( shown, 40, "every picture is shown in the end" );
	report.same ( most, PICTURES_TAKEN_A_FRAME, "but no frame has to make more than sixteen of them" );
	graphics::pictures_stop ( cache, on );
	os::folder_remove_tree ( root );
	gpu::device_close ( on );

}

void tests::assets_thumbnails_keep_to_a_frame_limit ( check& report ) {

	stock::text root;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !report.expect ( os::folder_temp_make ( "lathe-thumbnails", root ) == os::file_error::NONE, "a folder is made for the files" ) )
		return;

	graphics::picture_cache cache;
	stock::list < stock::text > paths;
	graphics::picture_loader* loader = nullptr;
	int64_t late = os::clock_now ( ) + 40000000000ll;
	int64_t bytes = 0;
	int64_t whole = 0;
	int64_t memory = 0;
	int32_t uploads = 0;
	int32_t shown = 0;
	int32_t late_textures = 0;
	bool same = true;

	cache.background = true;

	for ( int32_t i = 0; i < 100; i++ ) {

		paths.push ( stock::path_join ( root, stock::writer ( ).number ( i ).add ( ".png" ).take ( ) ) );
		assets_png ( paths [ i ], 160, 160, i );

	}

	while ( shown < 100 && os::clock_now ( ) < late ) {

		shown = 0;

		for ( const stock::text& path : paths )
			shown += graphics::pictures_find ( cache, on, path ) >= 0 ? 1 : 0;

		assets_pictures_frame ( cache, on );
		loader = loader ? loader : cache.loader;
		late_textures += cache.textures > cache.pages.count ( ) ? 1 : 0;
		same = same && cache.loader == loader;
		bytes = stock::max ( bytes, cache.uploaded );
		uploads = stock::max ( uploads, cache.uploads );
		whole += cache.uploaded;

	}

	report.same ( shown, 100, "every picture is shown in the end" );
	report.same ( bytes, PICTURES_BYTES_A_FRAME, "no frame takes more bytes than its limit" );
	report.same ( uploads, PICTURES_BYTES_A_FRAME / ( PICTURES_CELL * PICTURES_CELL * 4 ), "which is eight thumbnails of the full size" );
	report.same ( whole, 100ll * PICTURES_CELL * PICTURES_CELL * 4, "and each is taken once" );
	report.expect ( same && loader, "one loader reads them all" );
	report.expect ( late_textures == 0 && cache.pages.count ( ) == 2, "a hundred share two textures and have none of their own" );
	report.same ( gpu::memory_used ( on ).bytes [ static_cast < int32_t > ( gpu::memory_kind::UPLOAD ) ], GPU_FRAMES_IN_FLIGHT * GPU_UPLOAD_LEAST, "and the frames make no more upload memory than they need" );

	while ( ( !cache.spares.empty ( ) || cache.loader->busy ) && os::clock_now ( ) < late )
		assets_pictures_frame ( cache, on );

	report.expect ( cache.spares.empty ( ) && !cache.loader->busy, "and gives their memory back when nothing is left to load" );
	stock::writer longer;

	for ( int32_t turn = 0; turn < 24; turn++ ) {

		stock::list < stock::text > again;

		longer.add ( "./" );
		shown = 0;

		for ( int32_t i = 0; i < 100; i++ )
			again.push ( stock::writer ( ).add ( root ).letter ( '/' ).add ( longer.get ( ) ).number ( i ).add ( ".png" ).take ( ) );

		while ( shown < 100 && os::clock_now ( ) < late ) {

			shown = 0;

			for ( const stock::text& path : again )
				shown += graphics::pictures_find ( cache, on, path ) >= 0 ? 1 : 0;

			assets_pictures_frame ( cache, on );

		}

		report.same ( shown, 100, "more are shown than there is room for" );

		if ( turn == 12 )
			memory = gpu::memory_used ( on ).bytes [ static_cast < int32_t > ( gpu::memory_kind::GPU ) ];

	}

	report.same ( cache.textures, PICTURES_MOST / ( PICTURES_PAGE_CELLS * PICTURES_PAGE_CELLS ), "with sixteen shared textures there is a place for each picture the cache holds" );
	report.expect ( cache.given_away > 1000 && memory == gpu::memory_used ( on ).bytes [ static_cast < int32_t > ( gpu::memory_kind::GPU ) ], "and after them the places unused the longest are used again, with no texture and no memory made" );
	report.expect ( graphics::pictures_workers ( 16 ) == 14 && graphics::pictures_workers ( 2 ) == 1 && graphics::pictures_workers ( 1 ) == 1, "it leaves cores to the frame" );
	graphics::pictures_stop ( cache, on );
	os::folder_remove_tree ( root );
	gpu::device_close ( on );

}

void tests::assets_a_model_brings_its_files ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-models", root ) == os::file_error::NONE, "a folder is made for the files" ) )
		return;

	stock::text art = stock::path_join ( root, "game" );
	stock::text source = stock::path_join ( root, "source" );
	stock::text maps = stock::path_join ( source, "maps" );
	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	os::folder_create ( art );
	os::folder_create ( source );
	os::folder_create ( maps );
	build_write ( source, "crate.obj", "mtllib crate.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl wood\nf 1 2 3\n" );
	build_write ( source, "crate.mtl", "newmtl wood\nmap_Kd maps/wood.png\n" );
	assets_png ( stock::path_join ( maps, "wood.png" ), 8, 8, 90 );
	files.push ( stock::path_join ( source, "crate.obj" ) );
	files.push ( stock::path_join ( source, "crate.mtl" ) );
	report.expect ( content::importing_files ( files, art, done ) == 3 && done.count ( ) == 3, "a model picked together with its material file comes with its picture, each once" );
	report.expect ( os::file_exists ( stock::path_join ( art, "crate.mtl" ) ) && os::file_exists ( stock::path_join ( art, "maps/wood.png" ) ) && os::file_exists ( stock::path_join ( art, "maps/wood.png.asset" ) ), "where the model looks for them, with an asset file for the picture" );
	files.pop ( );
	report.same ( content::importing_files ( files, art, done ), 1, "brought in a second time, files that are the same are not copied again" );
	assets_png ( stock::path_join ( maps, "wood.png" ), 8, 8, 200 );
	content::importing_files ( files, art, done );
	report.expect ( done.count ( ) == 2 && done [ 0 ].fine && !done [ 1 ].fine && done [ 1 ].why.find ( "is not the same file" ) >= 0, "and one that differs from what is there is named" );

	stock::text other = stock::path_join ( root, "other" );

	os::folder_create ( other );
	files.push ( maps );
	content::importing_files ( files, other, done );
	report.expect ( os::file_exists ( stock::path_join ( other, "maps/wood.png" ) ) && os::file_exists ( stock::path_join ( other, "maps 2/wood.png" ) ), "a folder picked with the model still comes whole" );
	os::folder_remove_tree ( root );

}

void tests::assets_thumbnails_load_in_the_background ( check& report ) {

	stock::text root;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !report.expect ( os::folder_temp_make ( "lathe-thumbnails", root ) == os::file_error::NONE, "a folder is made for the files" ) )
		return;

	graphics::picture_cache cache;
	stock::text hero = stock::path_normalize ( stock::path_join ( root, "hero.png" ) );
	stock::text broken = stock::path_normalize ( stock::path_join ( root, "broken.png" ) );

	cache.background = true;
	assets_png ( hero, 256, 64, 200 );
	os::file_save ( broken, "not a picture", 13 );

	report.expect ( graphics::pictures_find ( cache, on, hero ) < 0 && cache.slots [ 0 ].loading, "asking for a thumbnail answers at once, before the file is read" );

	int32_t at = assets_thumbnail_wait ( cache, on, hero );

	report.expect ( at == 0 && cache.slots [ 0 ].width == 128 && cache.slots [ 0 ].height == 32, "it is there some frames later, at most 128 pixels a side" );
	report.expect ( assets_thumbnail_wait ( cache, on, broken ) < 0 && cache.slots [ 1 ].failed, "a file that is no picture ends as failed" );
	assets_png ( hero, 16, 48, 50 );
	report.same ( graphics::pictures_reload ( cache, on, hero ), 1, "a changed file is asked for again" );
	report.expect ( assets_thumbnail_wait ( cache, on, hero ) == 0 && cache.slots [ 0 ].width == 16 && cache.slots [ 0 ].height == 48, "and shows its new picture" );
	os::file_replace ( hero, "half", 4 );
	graphics::pictures_reload ( cache, on, hero );
	report.expect ( assets_thumbnail_wait ( cache, on, hero ) == 0 && cache.slots [ 0 ].width == 16, "a file caught half written keeps the picture it had" );
	assets_png ( hero, 20, 20, 50 );
	graphics::pictures_reload ( cache, on, hero );
	assets_pictures_frame ( cache, on );
	assets_png ( hero, 30, 10, 50 );
	graphics::pictures_reload ( cache, on, hero );
	report.expect ( assets_thumbnail_wait ( cache, on, hero ) == 0 && cache.slots [ 0 ].width == 30, "a file that changes while it is being read ends with its last picture" );
	graphics::pictures_find ( cache, on, stock::path_join ( root, "never.png" ) );
	assets_pictures_frame ( cache, on );
	graphics::pictures_stop ( cache, on );
	report.expect ( cache.slots.empty ( ) && !cache.loader, "stopping while a file is being read waits for it" );
	os::folder_remove_tree ( root );
	gpu::device_close ( on );

}

void tests::assets_pictures_make_room ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::picture_cache cache;
	const uint8_t dot [ 4 ] = { 1, 2, 3, 255 };
	bool fine = true;

	for ( int32_t i = 0; i < PICTURES_MOST; i++ )
		fine = graphics::pictures_live ( cache, on, stock::text ( stock::writer ( ).number ( i ).get ( ) ), 1, 1, dot, 1 ) == i && fine;

	report.expect ( fine, "the cache fills up" );
	report.expect ( graphics::pictures_live ( cache, on, stock::text ( "more" ), 1, 1, dot, 1 ) < 0, "a picture this frame shows never gives up its place" );
	assets_pictures_frame ( cache, on );
	report.same ( graphics::pictures_live ( cache, on, stock::text ( "0" ), 1, 1, dot, 1 ), 0, "the first is shown again" );
	assets_pictures_frame ( cache, on );
	report.same ( graphics::pictures_live ( cache, on, stock::text ( "more" ), 1, 1, dot, 1 ), 1, "a new one takes the place of the one unused the longest" );
	report.expect ( graphics::pictures_live ( cache, on, stock::text ( "1" ), 1, 1, dot, 1 ) == 2 && cache.slots.count ( ) == PICTURES_MOST, "which loads again when it is asked for" );
	graphics::pictures_stop ( cache, on );
	gpu::device_close ( on );

}

void tests::assets_reload_in_place ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-reload", root ) == os::file_error::NONE, "a folder is made for the files" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	stock::text hero = stock::path_normalize ( stock::path_join ( root, "hero.png" ) );
	graphics::picture_cache cache;

	assets_png ( hero, 4, 4, 200 );

	int32_t full = graphics::pictures_full ( cache, on, stock::text ( "hero.png" ), root );
	int32_t small = graphics::pictures_find ( cache, on, hero );

	report.expect ( full >= 0 && small >= 0 && full != small && cache.slots [ full ].width == 4 && cache.slots [ full ].pixels [ 0 ] == 200, "a picture is read once at full size and once as a thumbnail" );

	assets_png ( hero, 8, 2, 50 );

	uint64_t version = cache.slots [ full ].version;
	gpu::texture before = cache.slots [ full ].texture;

	report.same ( graphics::pictures_reload ( cache, on, hero ), 2, "a changed file reloads every slot that holds it" );
	report.expect ( cache.slots [ full ].width == 8 && cache.slots [ full ].height == 2 && cache.slots [ full ].pixels [ 0 ] == 50 && cache.slots [ full ].waiting && cache.slots [ full ].version == version + 1, "in place, with the new size and pixels waiting to go up" );
	report.expect ( cache.slots [ full ].texture.value != 0 && cache.slots [ full ].texture.value != before.value, "a new size makes a new texture" );
	report.same ( graphics::pictures_reload ( cache, on, stock::path_join ( root, "other.png" ) ), 0, "a file nothing holds reloads nothing" );

	os::file_replace ( hero, "not a picture", 13 );
	report.expect ( graphics::pictures_reload ( cache, on, hero ) == 0 && cache.slots [ full ].width == 8 && !cache.slots [ full ].failed, "a file caught half written keeps the picture it had" );

	stock::text missing = stock::path_join ( root, "later.png" );
	int32_t later = graphics::pictures_find ( cache, on, missing );

	report.expect ( later < 0, "a picture that is not there yet fails" );
	assets_png ( missing, 2, 2, 90 );
	report.expect ( graphics::pictures_reload ( cache, on, missing ) == 1 && !cache.slots.back ( ).failed && cache.slots.back ( ).width == 2, "and shows once its file is made" );

	const uint8_t first [ 16 ] = { 1, 2, 3, 255, 4, 5, 6, 255, 7, 8, 9, 255, 10, 11, 12, 255 };
	const uint8_t wide [ 32 ] = { 9, 9, 9, 255 };
	stock::text key ( "live:painter" );
	int32_t live = graphics::pictures_live ( cache, on, key, 2, 2, first, 1 );

	report.expect ( live >= 0 && cache.slots [ live ].waiting && cache.slots [ live ].pixels [ 4 ] == 4, "a live picture is made from pixels in memory" );
	cache.slots [ live ].waiting = false;
	report.expect ( graphics::pictures_live ( cache, on, key, 2, 2, first, 1 ) == live && !cache.slots [ live ].waiting, "the same version goes up only once" );

	gpu::texture held = cache.slots [ live ].texture;

	report.expect ( graphics::pictures_live ( cache, on, key, 4, 2, wide, 2 ) == live && cache.slots [ live ].waiting && cache.slots [ live ].width == 4 && cache.slots [ live ].texture.value != held.value, "a new version goes up again, in a new texture when its size changed" );
	report.expect ( graphics::pictures_live ( cache, on, key, 0, 2, wide, 3 ) < 0 && graphics::pictures_live ( cache, on, key, 2, 2, nullptr, 3 ) < 0, "no size or no pixels is refused" );

	stock::list < uint8_t > quad;
	stock::list < uint8_t > door;
	stock::text model = stock::path_normalize ( stock::path_join ( root, "thing.glb" ) );
	graphics::mesh_drawer drawer;

	models_quad_glb ( nullptr, nullptr, quad );
	models_door_glb ( door );
	os::file_save ( model, quad );
	drawer.on = on;
	drawer.content_root = root;

	int32_t slot = graphics::meshes_file ( drawer, stock::text ( "thing.glb" ) );

	report.expect ( slot >= 0 && drawer.files [ slot ].clips.empty ( ), "a model is read from its file" );
	os::file_replace ( model, door.data ( ), door.count ( ) );
	report.expect ( graphics::meshes_reload ( drawer, model ) == 1 && !drawer.files [ slot ].failed && !drawer.files [ slot ].uploaded && !drawer.files [ slot ].clips.empty ( ) && drawer.files [ slot ].path == "thing.glb", "a changed model is read again in its slot, to go up again" );

	for ( graphics::mesh_model_slot& one : drawer.files ) {

		gpu::buffer_destroy ( on, one.points );
		gpu::buffer_destroy ( on, one.indices );

	}

	graphics::pictures_stop ( cache, on );
	gpu::device_close ( on );
	os::folder_remove_tree ( root );

}

void tests::assets_settle ( workshop::shell& made ) {

	workshop::shell_intake ( made );

	while ( made.intake.busy ) {

		made.intake.worker.join ( );
		workshop::shell_intake ( made );

	}

}

void tests::assets_changes_rescan_and_reload ( check& report ) {

	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < os::watch_event > changes;
	stock::list < stock::text > reload;

	workshop::actions_builtin ( registry );
	at.game = &opened;
	made.registry = &registry;
	made.at = &at;
	build_write ( game, "art/new.png", "new" );

	const os::watch_change kinds [ 5 ] = { os::watch_change::CREATED, os::watch_change::CHANGED, os::watch_change::CHANGED, os::watch_change::CHANGED, os::watch_change::REMOVED };
	const char* paths [ 5 ] = { "art/new.png", "art/hero.png", "module/rules.cpp", "art/hero.png", "art/old.png" };

	for ( int32_t i = 0; i < 5; i++ ) {

		os::watch_event one;

		one.change = kinds [ i ];
		one.path = stock::text ( paths [ i ] );
		changes.push ( one );

	}

	made.content.read_at = 5;
	workshop::shell_files_changed ( made, game, changes, reload );
	assets_settle ( made );
	report.expect ( reload.count ( ) == 2 && reload [ 0 ] == stock::path_join ( game, "art/new.png" ) && reload [ 1 ] == stock::path_join ( game, "art/hero.png" ), "changed and new pictures are reloaded once each, code and removed files are not" );
	report.expect ( os::file_exists ( content::sidecars_path ( stock::path_join ( game, "art/new.png" ) ) ) && made.intake.base.records.count ( ) == 2, "a new file starts a scan that gives it an asset file" );
	report.expect ( made.content.read_at < 0, "and the Content view reads its folder again" );

	os::file_remove ( content::sidecars_path ( stock::path_join ( game, "art/hero.png" ) ) );
	changes.clear ( );

	os::watch_event edited;

	edited.change = os::watch_change::CHANGED;
	edited.path = stock::text ( "art/hero.png" );
	changes.push ( edited );
	workshop::shell_files_changed ( made, game, changes, reload );
	assets_settle ( made );
	report.expect ( reload.count ( ) == 1 && !os::file_exists ( content::sidecars_path ( stock::path_join ( game, "art/hero.png" ) ) ), "a file changed in place is only reloaded, with no scan" );

	changes [ 0 ].change = os::watch_change::OVERFLOW;
	changes [ 0 ].path = stock::text ( );
	workshop::shell_files_changed ( made, game, changes, reload );
	assets_settle ( made );
	report.expect ( reload.empty ( ) && os::file_exists ( content::sidecars_path ( stock::path_join ( game, "art/hero.png" ) ) ), "when the watcher lost track, everything is scanned" );
	os::folder_remove_tree ( root );

}

void tests::assets_changes_beside_a_model_reload_it ( check& report ) {

	const char* paths [ 4 ] [ 2 ] = { { "art/crate.mtl", "art/crate.obj" }, { "art/skins/paint.png", "art/crate.obj" }, { "art/shape.bin", "art/crate.gltf" }, { "art/skins/bark.png", "art/crate.gltf" } };
	stock::text root;
	stock::text project_file;
	stock::text why;
	workshop::project opened;

	if ( !report.expect ( content_bench ( root, project_file ) && workshop::project_open ( project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text game = stock::path_normalize ( stock::path_join ( root, "Bench" ) );
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;

	workshop::actions_builtin ( registry );
	at.game = &opened;
	made.registry = &registry;
	made.at = &at;
	os::folder_create ( stock::path_join ( game, "art/skins" ) );
	build_write ( game, "art/skins/paint.png", "one" );
	build_write ( game, "art/skins/bark.png", "one" );
	build_write ( game, "art/shape.bin", "one" );
	build_write ( game, "art/crate.mtl", "newmtl wood\nmap_Kd skins/paint.png\n" );
	build_write ( game, "art/crate.obj", "mtllib crate.mtl\nusemtl wood\n" );
	build_write ( game, "art/crate.gltf", "{ \"asset\": { \"version\": \"2.0\" }, \"buffers\": [ { \"uri\": \"shape.bin\", \"byteLength\": 3 } ], \"images\": [ { \"uri\": \"skins/bark.png\" } ] }" );
	workshop::shell_assets ( made );
	assets_settle ( made );

	for ( const auto& one : paths ) {

		stock::list < os::watch_event > changes;
		stock::list < stock::text > reload;
		os::watch_event edited;

		edited.change = os::watch_change::CHANGED;
		edited.path = stock::text ( one [ 0 ] );
		changes.push ( edited );
		workshop::shell_files_changed ( made, game, changes, reload );
		assets_settle ( made );
		report.expect ( reload.has ( stock::path_join ( game, one [ 1 ] ) ), stock::writer ( ).add ( "a change to " ).add ( one [ 0 ] ).add ( " reloads " ).add ( one [ 1 ] ).take ( ).get ( ) );
		report.expect ( !reload.has ( stock::path_join ( game, one [ 1 ] == paths [ 0 ] [ 1 ] ? "art/crate.gltf" : "art/crate.obj" ) ), "and not the model that does not use it" );

	}

	os::folder_remove_tree ( root );

}

void tests::dialog_splits_picked_files ( check& report ) {

	const wchar_t one [ ] = L"C:\\art\\hero.png\0\0";
	const wchar_t many [ ] = L"C:\\art\0hero.png\0coin.png\0\0";
	stock::list < stock::text > out;

	os::dialog_split_files ( one, 17, out );
	report.expect ( out.count ( ) == 1 && out [ 0 ] == "C:\\art\\hero.png", "one picked file comes back whole" );
	os::dialog_split_files ( many, 27, out );
	report.expect ( out.count ( ) == 2 && out [ 0 ] == "C:\\art/hero.png" && out [ 1 ] == "C:\\art/coin.png", "many come back as the folder and each name" );
	os::dialog_split_files ( nullptr, 0, out );
	report.expect ( out.empty ( ), "nothing gives nothing" );

}

void tests::dialog_makes_a_folder_picker ( check& report ) {

#if defined ( _WIN32 )

	os::win32_shell_calls shell;

	if ( !report.expect ( os::dialog_shell ( shell ), "the system's folder dialog is there" ) )
		return;

	bool begun = shell.begin ( nullptr, WIN32_APARTMENT ) >= 0;
	os::win32_folder_dialog* dialog = os::dialog_folder_make ( shell, "Pick a folder", "C:/" );

	if ( report.expect ( dialog != nullptr, "it is made with a title and a folder to start in, and never shown" ) )
		report.same ( dialog->calls->release ( dialog ), 0, "and nothing else holds it" );

	if ( begun )
		shell.end ( );

#else

	stock::text picked;

	report.expect ( !os::dialog_supported ( ) && !os::dialog_pick_folder ( nullptr, "Pick a folder", "/", picked ) && picked.empty ( ), "a system with no folder dialog picks nothing" );

#endif

}

void tests::querying_shortens_only_paths_inside ( check& report ) {

	report.expect ( workshop::querying_relative ( "C:/game", "C:/game/art/hero.png" ) == "art/hero.png", "a file inside is named from the folder" );
	report.expect ( workshop::querying_relative ( "C:/game", "C:/game2/hero.png" ) == "C:/game2/hero.png", "a folder whose name only starts the same is outside" );
	report.expect ( workshop::querying_relative ( "C:/game", "C:/game" ) == "C:/game", "the folder itself keeps its path" );

}

world::entity tests::assets_sprite ( world::world& in, world::scene_set& set, uint32_t scene, const char* picture ) {

	world::entity made = world::scenes_create ( in, set, scene );
	world::store_handle held;

	world::store_text_set ( in.data, held, picture );
	stock::bytes_copy ( world::world_add ( in, made, in.types.sprite_2d ), &held, sizeof ( held ) );

	return made;

}

void tests::scenes_find_files_that_moved ( check& report ) {

	stock::text root;
	stock::text game;
	stock::text why;
	content::asset_database base;
	content::asset_scan scan;

	if ( !report.expect ( assets_bench ( root, game ) && content::database_scan ( base, game, scan, why ), "a game folder is made and scanned" ) )
		return;

	world::world before;
	world::scene_set set;
	stock::lines_writer saved;

	world::world_start ( before );
	world::scenes_start ( set, 3 );

	uint32_t scene = world::scenes_open ( set, "level" );

	assets_sprite ( before, set, scene, "art/hero.png" );
	assets_sprite ( before, set, scene, "art/hero.png#grid=16x16" );
	assets_sprite ( before, set, scene, "art/tiles.PNG" );
	assets_sprite ( before, set, scene, "art/gone.png" );
	report.same ( world::assets_follow ( before, content::naming_look, &base ), 0, "nothing has moved yet" );
	world::scenes_save ( before, scene, saved );

	stock::text id = content::ids_text ( content::database_at ( base, stock::path_join ( game, "art/hero.png" ) )->id );
	stock::text line ( stock::writer ( ).add ( "asset \"art/hero.png\" \"" ).add ( id ).add ( "\"\n" ).get ( ) );
	stock::text text ( saved.out.get ( ), saved.out.size ( ) );

	report.expect ( text.find ( line.get ( ) ) >= 0 && text.find ( "asset \"art/gone.png\"" ) < 0, "the scene writes the id of every file it uses" );
	os::folder_create ( stock::path_join ( game, "art/heroes" ) );
	os::file_rename ( stock::path_join ( game, "art/hero.png" ), stock::path_join ( game, "art/heroes/hero.png" ) );
	report.expect ( content::database_scan ( base, game, scan, why ) && scan.adopted == 1, "the picture moves outside the editor" );

	world::world after;
	world::scene_set later;
	world::asset_place picture { 0, 0 };
	int32_t whole = 0;
	int32_t parts = 0;

	world::world_start ( after );
	world::scenes_start ( later, 4 );
	report.expect ( world::scenes_load ( after, later, "level", text.get ( ), text.size ( ), why ) != SCENE_NONE, why.get ( ) );
	report.same ( world::assets_follow ( after, content::naming_look, &base ), 2, "both sprites that used it follow" );
	picture.type = after.types.sprite_2d;

	for ( int32_t index = 0; index < after.entities.slots.count ( ); index++ ) {

		stock::text value = world::assets_value ( after, world::entities_at ( after.entities, static_cast < uint32_t > ( index ) ), picture );

		whole += value == "art/heroes/hero.png";
		parts += value == "art/heroes/hero.png#grid=16x16";

	}

	report.expect ( whole == 1 && parts == 1, "to its new place, the part of the picture kept" );
	report.same ( world::assets_follow ( after, content::naming_look, &base ), 0, "and stay there" );

	const char* bad = "lathe scene 1\nasset \"art/hero.png\"\n";

	report.expect ( world::scenes_load ( after, later, "bad", bad, stock::length ( bad ), why ) == SCENE_NONE && why.find ( "line 2" ) >= 0, "an asset line with no id is refused by its line" );
	os::folder_remove_tree ( root );

}

void tests::assets_tests ( suite& into ) {

	into.add ( "asset_ids_are_random_and_read_back", asset_ids_are_random_and_read_back );
	into.add ( "asset_sidecars_round_trip_and_refuse_bad_text", asset_sidecars_round_trip_and_refuse_bad_text );
	into.add ( "asset_kinds_come_from_endings", asset_kinds_come_from_endings );
	into.add ( "content_scan_keeps_asset_ids", content_scan_keeps_asset_ids );
	into.add ( "content_import_copies_files_with_their_asset_files", content_import_copies_files_with_their_asset_files );
	into.add ( "asset_sidecars_start_once", asset_sidecars_start_once );
	into.add ( "content_import_action_brings_files_into_the_game", content_import_action_brings_files_into_the_game );
	into.add ( "scenes_find_files_that_moved", scenes_find_files_that_moved );
	into.add ( "dialog_splits_picked_files", dialog_splits_picked_files );
	into.add ( "dialog_makes_a_folder_picker", dialog_makes_a_folder_picker );
	into.add ( "querying_shortens_only_paths_inside", querying_shortens_only_paths_inside );
	into.add ( "assets_reload_in_place", assets_reload_in_place );
	into.add ( "assets_thumbnails_come_a_few_a_frame", assets_thumbnails_come_a_few_a_frame );
	into.add ( "assets_thumbnails_keep_to_a_frame_limit", assets_thumbnails_keep_to_a_frame_limit );
	into.add ( "assets_a_model_brings_its_files", assets_a_model_brings_its_files );
	into.add ( "assets_thumbnails_load_in_the_background", assets_thumbnails_load_in_the_background );
	into.add ( "assets_pictures_make_room", assets_pictures_make_room );
	into.add ( "assets_changes_rescan_and_reload", assets_changes_rescan_and_reload );
	into.add ( "assets_changes_beside_a_model_reload_it", assets_changes_beside_a_model_reload_it );

}