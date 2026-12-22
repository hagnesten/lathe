#include "tests/atlas_tests/atlas_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "content/links/links.h"
#include "graphics/pictures/pictures.h"
#include "image/aseprite/sheet/sheet.h"
#include "image/png/png.h"
#include "ship/bundle/bundle.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "workshop/views/content/content.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text tests::atlas_sample ( bool listed ) {

	const char* names [ 3 ] = { "walk_1.png", "walk_2.png", "stand.png" };
	const char* frames [ 3 ] = {
		"\"frame\": { \"x\": 0, \"y\": 0, \"w\": 2, \"h\": 3 }, \"rotated\": false, \"trimmed\": true, \"spriteSourceSize\": { \"x\": 1, \"y\": 1, \"w\": 2, \"h\": 3 }, \"sourceSize\": { \"w\": 4, \"h\": 4 }, \"duration\": 50",
		"\"frame\": { \"x\": 2, \"y\": 0, \"w\": 2, \"h\": 3 }, \"rotated\": true, \"trimmed\": true, \"spriteSourceSize\": { \"x\": 0, \"y\": 1, \"w\": 2, \"h\": 3 }, \"sourceSize\": { \"w\": 4, \"h\": 4 }, \"duration\": 50",
		"\"frame\": { \"x\": 0, \"y\": 3, \"w\": 2, \"h\": 1 }, \"duration\": 100"
	};
	stock::writer out;

	out.add ( listed ? "{ \"frames\": [" : "{ \"frames\": {" );

	for ( int32_t i = 0; i < 3; i++ ) {

		out.add ( i == 0 ? " " : ", " );

		if ( listed )
			out.add ( "{ \"filename\": \"" ).add ( names [ i ] ).add ( "\", " ).add ( frames [ i ] ).add ( " }" );
		else
			out.letter ( '"' ).add ( names [ i ] ).add ( "\": { " ).add ( frames [ i ] ).add ( " }" );

	}

	out.add ( listed ? " ]" : " }" ).add ( ", \"meta\": { \"image\": \"hero.png\", \"scale\": \"1\"" );

	if ( listed )
		out.add ( ", \"frameTags\": [ { \"name\": \"back\", \"from\": 0, \"to\": 1, \"direction\": \"reverse\", \"repeat\": \"2\" } ]" );

	return out.add ( " } }" ).take ( );

}

void tests::atlas_sheet ( image::picture& out ) {

	out.create ( 5, 4, image::layout::RGBA8 );

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 5; x++ ) {

			uint8_t* at = out.row ( y ) + x * 4;

			at [ 0 ] = static_cast < uint8_t > ( x * 10 + y );
			at [ 1 ] = 0;
			at [ 2 ] = 0;
			at [ 3 ] = 255;

		}

}

void tests::atlas_reads_both_kinds_of_file ( check& report ) {

	for ( int32_t listed = 0; listed < 2; listed++ ) {

		stock::text letters = atlas_sample ( listed == 1 );
		image::atlas read;
		stock::text why;

		if ( !report.expect ( image::atlas_read ( letters.get ( ), letters.size ( ), read, why ), why.empty ( ) ? ( listed == 1 ? "frames in a list are read" : "frames by name are read" ) : why.get ( ) ) )
			continue;

		report.expect ( read.frames.count ( ) == 3 && read.image == "hero.png" && read.width == 4 && read.height == 4 && read.frames [ 0 ].name == "walk_1.png" && read.frames [ 0 ].duration == 50 && read.frames [ 1 ].turned && read.frames [ 1 ].to.y == 1 && read.frames [ 2 ].width == 2, "with their places, sizes, times and the picture's name" );
		report.expect ( read.tags.count ( ) == 1 && read.tags [ 0 ].to == 1 && ( listed == 1 ? read.tags [ 0 ].name == "back" && read.tags [ 0 ].direction == ASEPRITE_REVERSE && read.tags [ 0 ].repeat == 2 : read.tags [ 0 ].name == "walk" ), listed == 1 ? "and its tag, direction and repeats" : "and numbered names make a clip" );

	}

}

void tests::atlas_turns_and_places_what_was_packed ( check& report ) {

	stock::text letters = atlas_sample ( false );
	image::atlas read;
	image::picture sheet;
	image::picture one;
	image::aseprite_file file;
	image::aseprite_sheet laid;
	stock::text why;
	bool right = true;

	atlas_sheet ( sheet );

	if ( !report.expect ( image::atlas_read ( letters.get ( ), letters.size ( ), read, why ) && image::atlas_picture ( read, sheet, "walk_2", one, why ) && one.width == 4 && one.height == 4, why.empty ( ) ? "a frame is cut out by its name, its trimmed edges put back" : why.get ( ) ) )
		return;

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 4; x++ ) {

			bool inside = x < 2 && y >= 1;
			int32_t red = ( 2 + 2 - ( y - 1 ) ) * 10 + x;

			right = right && one.row ( y ) [ x * 4 + 3 ] == ( inside ? 255 : 0 ) && ( !inside || one.row ( y ) [ x * 4 ] == red );

		}

	report.expect ( right, "one packed on its side stands up again" );

	if ( !report.expect ( image::atlas_frames ( read, sheet, file, why ) && image::aseprite_sheet_make ( file, -1, laid, why ), why.empty ( ) ? "its frames are laid out as a sheet" : why.get ( ) ) )
		return;

	report.expect ( laid.clips.count ( ) == 2 && laid.clips [ 1 ].name == "walk" && laid.clips [ 1 ].count == 2 && laid.clips [ 1 ].rate == 20.0f, "a clip at the speed its frames' times give" );
	report.expect ( laid.pixels.row ( 1 ) [ 4 ] == 0 && laid.pixels.row ( 1 ) [ 7 ] == 255 && laid.pixels.row ( 0 ) [ 7 ] == 0 && laid.pixels.row ( 2 ) [ 4 ] == 1, "each frame where it was before it was trimmed" );
	report.expect ( !image::atlas_picture ( read, sheet, "run", one, why ) && why == "the sprite sheet has no frame named run", "a name that is not there is said" );

}

void tests::atlas_makes_clips_from_numbered_names ( check& report ) {

	const char* names [ 7 ] = { "hero/run 1.png", "hero/run 10.png", "hero/run 2.png", "coin.png", "jump-01", "jump-02", "7" };
	image::atlas made;

	for ( const char* name : names ) {

		image::atlas_frame one;

		one.name = stock::text ( name );
		made.frames.push ( one );

	}

	image::atlas_tags_named ( made );
	report.expect ( made.tags.count ( ) == 2 && made.tags [ 0 ].name == "run" && made.tags [ 0 ].from == 0 && made.tags [ 0 ].to == 2 && made.tags [ 1 ].name == "jump" && made.tags [ 1 ].from == 4 && made.tags [ 1 ].to == 5, "numbered names make a clip each" );
	report.expect ( made.frames [ 1 ].name == "hero/run 2.png" && made.frames [ 2 ].name == "hero/run 10.png" && made.frames [ 3 ].name == "coin.png" && made.frames [ 6 ].name == "7", "played by number, 2 before 10" );

}

void tests::atlas_refuses_damaged_files ( check& report ) {

	stock::text good = atlas_sample ( true );
	stock::random_state random = stock::random_seeded ( 5 );
	image::picture sheet;
	image::atlas read;
	stock::text outside ( "{ \"frames\": { \"a\": { \"frame\": { \"x\": -1, \"y\": 0, \"w\": 2, \"h\": 2 } } } }" );
	stock::text why;
	int32_t taken = 0;

	atlas_sheet ( sheet );
	report.expect ( !image::atlas_read ( "{ \"tiles\": 3 }", 14, read, why ) && why == "this JSON file is not a sprite sheet: it has no frames", "a file of something else is refused by name" );
	report.expect ( !image::atlas_read ( outside.get ( ), outside.size ( ), read, why ) && why == "the frame a has no whole place and size in the picture", "and so is a frame left of the picture" );

	for ( int32_t size = 0; size < good.size ( ); size++ )
		if ( image::atlas_read ( good.get ( ), size, read, why ) )
			taken++;

	report.expect ( taken == 0, "a file cut anywhere is refused" );

	for ( int32_t round = 0; round < ATLAS_TESTS_ROUNDS; round++ ) {

		stock::list < char > hurt;
		image::aseprite_file file;
		image::aseprite_sheet laid;
		int32_t hits = 1 + static_cast < int32_t > ( stock::random_below ( random, 3 ) );

		hurt.add ( good.get ( ), good.size ( ) );

		for ( int32_t i = 0; i < hits; i++ ) {

			char& letter = hurt [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( hurt.count ( ) ) ) ) ];

			letter = letter >= '0' && letter <= '9' ? static_cast < char > ( '0' + stock::random_below ( random, 10 ) ) : stock::random_below ( random, 4 ) == 0 ? static_cast < char > ( stock::random_next ( random ) ) : letter;

		}

		if ( image::atlas_read ( hurt.data ( ), hurt.count ( ), read, why ) && image::atlas_frames ( read, sheet, file, why ) && image::aseprite_sheet_make ( file, -1, laid, why ) )
			taken++;

	}

	report.expect ( taken > 0 && taken < ATLAS_TESTS_ROUNDS, "changed letters are refused, or give a sheet whose frames lie inside the picture" );

}

void tests::atlas_makes_sprites_and_ships_with_its_picture ( check& report ) {

	stock::text root;
	stock::text why;
	image::picture sheet;
	stock::list < uint8_t > png;
	stock::list < uint8_t > rgba;
	stock::list < stock::text > named;
	content::asset_links links;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	int32_t width = 0;
	int32_t height = 0;

	if ( !report.expect ( os::folder_temp_make ( "lathe-atlas", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	atlas_sheet ( sheet );
	image::png_write ( sheet, png );
	os::folder_create ( stock::path_join ( root, "art" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	os::file_replace ( stock::path_join ( root, "art/hero.png" ), png );
	build_write ( root, "art/hero.json", atlas_sample ( false ).get ( ) );
	build_write ( root, "art/settings.json", "{ \"speed\": 3 }" );
	game.file = stock::path_join ( root, "project/test.project" );
	game.folder = stock::path_parent ( game.file );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_sheet path=\"art/hero.json\" clip=walk pixels=4" );
	world::entity one = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );

	if ( report.expect ( one.valid ( ) && world::world_has ( bench.game, one, bench.game.types.sprite_2d ), made.message.get ( ) ) ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, world::world_read ( bench.game, one, bench.game.types.sprite_2d ), 8 );
		report.expect ( stock::text ( world::store_text ( bench.game.data, handle ) ) == "art/hero.png#frames=hero.json", "the sprite shows the picture cut by the file beside it" );
		report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "flipbook_clip id=" ).add ( made.value ).add ( " clip=all" ).get ( ) ).fine, "and takes the file's other clips" );

	}

	made = workshop::actions_command ( registry, at, "entity_create_sheet path=\"art/settings.json\"" );
	report.expect ( !made.fine && made.message == "the file cannot be read: this JSON file is not a sprite sheet: it has no frames", "another JSON file is refused with the reason" );
	report.expect ( graphics::pictures_load ( stock::path_join ( root, "art/hero.png#frames=hero.json" ), PICTURES_FULL_SIDE, width, height, rgba ) && width == 12 && height == 12, "the game loads the frames as a sheet" );
	report.expect ( graphics::pictures_load ( stock::path_join ( root, "art/hero.png#frames=hero.json,stand" ), PICTURES_FULL_SIDE, width, height, rgba ) && width == 2 && height == 1 && rgba [ 0 ] == 3, "or one of them by name" );
	report.expect ( !graphics::pictures_load ( stock::path_join ( root, "art/hero.png#frames=other.json" ), PICTURES_FULL_SIDE, width, height, rgba ), "and nothing when the file is not there" );
	ship::ship_scene_files ( stock::text ( "lathe scene 1\n@1 entity\n@1 sprite_2d.picture \"art/hero.png#frames=hero.json,stand\"\n" ), named );
	report.expect ( named.count ( ) == 2 && named [ 0 ] == "art/hero.png" && named [ 1 ] == "art/hero.json", "both files ship" );
	os::folder_create ( stock::path_join ( root, "module" ) );
	build_write ( root, "module/rules.cpp", "const char* shown = \"art/hero.png#frames=hero.json,stand\";\n" );

	int32_t code = content::links_scan ( links, stock::path_normalize ( root ) ) ? content::links_find ( links, stock::path_join ( stock::path_normalize ( root ), "module/rules.cpp" ) ) : -1;

	report.expect ( code >= 0 && links.files [ code ].uses.count ( ) == 2, "and code that names a frame uses both" );
	report.expect ( workshop::views_content_open_line ( stock::text ( "art/hero.json" ) ) == "entity_create_sheet path=\"art/hero.json\"", "a double click on the file makes the sprite" );
	os::folder_remove_tree ( root );

}

void tests::atlas_tests ( suite& into ) {

	into.add ( "atlas_reads_both_kinds_of_file", atlas_reads_both_kinds_of_file );
	into.add ( "atlas_turns_and_places_what_was_packed", atlas_turns_and_places_what_was_packed );
	into.add ( "atlas_makes_clips_from_numbered_names", atlas_makes_clips_from_numbered_names );
	into.add ( "atlas_refuses_damaged_files", atlas_refuses_damaged_files );
	into.add ( "atlas_makes_sprites_and_ships_with_its_picture", atlas_makes_sprites_and_ships_with_its_picture );

}