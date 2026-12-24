#include "tests/cooking_tests/cooking_tests.h"
#include "tests/content_tests/content_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "content/cooking/cache/cache.h"
#include "content/cooking/noting/noting.h"
#include "content/packs/mounting/mounting.h"
#include "content/packs/writing/writing.h"
#include "content/settings/defaults/defaults.h"
#include "content/sidecars/sidecars.h"
#include "fonts/builtin/pixel/pixel.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "image/pressed/pressed.h"
#include "os/files/folders/folders.h"
#include "sound/formats/pressed/pressed.h"
#include "sound/formats/reading/reading.h"
#include "sound/formats/wav/wav.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "workshop/views/content/content.h"
#include "workshop/views/output/output.h"

tests::cooking_bench::~cooking_bench ( ) {

	served.close ( );
	os::folder_remove_tree ( root );

}

bool tests::cooking_make ( cooking_bench& bench, check& report ) {

	content::sidecar side;
	stock::text why;

	if ( !report.expect ( content_bench ( bench.root, bench.project_file ), "a game folder is made" ) )
		return false;

	bench.game = stock::path_normalize ( stock::path_join ( bench.root, "Bench" ) );
	cooking_stripes ( stock::path_join ( bench.game, "art/hero.png" ) );
	cooking_tone ( stock::path_join ( bench.game, "sounds/hum.wav" ) );
	content::ids_make ( side.id );
	side.kind = content::asset_kind::PICTURE;
	content::sidecars_save ( stock::path_join ( bench.game, "art/hero.png" ), side, why );
	content::ids_make ( side.id );
	side.kind = content::asset_kind::SOUND;
	content::sidecars_save ( stock::path_join ( bench.game, "sounds/hum.wav" ), side, why );
	bench.served.open ( bench.game );

	return true;

}

void tests::cooking_stripes ( const stock::text& path ) {

	image::picture made;
	stock::list < uint8_t > bytes;

	made.create ( 64, 32, image::layout::RGBA8 );

	for ( int32_t y = 0; y < 32; y++ )
		for ( int32_t x = 0; x < 64; x++ ) {

			uint8_t* pixel = made.row ( y ) + x * 4;

			pixel [ 0 ] = x & 1 ? 255 : 0;
			pixel [ 1 ] = 10;
			pixel [ 2 ] = 20;
			pixel [ 3 ] = 255;

		}

	image::png_write ( made, bytes );
	os::file_save ( path, bytes );

}

void tests::cooking_tone ( const stock::text& path ) {

	sound::clip tone;
	stock::list < uint8_t > bytes;

	tone.make ( 2, 48000, 48000 );

	for ( int32_t i = 0; i < tone.frames; i++ ) {

		tone.plane ( 0 ) [ i ] = 0.5f * stock::sin ( static_cast < float > ( i ) * 2.0f * stock::pi_float * 440.0f / 48000.0f );
		tone.plane ( 1 ) [ i ] = tone.plane ( 0 ) [ i ] * 0.5f;

	}

	tone.set_loop ( 12000, 36000 );
	sound::wav_write ( tone, sound::wav_kind::FLOAT_32, bytes );
	os::file_save ( path, bytes );

}

bool tests::cooking_picture ( const cooking_bench& bench, const char* path, image::picture& out ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	return content::mounting_load ( stock::path_join ( bench.game, path ), bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), "", out, why );

}

bool tests::cooking_sound ( const cooking_bench& bench, const char* path, sound::clip& out ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	return content::mounting_load ( stock::path_join ( bench.game, path ), bytes ) == os::file_error::NONE && sound::reading_clip ( bytes.data ( ), bytes.count ( ), out, why );

}

bool tests::cooking_set ( const cooking_bench& bench, const char* path, const char* name, const char* value ) {

	stock::text source = stock::path_join ( bench.game, path );
	content::sidecar side;
	stock::text why;

	if ( !content::sidecars_load ( source, side, why ) )
		return false;

	content::sidecars_set ( side, name, value );

	return content::sidecars_save ( source, side, why );

}

void tests::cooking_settings_come_from_the_file_then_its_folders ( check& report ) {

	cooking_bench bench;
	stock::list < content::folder_default > defaults;
	stock::list < content::settled_setting > settled;
	stock::text why;

	if ( !cooking_make ( bench, report ) )
		return;

	stock::text art = stock::path_join ( bench.game, "art" );
	stock::text hero = stock::path_join ( art, "hero.png" );

	content::defaults_settle ( bench.game, hero, content::asset_kind::PICTURE, settled );
	report.expect ( settled.count ( ) == 3 && settled [ 0 ].value == "full" && settled [ 0 ].from.empty ( ) && content::defaults_words ( settled ).empty ( ), "with nothing set, every setting is the one Lathe starts with" );
	content::defaults_set ( defaults, content::asset_kind::PICTURE, "largest", "512" );
	content::defaults_set ( defaults, content::asset_kind::PICTURE, "edges", "yes" );
	content::defaults_set ( defaults, content::asset_kind::SOUND, "rate", "8000" );
	report.expect ( content::defaults_save ( bench.game, defaults, why ), why.get ( ) );
	defaults.clear ( );
	content::defaults_set ( defaults, content::asset_kind::PICTURE, "largest", "256" );
	content::defaults_set ( defaults, content::asset_kind::PICTURE, "green", "perhaps" );
	content::defaults_save ( art, defaults, why );
	content::defaults_settle ( bench.game, hero, content::asset_kind::PICTURE, settled );
	report.expect ( settled [ 0 ].value == "256" && settled [ 0 ].from == art, "the nearest folder counts first" );
	report.expect ( settled [ 1 ].value == "yes" && settled [ 1 ].from == bench.game, "a setting it leaves out comes from the folder above" );
	report.expect ( settled [ 2 ].value == "no" && settled [ 2 ].from.empty ( ), "a value the setting does not have is passed over" );
	report.expect ( cooking_set ( bench, "art/hero.png", "largest", "32" ), "the file's own setting is saved" );
	content::defaults_settle ( bench.game, hero, content::asset_kind::PICTURE, settled );
	report.expect ( settled [ 0 ].value == "32" && settled [ 0 ].from == hero && content::defaults_words ( settled ) == "largest=32;edges=yes;", "the file's own setting counts before any folder's" );
	defaults.clear ( );
	report.expect ( content::defaults_save ( art, defaults, why ) && !os::file_exists ( stock::path_join ( art, DEFAULTS_FILE ) ), "a folder with no defaults left keeps no file" );

	const char* wrong [ ] = { "", "lathe defaults 2\n", "picture largest \"32\"\n", "lathe defaults 1\n\"unfinished" };

	for ( const char* letters : wrong )
		report.expect ( !content::defaults_parse ( letters, stock::length ( letters ), defaults ), "text that is not a defaults file is refused" );

}

void tests::cooking_shapes_pictures_by_their_settings ( check& report ) {

	cooking_bench bench;
	image::picture made;
	image::picture edged;
	stock::list < uint8_t > bytes;

	if ( !cooking_make ( bench, report ) )
		return;

	report.expect ( cooking_picture ( bench, "art/hero.png", made ) && made.width == 64 && made.height == 32, "with nothing set the file is used as it is" );
	cooking_set ( bench, "art/hero.png", "largest", "32" );

	if ( !report.expect ( cooking_picture ( bench, "art/hero.png", made ) && made.width == 32 && made.height == 16, "the longest side is brought down and the shape kept" ) )
		return;

	report.expect ( made.row ( 7 ) [ 20 ] == 188 && made.row ( 7 ) [ 21 ] == 10 && made.row ( 7 ) [ 23 ] == 255, "black and white stripes mix to half the light, which is 188 on a screen" );
	cooking_set ( bench, "art/hero.png", "largest", "" );
	cooking_set ( bench, "art/hero.png", "green", "yes" );
	report.expect ( cooking_picture ( bench, "art/hero.png", made ) && made.width == 64 && made.row ( 0 ) [ 5 ] == 245 && made.row ( 0 ) [ 4 ] == 255, "green is turned over and the other colors stay" );
	edged.create ( 4, 2, image::layout::RGBA8 );
	stock::bytes_fill ( edged.pixels, 0, 32 );
	edged.row ( 1 ) [ 0 ] = 200;
	edged.row ( 1 ) [ 1 ] = 100;
	edged.row ( 1 ) [ 2 ] = 50;
	edged.row ( 1 ) [ 3 ] = 255;
	image::png_write ( edged, bytes );
	os::file_save ( stock::path_join ( bench.game, "art/hero.png" ), bytes );
	cooking_set ( bench, "art/hero.png", "green", "" );
	cooking_set ( bench, "art/hero.png", "edges", "yes" );

	bool filled = cooking_picture ( bench, "art/hero.png", made ) && made.width == 4;

	for ( int32_t i = 0; filled && i < 8; i++ )
		filled = made.pixels [ i * 4 ] == 200 && made.pixels [ i * 4 + 1 ] == 100 && made.pixels [ i * 4 + 2 ] == 50 && made.pixels [ i * 4 + 3 ] == ( i == 4 ? 255 : 0 );

	report.expect ( filled, "clear pixels take the nearest color and stay clear" );
	report.expect ( os::file_load ( stock::path_join ( bench.game, "art/hero.png" ), bytes ) == os::file_error::NONE && image::decoding_sniff ( bytes.data ( ), bytes.count ( ) ) == image::decoding_kind::PNG, "the source file is never changed" );

}

void tests::cooking_shapes_sounds_by_their_settings ( check& report ) {

	cooking_bench bench;
	sound::clip made;

	if ( !cooking_make ( bench, report ) )
		return;

	cooking_set ( bench, "sounds/hum.wav", "channels", "one" );

	if ( !report.expect ( cooking_sound ( bench, "sounds/hum.wav", made ) && made.channels == 1 && made.frames == 48000 && made.sample_rate == 48000, "two channels become one" ) )
		return;

	report.expect ( stock::abs ( made.plane ( 0 ) [ 27 ] - 0.375f * stock::sin ( 27.0f * 2.0f * stock::pi_float * 440.0f / 48000.0f ) ) < 0.0001f, "which is the average of both" );
	report.expect ( made.loop_start == 12000 && made.loop_end == 36000, "its loop stays where it was" );
	cooking_set ( bench, "sounds/hum.wav", "rate", "8000" );

	if ( !report.expect ( cooking_sound ( bench, "sounds/hum.wav", made ) && made.sample_rate == 8000 && made.frames == 8000 && made.loop_start == 2000 && made.loop_end == 6000, "a lower rate keeps the length and the loop" ) )
		return;

	float worst = 0.0f;

	for ( int32_t i = 100; i < 7900; i++ )
		worst = stock::max ( worst, stock::abs ( made.plane ( 0 ) [ i ] - 0.375f * stock::sin ( static_cast < float > ( i ) * 2.0f * stock::pi_float * 440.0f / 8000.0f ) ) );

	report.expect ( worst < 0.004f, "and the tone, to about one part in a hundred" );
	cooking_set ( bench, "sounds/hum.wav", "rate", "" );
	cooking_set ( bench, "sounds/hum.wav", "level", "yes" );
	cooking_set ( bench, "sounds/hum.wav", "loop", "whole" );

	if ( !report.expect ( cooking_sound ( bench, "sounds/hum.wav", made ), "a raised sound reads" ) )
		return;

	worst = 0.0f;

	for ( int32_t i = 0; i < made.frames; i++ )
		worst = stock::max ( worst, stock::abs ( made.plane ( 0 ) [ i ] ) );

	report.expect ( stock::abs ( worst - 0.8913f ) < 0.0001f && made.loop_start == 0 && made.loop_end == 48000, "its loudest sample is 1 dB below the top and all of it loops" );
	cooking_set ( bench, "sounds/hum.wav", "loop", "none" );
	report.expect ( cooking_sound ( bench, "sounds/hum.wav", made ) && !made.has_loop ( ), "a loop can be left out" );

}

void tests::cooking_does_the_work_once ( check& report ) {

	cooking_bench bench;
	image::picture made;
	stock::list < os::folder_entry > groups;
	int32_t cooked = content::serving_now.cooked.load ( );
	int32_t reused = content::serving_now.reused.load ( );

	if ( !cooking_make ( bench, report ) )
		return;

	stock::text cache = stock::path_join ( bench.game, CACHE_FOLDER );

	cooking_picture ( bench, "art/hero.png", made );
	report.expect ( content::serving_now.cooked.load ( ) == cooked && !os::file_exists ( cache ), "a file with nothing set costs no work and no room" );
	cooking_set ( bench, "art/hero.png", "largest", "32" );

	for ( int32_t i = 0; i < 3; i++ )
		cooking_picture ( bench, "art/hero.png", made );

	report.same ( content::serving_now.cooked.load ( ) - cooked, 1, "a picture is made once" );
	report.same ( content::serving_now.reused.load ( ) - reused, 2, "and taken from the cache after that" );
	cooking_set ( bench, "art/hero.png", "green", "yes" );
	cooking_picture ( bench, "art/hero.png", made );
	cooking_set ( bench, "art/hero.png", "green", "" );
	cooking_picture ( bench, "art/hero.png", made );
	report.expect ( content::serving_now.cooked.load ( ) - cooked == 2 && content::serving_now.reused.load ( ) - reused == 3, "a new setting is made anew and going back finds the first one" );
	os::file_copy ( stock::path_join ( bench.game, "art/hero.png" ), stock::path_join ( bench.game, "art/twin.png" ) );
	os::file_copy ( stock::path_join ( bench.game, "art/hero.png.asset" ), stock::path_join ( bench.game, "art/twin.png.asset" ) );
	cooking_picture ( bench, "art/twin.png", made );
	report.same ( content::serving_now.cooked.load ( ) - cooked, 2, "a copy under another name is known by what it holds" );
	report.expect ( os::file_exists ( stock::path_join ( bench.game, ".lathe/.gitignore" ) ), "the cache is kept out of version control" );
	os::folder_list ( cache, groups );

	for ( const os::folder_entry& group : groups ) {

		stock::list < os::folder_entry > files;
		stock::text place = stock::path_join ( cache, group.name );

		os::folder_list ( place, files );

		for ( const os::folder_entry& one : files ) {

			stock::list < uint8_t > bytes;

			os::file_load ( stock::path_join ( place, one.name ), bytes );
			bytes [ bytes.count ( ) / 2 ] ^= 1;
			os::file_save ( stock::path_join ( place, one.name ), bytes );

		}

	}

	report.expect ( cooking_picture ( bench, "art/hero.png", made ) && made.width == 32 && content::serving_now.cooked.load ( ) - cooked == 3, "a damaged file in the cache is made again" );
	report.expect ( content::cache_trim ( cache, 1000000 ) == 0 && content::cache_trim ( cache, 0 ) == 2, "a cache over its size gives up files until it fits" );
	bench.served.close ( );
	report.expect ( cooking_picture ( bench, "art/hero.png", made ) && made.width == 64, "outside an open project files are read as they are" );

}

void tests::cooking_shares_what_was_made ( check& report ) {

	cooking_bench ours;
	cooking_bench theirs;
	image::picture made;
	stock::list < os::folder_entry > groups;
	int32_t cooked = content::serving_now.cooked.load ( );
	int32_t fetched = content::serving_now.fetched.load ( );

	if ( !cooking_make ( ours, report ) || !cooking_make ( theirs, report ) )
		return;

	stock::text shared = stock::path_join ( ours.root, "team" );

	cooking_set ( ours, "art/hero.png", "largest", "32" );
	cooking_set ( theirs, "art/hero.png", "largest", "32" );
	content::serving_share ( ours.game, shared );
	content::serving_share ( theirs.game, shared );
	report.expect ( cooking_picture ( ours, "art/hero.png", made ) && made.width == 32 && !os::file_exists ( shared ), "a shared folder that is not there changes nothing and is not made" );
	os::folder_create ( shared );
	content::serving_share ( ours.game, shared );
	cooking_set ( ours, "art/hero.png", "edges", "yes" );
	cooking_picture ( ours, "art/hero.png", made );
	os::folder_list ( shared, groups );
	report.expect ( groups.count ( ) == 1 && content::serving_now.cooked.load ( ) - cooked == 2, "what one PC makes goes to the shared folder" );
	cooking_set ( theirs, "art/hero.png", "edges", "yes" );
	report.expect ( cooking_picture ( theirs, "art/hero.png", made ) && made.width == 32 && content::serving_now.cooked.load ( ) - cooked == 2 && content::serving_now.fetched.load ( ) - fetched == 1, "and another takes it from there" );
	os::folder_remove_tree ( shared );
	report.expect ( cooking_picture ( theirs, "art/hero.png", made ) && made.width == 32 && content::serving_now.cooked.load ( ) - cooked == 2, "keeping a copy of its own" );

	workshop::project game;
	workshop::project again;
	stock::lines_writer written;
	stock::text why;

	workshop::project_open ( ours.project_file, game, why );
	game.cache = stock::text ( "//nas/team cache" );
	workshop::project_write ( game, written );
	report.expect ( workshop::project_read ( written.out.get ( ), written.out.size ( ), again, why ) && again.cache == game.cache && workshop::project_path ( again, again.cache ) == game.cache, "the project keeps the folder" );

}

void tests::cooking_makes_the_same_bytes_twice ( check& report ) {

	stock::list < uint8_t > packs [ 2 ];
	const char* names [ 3 ] = { "art/hero.png", "sounds/hum.wav", "art/twin.png" };

	for ( int32_t round = 0; round < 2; round++ ) {

		cooking_bench bench;
		stock::list < content::billet_source > files;
		content::billet_report wrote;
		stock::text why;

		if ( !cooking_make ( bench, report ) )
			return;

		os::file_copy ( stock::path_join ( bench.game, "art/hero.png" ), stock::path_join ( bench.game, "art/twin.png" ) );
		cooking_set ( bench, "art/hero.png", "largest", "32" );
		cooking_set ( bench, "art/hero.png", "edges", "yes" );
		cooking_set ( bench, "art/twin.png", "green", "yes" );
		cooking_set ( bench, "sounds/hum.wav", "channels", "one" );
		cooking_set ( bench, "sounds/hum.wav", "level", "yes" );

		for ( const char* name : names ) {

			content::billet_source one;

			one.path = stock::text ( name );
			one.file = stock::path_join ( bench.game, one.path );
			files.push ( one );

		}

		stock::text file = stock::path_join ( bench.root, "game.billet" );

		report.expect ( content::billet_write ( file, files, nullptr, wrote, why ) && os::file_load ( file, packs [ round ] ) == os::file_error::NONE, why.get ( ) );

	}

	report.expect ( packs [ 0 ].count ( ) > 0 && packs [ 0 ].count ( ) == packs [ 1 ].count ( ) && stock::bytes_equal ( packs [ 0 ].data ( ), packs [ 1 ].data ( ), packs [ 0 ].count ( ) ), "the same files with the same settings give the same pack, byte for byte" );

}

void tests::cooking_activity_is_told ( check& report ) {

	cooking_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer said;
	image::picture picture;
	stock::text why;
	fonts::face font;

	if ( !cooking_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	cooking_set ( bench, "art/hero.png", "largest", "32" );
	cooking_picture ( bench, "art/hero.png", picture );
	cooking_picture ( bench, "art/hero.png", picture );
	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;

	workshop::action_result done = workshop::actions_command ( registry, at, "import_activity" );

	report.expect ( done.fine && done.message.starts ( "2 imports, " ) && done.value.starts ( "art/hero.png: made in " ) && done.value.find ( "\nart/hero.png: from the cache in " ) > 0, done.value.get ( ) );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	made.output_source = OUTPUT_SOURCE_IMPORTS;
	workshop::shell_show ( made, workshop::dock_view::OUTPUT );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "art/hero.png" ) && shell_node ( made, gui::node_kind::TEXT, "made" ) && shell_node ( made, gui::node_kind::TEXT, "from the cache" ) && made.output_counts [ 0 ] >= 1 && made.output_counts [ 1 ] >= 1, "the Output view lists them, with counts" );

	int32_t notes = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( notes, 0, said.get ( ) );
	os::file_load ( stock::path_join ( bench.game, "art/hero.png" ), bytes );
	bytes.resize ( bytes.count ( ) / 2 );
	os::file_replace ( stock::path_join ( bench.game, "art/hero.png" ), bytes );
	cooking_picture ( bench, "art/hero.png", picture );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.output_counts [ 3 ] == 1 && made.output_imports.back ( ).starts ( "art/hero.png: failed in " ) && made.output_imports.back ( ).find ( ", the picture cannot be read: " ) > 0, made.output_imports.back ( ).get ( ) );
	shell_click ( made, gui::node_kind::BUTTON, "Clear all" );
	report.expect ( made.output_imports.empty ( ) && made.output_counts [ 0 ] == 0, "and Clear all empties the list" );

	for ( int32_t i = 0; i < NOTING_MOST + 5; i++ )
		content::noting_add ( content::noted_file ( ) );

	stock::list < content::noted_file > all;

	content::noting_since ( 0, all );
	report.same ( all.count ( ), NOTING_MOST, "the newest are kept" );

}

void tests::cooking_packs_hold_what_was_made ( check& report ) {

	cooking_bench bench;
	image::picture made;
	stock::list < content::billet_source > files;
	content::billet_source hero;
	content::billet_report wrote;
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !cooking_make ( bench, report ) )
		return;

	stock::text file = stock::path_join ( bench.root, "game.billet" );
	stock::text away = stock::path_join ( bench.root, "Shipped" );

	cooking_set ( bench, "art/hero.png", "largest", "32" );
	hero.path = stock::text ( "art/hero.png" );
	hero.file = stock::path_join ( bench.game, hero.path );
	files.push ( hero );
	report.expect ( content::billet_write ( file, files, nullptr, wrote, why ) && content::mounting_add ( away, file, why ), why.get ( ) );
	report.expect ( content::mounting_load ( stock::path_join ( away, "art/hero.png" ), bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), "", made, why ) && made.width == 32, "a shipped game gets the picture its settings make" );
	content::mounting_drop ( away );

}

void tests::cooking_refuses_damaged_files ( check& report ) {

	image::picture picture;
	image::picture picture_back;
	sound::clip sound;
	sound::clip sound_back;
	stock::list < uint8_t > pictured;
	stock::list < uint8_t > sounded;
	stock::text why;
	stock::random_state random = stock::random_seeded ( 21 );

	picture.create ( 33, 17, image::layout::RGB16 );
	picture.srgb = false;

	for ( int64_t i = 0; i < picture.bytes ( ); i++ )
		picture.pixels [ i ] = static_cast < uint8_t > ( i * 7 );

	sound.make ( 3, 22050, 500 );

	for ( int32_t i = 0; i < 1500; i++ )
		sound.samples [ i ] = static_cast < float > ( ( i * 977 ) % 65536 - 32768 ) / 32768.0f;

	sound.set_loop ( 10, 400 );
	image::pressed_write ( picture, pictured );
	sound::pressed_write ( sound, sounded );
	report.expect ( image::pressed_read ( pictured.data ( ), pictured.count ( ), picture_back ) == image::status::OK && picture_back.same ( picture ), "a picture comes back the same" );

	bool same = sound::pressed_read ( sounded.data ( ), sounded.count ( ), sound_back, why ) && sound_back.channels == 3 && sound_back.frames == 500 && sound_back.sample_rate == 22050 && sound_back.loop_start == 10 && sound_back.loop_end == 400;

	for ( int32_t i = 0; same && i < 1500; i++ )
		same = sound_back.samples [ i ] == sound.samples [ i ];

	report.expect ( same, "16-bit samples come back the same" );

	for ( int32_t size = 0; size < pictured.count ( ); size += 5 )
		report.expect ( image::pressed_read ( pictured.data ( ), size, picture_back ) != image::status::OK, "a picture cut short is refused" );

	for ( int32_t size = 0; size < sounded.count ( ); size += 5 )
		report.expect ( !sound::pressed_read ( sounded.data ( ), size, sound_back, why ), "a sound cut short is refused" );

	for ( int32_t round = 0; round < COOKING_ROUNDS; round++ ) {

		stock::list < uint8_t > bytes = round & 1 ? pictured : sounded;
		uint32_t reach = static_cast < uint32_t > ( round & 2 ? 40 : bytes.count ( ) );

		bytes [ static_cast < int32_t > ( stock::random_next ( random ) % reach ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		if ( round & 1 )
			image::pressed_read ( bytes.data ( ), bytes.count ( ), picture_back );
		else
			sound::pressed_read ( bytes.data ( ), bytes.count ( ), sound_back, why );

	}

}

void tests::cooking_actions_set_files_folders_and_presets ( check& report ) {

	cooking_bench bench;
	stock::text why;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;

	if ( !cooking_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	workshop::actions_builtin ( registry );
	report.expect ( registry.fault.empty ( ), registry.fault.get ( ) );
	at.game = &opened;

	workshop::action_result done = workshop::actions_command ( registry, at, "import_set files=art/hero.png name=largest value=128" );

	report.expect ( done.fine && done.message == "largest is 128 for hero.png", done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_set files=art kind=picture name=edges value=yes" );
	report.expect ( done.fine && os::file_exists ( stock::path_join ( bench.game, "art/import.defaults" ) ), done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_settings files=art/hero.png" );
	report.expect ( done.fine && done.value == "largest\t128\tart/hero.png\nedges\tyes\tart\ngreen\tno\t\n", done.value.get ( ) );
	done = workshop::actions_command ( registry, at, "import_preset_save files=art/hero.png name=\"small icon\"" );
	report.expect ( done.fine, done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_preset_apply files=. kind=picture name=\"small icon\"" );
	report.expect ( done.fine, done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_set files=art/hero.png name=largest" );
	report.expect ( done.fine && done.message == "largest follows the folder again for hero.png", done.message.get ( ) );
	done = workshop::actions_command ( registry, at, "import_settings files=art/hero.png" );
	report.expect ( done.value.starts ( "largest\t128\t.\nedges\tyes\tart\n" ), done.value.get ( ) );
	report.expect ( workshop::actions_command ( registry, at, "import_preset_delete kind=picture name=\"small icon\"" ).fine && !workshop::actions_command ( registry, at, "import_preset_apply files=art/hero.png name=\"small icon\"" ).fine, "a deleted preset cannot be applied" );

	const char* wrong [ ] [ 2 ] = {
		{ "import_set files=art/hero.png name=largest value=100", "largest is one of: full 32 64 128 256 512 1024 2048 4096" },
		{ "import_set files=art/hero.png name=loop value=none", "a picture has these settings: largest edges green" },
		{ "import_set files=art name=edges value=yes", "name the kind of file the folder's defaults are for: kind=picture, kind=sound, kind=model or kind=font" },
		{ "import_set files=art/gone.png name=edges value=yes", "there is no art/gone.png in the game's folder" },
		{ "import_set files=../outside.png name=edges value=yes", "there is no ../outside.png in the game's folder" },
		{ "import_set files=module/rules.cpp name=edges value=yes", "rules.cpp has no import settings; plain pictures, sounds, models and fonts do" },
		{ "import_set files=\"art/hero.png|sounds/hum.wav\" name=edges value=yes", "name files of one kind at a time" }
	};

	for ( const auto& one : wrong ) {

		done = workshop::actions_command ( registry, at, one [ 0 ] );
		report.expect ( !done.fine && done.message == one [ 1 ], done.message.get ( ) );

	}

	workshop::shell made;
	os::watch_event edited;
	stock::list < os::watch_event > changes;
	stock::list < stock::text > reload;
	stock::list < workshop::listing_entry > listed;
	content::asset_scan scan;

	report.expect ( workshop::listing_read ( stock::path_join ( bench.game, "art" ), listed, why ) && listed.count ( ) == 1, "the Content view does not list the defaults file" );
	made.at = &at;
	content::database_scan ( made.intake.base, bench.game, scan, why );
	edited.change = os::watch_change::CHANGED;
	edited.path = stock::text ( "sounds/hum.wav.asset" );
	changes.push ( edited );
	workshop::shell_files_changed ( made, bench.game, changes, reload );
	report.expect ( reload.count ( ) == 1 && reload [ 0 ] == stock::path_join ( bench.game, "sounds/hum.wav" ), "a file whose settings changed is loaded again" );
	changes [ 0 ].path = stock::text ( "import.defaults" );
	made.intake.busy = true;
	workshop::shell_files_changed ( made, bench.game, changes, reload );
	workshop::shell_defaults_changed ( made, reload );
	report.expect ( reload.empty ( ) && made.defaults_changed.count ( ) == 1, "a folder's new defaults wait for a running scan" );
	made.intake.busy = false;
	workshop::shell_defaults_changed ( made, reload );
	report.same ( reload.count ( ), 2, "then load again everything in the folder" );
	changes [ 0 ].path = stock::text ( "art/import.defaults" );
	os::file_save ( stock::path_join ( bench.game, "art/import.defaults" ), "not defaults", 12 );
	workshop::shell_files_changed ( made, bench.game, changes, reload );
	workshop::shell_defaults_changed ( made, reload );
	report.expect ( reload.count ( ) == 1 && reload [ 0 ] == stock::path_join ( bench.game, "art/hero.png" ), "and only what is in it" );
	report.expect ( made.status.find ( "art/import.defaults does not start with lathe defaults 1" ) >= 0, made.status.get ( ) );

}

void tests::cooking_inspector_changes_a_picked_file ( check& report ) {

	cooking_bench bench;
	journal_bench scene;
	workshop::project opened;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < content::folder_default > defaults;
	stock::list < uint8_t > bytes;
	stock::writer said;
	stock::text why;
	fonts::face font;

	if ( !cooking_make ( bench, report ) || !report.expect ( workshop::project_open ( bench.project_file, opened, why ), why.get ( ) ) )
		return;

	stock::text art = stock::path_join ( bench.game, "art" );
	stock::text hero = stock::path_join ( art, "hero.png" );

	journal_bench_start ( scene );
	workshop::actions_builtin ( registry );
	at.doc = &scene.doc;
	at.game = &opened;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &scene.doc, registry, at, &font, true );
	workshop::views_content_pick ( made, hero, workshop::listing_kind::PICTURE );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !report.expect ( shell_node ( made, gui::node_kind::TEXT, "Largest side" ) && shell_node ( made, gui::node_kind::CHOICE, "Full" ), "the inspector shows a picked picture's settings" ) )
		return;

	shell_click ( made, gui::node_kind::CHOICE, "Full" );
	report.expect ( made.ui.popup_options.count ( ) == 9 && made.ui.popup_options [ 3 ] == "128", "with every value the setting has" );
	made.ui.popup_done = made.ui.popup_id;
	made.ui.popup_pick = 3;
	made.ui.popup_id = 0;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "128" ) && made.log.back ( ).starts ( "import_set name=\"largest\" value=\"128\"" ), "a pick is written and shown at once" );
	shell_click ( made, gui::node_kind::BUTTON, "Use the folder's setting" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Full" ), "and goes back with one click" );
	shell_click ( made, gui::node_kind::TAB, "All in art" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::CHECK, nullptr );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( content::defaults_load ( art, defaults, why ) && content::defaults_value ( defaults, content::asset_kind::PICTURE, "edges" ), "the folder's page sets the default for all in it" );

	int32_t notes = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( notes, 0, said.get ( ) );
	shell_click ( made, gui::node_kind::BUTTON, "Back to the selection" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.tuning.path.empty ( ) && !shell_node ( made, gui::node_kind::TEXT, "Largest side" ), "the scene's selection comes back" );

}

void tests::cooking_tests ( suite& into ) {

	into.add ( "cooking_settings_come_from_the_file_then_its_folders", cooking_settings_come_from_the_file_then_its_folders );
	into.add ( "cooking_shapes_pictures_by_their_settings", cooking_shapes_pictures_by_their_settings );
	into.add ( "cooking_shapes_sounds_by_their_settings", cooking_shapes_sounds_by_their_settings );
	into.add ( "cooking_does_the_work_once", cooking_does_the_work_once );
	into.add ( "cooking_shares_what_was_made", cooking_shares_what_was_made );
	into.add ( "cooking_makes_the_same_bytes_twice", cooking_makes_the_same_bytes_twice );
	into.add ( "cooking_activity_is_told", cooking_activity_is_told );
	into.add ( "cooking_packs_hold_what_was_made", cooking_packs_hold_what_was_made );
	into.add ( "cooking_refuses_damaged_files", cooking_refuses_damaged_files );
	into.add ( "cooking_actions_set_files_folders_and_presets", cooking_actions_set_files_folders_and_presets );
	into.add ( "cooking_inspector_changes_a_picked_file", cooking_inspector_changes_a_picked_file );

}