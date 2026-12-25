#include "tests/pages_tests/pages_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "content/packs/mounting/mounting.h"
#include "content/parts/parts.h"
#include "graphics/boards/boards.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/packs/packs.h"
#include "graphics/pictures/pictures.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "graphics/pages/pages.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/timing/timing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text tests::pages_name ( int32_t which ) {

	return stock::text ( stock::writer ( ).add ( "piece_" ).number ( which ).add ( ".png" ).get ( ) );

}

bool tests::pages_picture ( const pages_stage& stage, int32_t which, int32_t width, int32_t height, uint32_t seed ) {

	stock::random_state luck = stock::random_seeded ( seed );
	image::picture made;
	stock::list < uint8_t > png;

	made.create ( width, height, image::layout::RGBA8 );

	for ( int64_t i = 0; i < made.bytes ( ); i++ )
		made.pixels [ i ] = static_cast < uint8_t > ( i % 4 == 3 ? 255 : 40 + stock::random_below ( luck, 216 ) );

	return image::png_write ( made, png ) && os::file_replace ( stock::path_join ( stage.bench.root, pages_name ( which ) ), png.data ( ), png.count ( ) ) == os::file_error::NONE;

}

bool tests::pages_start ( check& report, pages_stage& stage ) {

	const float turn = 0.4f;

	if ( !lineup_start ( report, stage.bench ) )
		return false;

	for ( int32_t i = 0; i < PAGES_TEST_PICTURES; i++ ) {

		if ( !report.expect ( pages_picture ( stage, i, 3 + i * 7 % 30, 2 + i * 11 % 40, 100 + i ), "a picture is written" ) )
			return false;

		world::entity one = lineup_sprite ( stage.bench, i % 8 * 2.0 - 7.0, i / 8 * 1.8 - 3.6, 0.0, pages_name ( i ).get ( ) );

		const float size [ 2 ] = { 1.3711f + static_cast < float > ( i ) * 0.0137f, 1.2917f + static_cast < float > ( i ) * 0.0113f };
		lathe::sprite_2d look;

		stock::bytes_copy ( &look, world::world_read ( stage.bench.game, one, stage.bench.game.types.sprite_2d ), sizeof ( look ) );
		look.smooth = i / 8 % 2 == 1;
		lineup_put ( stage.bench.game, one, stage.bench.game.types.sprite_2d, &look, sizeof ( look ) );
		lineup_put ( stage.bench.game, one, stage.bench.game.types.scale_2d, size, 8 );

		if ( i % 5 == 0 )
			lineup_put ( stage.bench.game, one, stage.bench.game.types.rotation_2d, &turn, 4 );

	}

	return true;

}

bool tests::pages_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	pages_stage& stage = *static_cast < pages_stage* > ( given );

	graphics::pictures_sharing ( paint.pictures, stage.pages );

	if ( stage.changes && stage.frame == 1 ) {

		pages_picture ( stage, 3, 60, 50, 900 );
		pages_picture ( stage, 4, 300, 20, 901 );
		graphics::canvas_reload ( paint, stock::path_join ( stage.bench.root, pages_name ( 3 ) ) );
		graphics::canvas_reload ( paint, stock::path_join ( stage.bench.root, pages_name ( 4 ) ) );

	}

	stage.frame++;

	bool fine = lineup_fill ( paint, list, &stage.bench );

	stage.draws = paint.sheaf_draws.count ( );
	stage.paged = 0;

	for ( const graphics::picture_slot& slot : paint.pictures.slots )
		stage.paged += slot.spot.page >= 0 ? 1 : 0;

	return fine;

}

bool tests::pages_shot ( check& report, pages_stage& stage, gpu::device on, bool pages, bool together, int32_t frames, stock::list < uint8_t >& pixels ) {

	stock::text why;

	stage.pages = pages;
	stage.frame = 0;
	stage.bench.output.sheaf = together ? code::screen_sheaf : nullptr;

	return report.expect ( graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, pages_fill, &stage, pixels, why, frames ), stock::writer ( ).add ( "the sprites draw " ).add ( why ).get ( ) );

}

int32_t tests::pages_differ ( const stock::list < uint8_t >& one, const stock::list < uint8_t >& other ) {

	int32_t differs = 0;
	int32_t painted = 0;

	if ( one.count ( ) != other.count ( ) )
		return -1;

	for ( int32_t i = 0; i < one.count ( ); i += 4 ) {

		bool same = true;

		for ( int32_t c = 0; c < 4; c++ )
			same = same && stock::abs ( one [ i + c ] - other [ i + c ] ) <= PAGES_TEST_SLACK;

		differs += same ? 0 : 1;
		painted += one [ i ] != 0 ? 1 : 0;

	}

	return painted > 1000 ? differs : -1;

}

void tests::pages_never_overlap ( check& report ) {

	graphics::page_set set;
	stock::random_state luck = stock::random_seeded ( 7 );
	stock::list < graphics::page_spot > taken;
	int32_t outside = 0;
	int32_t overlaps = 0;

	for ( int32_t i = 0; i < PAGES_TEST_SPOTS; i++ ) {

		int32_t width = 1 + static_cast < int32_t > ( stock::random_below ( luck, 90 ) );
		int32_t height = 1 + static_cast < int32_t > ( stock::random_below ( luck, 90 ) );
		graphics::page_spot spot;

		if ( i % 3 == 2 && !taken.empty ( ) ) {

			int32_t which = static_cast < int32_t > ( stock::random_below ( luck, static_cast < uint32_t > ( taken.count ( ) ) ) );

			graphics::pages_give_back ( set, taken [ which ] );
			taken.remove_fast ( which );

		}

		if ( !graphics::pages_reuse ( set, width, height, spot ) && !graphics::pages_shelve ( set, width, height, spot ) ) {

			set.pages.push ( gpu::texture ( ) );
			graphics::pages_shelve ( set, width, height, spot );

		}

		outside += spot.page >= 0 && spot.width >= width && spot.height >= height && spot.x >= 0 && spot.y >= 0 && spot.x + spot.width <= PAGES_SIDE && spot.y + spot.height <= PAGES_SIDE ? 0 : 1;

		for ( const graphics::page_spot& other : taken )
			overlaps += spot.page == other.page && spot.x < other.x + other.width && other.x < spot.x + spot.width && spot.y < other.y + other.height && other.y < spot.y + spot.height ? 1 : 0;

		taken.push ( spot );

	}

	report.same ( outside, 0, "every picture gets a spot large enough, inside its page" );
	report.same ( overlaps, 0, "and no two share a pixel, though spots are given back and used again" );
	report.expect ( set.pages.count ( ) <= 2, "a few hundred small pictures fit on two pages" );
	report.expect ( !graphics::pages_fit ( PAGES_PICTURE_MOST + 1, 4 ) && graphics::pages_fit ( PAGES_PICTURE_MOST, PAGES_PICTURE_MOST ), "a picture wider than a spot may be keeps its own texture" );

}

void tests::pages_draw_many_pictures_in_one_call ( check& report ) {

	pages_stage stage;
	stock::list < uint8_t > shared;
	stock::list < uint8_t > apart;
	stock::list < uint8_t > single;

	if ( !pages_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && pages_shot ( report, stage, on, true, true, 2, shared ) ) {

		report.same ( stage.paged, PAGES_TEST_PICTURES, "every small picture has a spot on a page" );
		report.expect ( stage.draws <= 5, "sprites with forty different pictures are one call for each change between smooth and crisp" );
		pages_shot ( report, stage, on, false, true, 2, apart );
		report.same ( stage.draws, PAGES_TEST_PICTURES, "with the pages off each picture is a call of its own" );
		report.same ( pages_differ ( shared, apart ), 0, "and no pixel looks different" );
		pages_shot ( report, stage, on, true, false, 1, single );
		report.same ( pages_differ ( shared, single ), 0, "sprites sent one by one look the same from the pages too" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::pages_follow_changed_files ( check& report ) {

	pages_stage stage;
	stock::list < uint8_t > before;
	stock::list < uint8_t > changed;
	stock::list < uint8_t > fresh;

	if ( !pages_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && pages_shot ( report, stage, on, true, true, 1, before ) ) {

		stage.changes = true;
		pages_shot ( report, stage, on, true, true, 3, changed );
		report.same ( stage.paged, PAGES_TEST_PICTURES - 1, "a picture that grew too large leaves its page, and one that only grew gets a new spot" );
		stage.changes = false;
		pages_shot ( report, stage, on, false, true, 1, fresh );
		report.expect ( pages_differ ( before, changed ) > 0, "a file that changes shows at once, though no sprite did" );
		report.same ( pages_differ ( changed, fresh ), 0, "and looks as if it had been so from the start" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::pages_are_a_setting ( check& report ) {

	play::timing set;
	play::timing back;
	stock::lines_writer written;
	stock::lines_document document;
	stock::text why;

	report.expect ( set.picture_pages && play::timing_set ( set, stock::text ( "picture_pages" ), stock::text ( "off" ), why ) && !set.picture_pages, "the pages are on, and turned off by name" );
	play::timing_write ( set, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, back, why ) && !back.picture_pages, "which is kept in the file" );
	report.expect ( !play::timing_set ( set, stock::text ( "picture_pages" ), stock::text ( "some" ), why ) && !set.picture_pages, "and anything but on or off is refused" );

}

bool tests::pages_png ( const stock::text& root, const stock::text& name, int32_t width, int32_t height, uint32_t seed ) {

	stock::random_state luck = stock::random_seeded ( seed );
	stock::text file = stock::path_join ( root, name );
	image::picture made;
	stock::list < uint8_t > png;

	made.create ( width, height, image::layout::RGBA8 );

	for ( int64_t i = 0; i < made.bytes ( ); i++ )
		made.pixels [ i ] = static_cast < uint8_t > ( stock::random_below ( luck, 256 ) );

	return os::folder_ready ( stock::path_parent ( file ) ) && image::png_write ( made, png ) && os::file_replace ( file, png.data ( ), png.count ( ) ) == os::file_error::NONE;

}

bool tests::pages_same_loaded ( const stock::text& one, const stock::text& other ) {

	stock::list < uint8_t > first;
	stock::list < uint8_t > second;
	int32_t width = 0;
	int32_t height = 0;
	int32_t wide = 0;
	int32_t high = 0;

	if ( !graphics::pictures_load ( one, PICTURES_FULL_SIDE, width, height, first ) || !graphics::pictures_load ( other, PICTURES_FULL_SIDE, wide, high, second ) )
		return false;

	return width == wide && height == high && first.count ( ) == second.count ( ) && stock::bytes_equal ( first.data ( ), second.data ( ), first.count ( ) );

}

void tests::pages_ship_ready_made ( check& report ) {

	stock::text root;
	stock::text why;
	ship::ship_request asked;
	ship::ship_result made;
	stock::writer scene;
	int32_t same = 0;

	if ( !report.expect ( os::folder_temp_make ( "lathe-pages", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text game = stock::path_join ( root, "game" );

	scene.add ( "lathe scene 1\n" );

	for ( int32_t i = 0; i < PAGES_TEST_PICTURES; i++ ) {

		pages_png ( game, pages_name ( i ), 3 + i * 7 % 30, 2 + i * 11 % 40, 500 + i );
		scene.add ( "@" ).number ( i + 1 ).add ( " entity\n@" ).number ( i + 1 ).add ( " sprite_2d.picture \"" ).add ( pages_name ( i ) ).add ( "\"\n" );

	}

	pages_png ( game, stock::text ( "wide.png" ), 300, 20, 900 );
	pages_png ( game, stock::text ( "later/moon.png" ), 20, 20, 901 );
	scene.add ( "@90 entity\n@90 sprite_2d.picture \"wide.png\"\n@91 entity\n@91 sprite_2d.picture \"later/moon.png\"\n" );
	asked.name = stock::text ( "Pages" );
	asked.content = game;
	asked.out = stock::path_join ( root, "1.0" );
	content::parts_add ( asked.parts, stock::text ( "later" ), stock::text ( "later" ), why );

	stock::text level = scene.take ( );
	bool fine = ship::ship_files ( asked, level, made ) && ship::ship_pack ( asked, made ) && ship::player_mount ( asked.out, asked.name, why ) && ship::player_mount ( asked.out, stock::text ( "later" ), why, stock::text ( "later" ) );
	stock::text packed = stock::path_join ( asked.out, PACKS_SHIPPED );

	report.expect ( fine && graphics::boards_open ( packed ), fine ? "the shipped game has its small pictures on ready pages" : made.problem.empty ( ) ? why.get ( ) : made.problem.get ( ) );

	for ( int32_t i = 0; i < PAGES_TEST_PICTURES; i++ )
		same += pages_same_loaded ( stock::path_join ( asked.out, pages_name ( i ) ), stock::path_join ( game, pages_name ( i ) ) ) ? 1 : 0;

	report.same ( same, PAGES_TEST_PICTURES, "each comes off its page as its file would be read" );
	report.same ( static_cast < int32_t > ( graphics::boards_given ( ) ), PAGES_TEST_PICTURES, "and none of their files was opened" );
	report.expect ( pages_same_loaded ( stock::path_join ( asked.out, "wide.png" ), stock::path_join ( game, "wide.png" ) ) && pages_same_loaded ( stock::path_join ( asked.out, "later/moon.png" ), stock::path_join ( game, "later/moon.png" ) ) && graphics::boards_given ( ) == PAGES_TEST_PICTURES, "a large picture and one of a part are read from their own files" );
	graphics::boards_close ( packed );
	report.expect ( pages_same_loaded ( stock::path_join ( asked.out, pages_name ( 5 ) ), stock::path_join ( game, pages_name ( 5 ) ) ), "without the pages the files are read" );
	content::mounting_drop ( asked.out );

	pages_png ( game, pages_name ( 5 ), 12, 12, 902 );
	asked.since = asked.out;
	asked.out = stock::path_join ( root, "1.1" );
	made = ship::ship_result ( );
	fine = ship::ship_files ( asked, level, made ) && ship::ship_pack ( asked, made ) && ship::player_mount ( asked.out, asked.name, why );
	packed = stock::path_join ( asked.out, PACKS_SHIPPED );
	report.expect ( fine && graphics::boards_open ( packed ) && pages_same_loaded ( stock::path_join ( asked.out, pages_name ( 5 ) ), stock::path_join ( game, pages_name ( 5 ) ) ) && graphics::boards_given ( ) == 1, fine ? "a patch brings the changed picture on its page" : made.problem.empty ( ) ? why.get ( ) : made.problem.get ( ) );
	graphics::boards_close ( packed );
	content::mounting_drop ( asked.out );

	asked.since = stock::text ( );
	asked.out = stock::path_join ( root, "plain" );
	asked.time.picture_pages = false;
	made = ship::ship_result ( );
	fine = ship::ship_files ( asked, level, made ) && ship::ship_pack ( asked, made ) && ship::player_mount ( asked.out, asked.name, why );
	report.expect ( fine && !graphics::boards_open ( stock::path_join ( asked.out, PACKS_SHIPPED ) ), "a project with the pages off ships none" );
	content::mounting_drop ( asked.out );
	os::folder_remove_tree ( root );

}

void tests::pages_refuse_a_damaged_list ( check& report ) {

	stock::text root;
	stock::list < graphics::board_picture > pictures;
	stock::list < stock::text > names;
	stock::list < graphics::board_spot > spots;
	stock::list < uint8_t > bytes;
	stock::random_state luck = stock::random_seeded ( 346 );
	int32_t outside = 0;

	if ( !report.expect ( os::folder_temp_make ( "lathe-pages", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	for ( int32_t i = 0; i < 12; i++ ) {

		graphics::board_picture& one = pictures.push ( graphics::board_picture ( ) );

		one.path = pages_name ( i );
		one.spot.hash = stock::random_below ( luck, 1000000 );
		one.spot.size = 100 + i;
		one.spot.width = 8 + i;
		one.spot.height = 9;
		one.pixels.resize ( one.spot.width * one.spot.height * 4 );
		stock::bytes_fill ( one.pixels.data ( ), static_cast < uint8_t > ( i ), one.pixels.count ( ) );

	}

	bool fine = graphics::boards_make ( root, pictures, names ) && os::file_load ( stock::path_join ( root, BOARDS_LIST ), bytes ) == os::file_error::NONE;

	report.expect ( fine && names.count ( ) == 2 && graphics::boards_read ( bytes, spots ) && spots.count ( ) == 12, "twelve pictures share one page and are listed" );

	for ( int32_t size = 0; fine && size < bytes.count ( ); size++ ) {

		stock::list < uint8_t > cut;

		cut.add ( bytes.data ( ), size );
		outside += graphics::boards_read ( cut, spots ) ? 1 : 0;

	}

	report.same ( outside, 0, "a list cut short anywhere is refused" );
	outside = 0;

	for ( int32_t i = 0; fine && i < 4000; i++ ) {

		stock::list < uint8_t > hurt = bytes;

		hurt [ static_cast < int32_t > ( stock::random_below ( luck, static_cast < uint32_t > ( hurt.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( luck, 256 ) );

		if ( !graphics::boards_read ( hurt, spots ) )
			continue;

		for ( const graphics::board_spot& one : spots )
			outside += one.x + one.width > PAGES_SIDE || one.y + one.height > PAGES_SIDE || one.board >= BOARDS_MOST ? 1 : 0;

	}

	report.same ( outside, 0, "and no damaged list points outside a page" );
	os::folder_remove_tree ( root );

}

void tests::pages_tests ( suite& into ) {

	into.add ( "pages_never_overlap", pages_never_overlap );
	into.add ( "pages_draw_many_pictures_in_one_call", pages_draw_many_pictures_in_one_call );
	into.add ( "pages_follow_changed_files", pages_follow_changed_files );
	into.add ( "pages_are_a_setting", pages_are_a_setting );
	into.add ( "pages_ship_ready_made", pages_ship_ready_made );
	into.add ( "pages_refuse_a_damaged_list", pages_refuse_a_damaged_list );

}