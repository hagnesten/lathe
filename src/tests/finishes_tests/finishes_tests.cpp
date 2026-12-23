#include "tests/finishes_tests/finishes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "play/finishing/finishing.h"
#include "play/solids/solids.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

models::finishing tests::finishes_asked ( const char* paint ) {

	models::finishing made;

	made.material = stock::name ( "base.material" );
	made.paint = stock::name ( paint );
	made.detail = MATERIALS_TEST_SIZE;

	return made;

}

bool tests::finishes_ready ( check& report, materials_case& one ) {

	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	const uint8_t black [ 4 ] = { 0, 0, 0, 255 };
	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };

	if ( !materials_begin ( report, one ) )
		return false;

	bool written = materials_picture ( one, "left.tga", "aabb", white, black ) && materials_picture ( one, "outer.tga", "abba", white, black ) && materials_picture ( one, "green.tga", "aaaa", green, green );

	written = written && materials_write ( one, "base.material", "lathe material 1\ncolor 1 0 0 1\nmetal 1\nrough 0.25\n" ) && materials_write ( one, "blue.material", "lathe material 1\ncolor 0 0 1 1\nrough 0.75\n" ) && materials_write ( one, "half.material", "lathe material 1\nfrom \"blue.material\"\ncover \"left.tga\"\n" ) && materials_write ( one, "worn.material", "lathe material 1\nfrom \"blue.material\"\nworn \"outer.tga\"\n" ) && materials_write ( one, "bands.material", "lathe material 1\npicture \"left.tga\"\nvary_place 1\n" ) && materials_write ( one, "still.material", "lathe material 1\npicture \"left.tga\"\n" );
	one.items.push ( materials_pane ( "", 2.0f, 0.0f ) );

	return report.expect ( written, "a red metal item, blue paints and a green sticker are written" );

}

bool tests::finishes_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	finishes_case& one = *static_cast < finishes_case* > ( given );

	one.most = stock::max ( one.most, paint.meshes.finishing.bytes );
	one.baked = paint.meshes.finishing.baked;

	if ( one.drawn.frame < FINISHES_TEST_FRAMES && !one.shown [ one.drawn.frame ].empty ( ) )
		one.drawn.items [ 0 ].material = one.shown [ one.drawn.frame ];

	bool fine = materials_fill ( paint, list, &one.drawn );

	if ( one.budget > 0 )
		paint.meshes.finishing.budget = one.budget;

	return fine;

}

bool tests::finishes_run ( check& report, gpu::device on, finishes_case& one, int32_t frames, stock::list < uint8_t >& pixels ) {

	stock::text why;

	one.drawn.frame = 0;
	one.most = 0;

	bool drawn = graphics::offscreen_draw ( on, MATERIALS_TEST_SIZE, MATERIALS_TEST_SIZE, nullptr, finishes_fill, &one, pixels, why, frames );

	return report.expect ( drawn, why.empty ( ) ? "the finishes are drawn" : why.get ( ) );

}

void tests::finishes_names_hold_what_they_are_made_of ( check& report ) {

	models::finishing asked = finishes_asked ( "paints/camo.material" );
	models::finishing read;

	asked.wear = 0.25f;
	asked.seed = -2147483647 - 1;
	asked.stickers [ 1 ].picture = stock::name ( "stars.png" );
	asked.stickers [ 1 ].place [ 0 ] = -0.5f;
	asked.stickers [ 1 ].place [ 3 ] = 30.5f;
	asked.stickers [ 1 ].scrape = 1.0f;

	stock::name made = models::finishing_name ( asked );

	report.expect ( made == stock::name ( "base.material|paints/camo.material|256|-2147483648|64|358|stars.png|-512|512|256|31232|1024" ), made.get ( ) );
	report.expect ( models::finishing_is ( made ) && !models::finishing_is ( asked.material ) && models::finishing_read ( made, read ), "it is told from a plain material and read back" );
	report.expect ( read.material == asked.material && read.paint == asked.paint && read.wear == 0.25f && read.seed == asked.seed && read.detail == 64 && read.stickers [ 0 ].picture == asked.stickers [ 1 ].picture && read.stickers [ 0 ].place [ 0 ] == -0.5f && read.stickers [ 0 ].place [ 3 ] == 30.5f && read.stickers [ 0 ].scrape == 1.0f, "with every value the same" );

	asked.wear = 0.2501f;
	report.expect ( models::finishing_name ( asked ) == made, "wear closer than a thousandth is the same finish" );
	report.expect ( models::finishing_name ( finishes_asked ( "" ) ) == stock::name ( "base.material" ), "an item with no paint and no sticker keeps its material" );
	report.expect ( !models::finishing_read ( stock::name ( "a|b" ), read ) && !models::finishing_read ( stock::name ( "a|b|1|2|64|9|c.png|1" ), read ), "a name with parts missing is refused" );

}

void tests::finishes_cover_and_wear_off ( check& report ) {

	const char* paints [ 4 ] = { "half.material", "half.material", "worn.material", "blue.material" };
	const float wears [ 4 ] = { 0.0f, 1.0f, 0.5f, 0.0f };
	const int32_t columns [ 4 ] [ 4 ] = { { 8, 23, 40, 55 }, { 8, 23, 40, 55 }, { 7, 24, 39, 56 }, { 8, 23, 40, 55 } };
	const bool painted [ 4 ] [ 4 ] = { { true, true, false, false }, { false, false, false, false }, { false, true, true, false }, { true, true, true, true } };
	const char* says [ 4 ] = { "new paint covers the half its picture allows:", "worn to nothing, the red item shows:", "half worn, it is gone from the white edges of its picture and whole in the black middle:", "and without a picture it covers everything:" };
	finishes_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !finishes_ready ( report, one.drawn ) )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		models::finishing asked = finishes_asked ( paints [ i ] );
		stock::writer said;
		bool right = true;

		asked.wear = wears [ i ];
		one.shown [ 0 ] = models::finishing_name ( asked );

		if ( !finishes_run ( report, on, one, 1, pixels ) )
			break;

		said.add ( says [ i ] );

		for ( int32_t band = 0; band < 4; band++ ) {

			int32_t x = columns [ i ] [ band ];

			materials_say_a_pixel ( pixels, x, said );
			right = right && materials_near ( pixels, x, painted [ i ] [ band ] ? 0 : 255, 0, painted [ i ] [ band ] ? 255 : 0, 1 );

		}

		report.expect ( right, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.drawn.root );

}

void tests::finishes_differ_by_seed ( check& report ) {

	finishes_case one;
	stock::list < uint8_t > first;
	stock::list < uint8_t > again;
	stock::list < uint8_t > other;
	stock::list < uint8_t > still [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !finishes_ready ( report, one.drawn ) )
		return;

	models::finishing asked = finishes_asked ( "bands.material" );

	asked.seed = 7;
	one.shown [ 0 ] = models::finishing_name ( asked );

	bool drawn = finishes_run ( report, on, one, 1, first ) && finishes_run ( report, on, one, 1, again );

	asked.seed = 8;
	one.shown [ 0 ] = models::finishing_name ( asked );
	drawn = drawn && finishes_run ( report, on, one, 1, other );

	for ( int32_t i = 0; drawn && i < 2; i++ ) {

		asked = finishes_asked ( "still.material" );
		asked.seed = 7 + i;
		one.shown [ 0 ] = models::finishing_name ( asked );
		drawn = finishes_run ( report, on, one, 1, still [ i ] );

	}

	report.expect ( drawn && materials_apart ( first, again ) == 0 && materials_apart ( first, other ) == 255, "one seed always places a pattern the same way and another one elsewhere" );
	report.expect ( drawn && materials_apart ( still [ 0 ], still [ 1 ] ) == 0, "a paint that may not vary looks the same with any seed" );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.drawn.root );

}

void tests::finishes_carry_stickers ( check& report ) {

	const float turns [ 3 ] = { 0.0f, 45.0f, 0.0f };
	const float scrapes [ 3 ] = { 0.0f, 0.0f, 1.0f };
	const bool stuck [ 3 ] [ 4 ] = { { false, true, true, false }, { true, true, true, true }, { false, false, false, false } };
	const int32_t places [ 4 ] = { 6, 9, 22, 25 };
	const char* says [ 3 ] = { "a sticker a quarter wide, a quarter across, covers columns 8 to 23:", "turned by 45 degrees it reaches 11 columns to each side of its middle:", "and scraped off it is gone:" };
	finishes_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !finishes_ready ( report, one.drawn ) )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		models::finishing asked = finishes_asked ( "blue.material" );
		stock::writer said;
		bool right = true;

		asked.stickers [ 2 ].picture = stock::name ( "green.tga" );
		asked.stickers [ 2 ].place [ 0 ] = 0.25f;
		asked.stickers [ 2 ].place [ 3 ] = turns [ i ];
		asked.stickers [ 2 ].scrape = scrapes [ i ];
		one.shown [ 0 ] = models::finishing_name ( asked );

		if ( !finishes_run ( report, on, one, 1, pixels ) )
			break;

		said.add ( says [ i ] );

		for ( int32_t p = 0; p < 4; p++ ) {

			materials_say_a_pixel ( pixels, places [ p ], said );
			right = right && materials_near ( pixels, places [ p ], 0, stuck [ i ] [ p ] ? 255 : 0, stuck [ i ] [ p ] ? 0 : 255, 1 );

		}

		report.expect ( right, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.drawn.root );

}

void tests::finishes_are_painted_once_and_kept_in_a_budget ( check& report ) {

	const int32_t seeds [ 3 ] [ FINISHES_TEST_FRAMES ] = { { 0, 0, 0, 0, 0, 0 }, { 0, 1, 0, 1, 0, 1 }, { 0, 1, 2, 0, 1, 2 } };
	const int32_t wanted [ 3 ] = { 1, 2, 5 };
	const char* says [ 3 ] = { "a finish that stays in view is painted once", "two that take turns fit in a budget for two and are painted once each", "a third pushes out the one unseen for longest, so each is painted anew when it comes back" };
	finishes_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !finishes_ready ( report, one.drawn ) )
		return;

	one.budget = graphics::finishes_bytes ( MATERIALS_TEST_SIZE ) * 2;

	for ( int32_t i = 0; i < 3; i++ ) {

		for ( int32_t f = 0; f < FINISHES_TEST_FRAMES; f++ ) {

			models::finishing asked = finishes_asked ( "bands.material" );

			asked.seed = seeds [ i ] [ f ];
			one.shown [ f ] = models::finishing_name ( asked );

		}

		if ( !finishes_run ( report, on, one, FINISHES_TEST_FRAMES, pixels ) )
			break;

		report.same ( one.baked, wanted [ i ], says [ i ] );
		report.expect ( one.most <= one.budget && one.most > 0, stock::writer ( ).add ( "within its budget: " ).number ( one.most ).add ( " of " ).number ( one.budget ).add ( " bytes" ).take ( ).get ( ) );

	}

	models::finishing large = finishes_asked ( "blue.material" );

	large.detail = MATERIALS_TEST_SIZE * 4;
	one.shown [ 0 ] = models::finishing_name ( large );
	one.shown [ 1 ] = one.shown [ 0 ];

	if ( finishes_run ( report, on, one, 2, pixels ) )
		report.expect ( one.baked == 1 && one.most == graphics::finishes_bytes ( MATERIALS_TEST_SIZE ) && materials_near ( pixels, 32, 0, 0, 255, 1 ), stock::writer ( ).add ( "one too large for the whole budget is painted once at a size that fits: " ).number ( one.baked ).add ( " times, " ).number ( one.most ).add ( " bytes" ).take ( ).get ( ) );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.drawn.root );

}

void tests::finishes_follow_their_files ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !finishes_ready ( report, one ) )
		return;

	materials_write ( one, "one.material", "lathe material 1\ncolor 0 0 1 1\n" );
	one.later = "lathe material 1\ncolor 0 1 0 1\n";
	one.items [ 0 ].material = models::finishing_name ( finishes_asked ( "one.material" ) );

	if ( materials_draw ( report, on, one, pixels, 1 ) )
		report.expect ( materials_near ( pixels, 32, 0, 0, 255, 1 ), "an item is painted blue" );

	if ( materials_draw ( report, on, one, pixels, 2 ) )
		report.expect ( materials_near ( pixels, 32, 0, 255, 0, 1 ), "and green once its paint's file says so" );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::finishes_come_from_entities ( check& report ) {

	const float plain [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	world::world game;
	graphics::solid_batch kept;
	stock::list < graphics::mesh_item > items;
	lathe::finish_3d finish;
	world::store_handle paint;
	world::store_handle picture;

	world::world_start ( game );
	materials_kept ( game, "base.material", 0.0f, plain );

	world::entity one = materials_kept ( game, "base.material", 0.0f, plain );

	world::store_text_set ( game.data, paint, "blue.material" );
	world::store_text_set ( game.data, picture, "green.tga" );
	world::cells_hold ( finish.paint, paint );
	world::cells_hold ( finish.sticker_4, picture );
	finish.wear = 0.5f;
	finish.seed = 3;
	finish.detail = 5000;
	finish.place_4 = { 0.25f, 0.75f, 0.5f, 90.0f };
	finish.scrape = { 0.0f, 0.0f, 0.0f, 0.125f };
	world::cells_put ( game, one, game.types.finish_3d, finish );
	play::solids_gather ( game, kept );
	play::finishing_gather ( game, { }, LATHE_LAYERS_ALL, items );
	report.expect ( graphics::batches_count ( kept ) == 1 && items.count ( ) == 1, "a mesh with a finish is drawn by itself, and the one without stays with the kept ones" );
	report.expect ( items.count ( ) == 1 && items [ 0 ].material == stock::name ( "base.material|blue.material|512|3|4096|358|green.tga|256|768|512|92160|128" ), items.empty ( ) ? "nothing was gathered" : items [ 0 ].material.get ( ) );
	items.clear ( );

	int64_t taken = stock::memory_cache_taken ( );

	play::finishing_gather ( game, { }, LATHE_LAYERS_ALL, items );
	report.expect ( items.count ( ) == 1 && stock::memory_cache_taken ( ) == taken, "the next frame gathers it without taking memory" );

}

void tests::finishes_match_on_the_graphics_card ( check& report ) {

	const uint8_t dark [ 4 ] = { 40, 60, 30, 255 };
	const uint8_t light [ 4 ] = { 150, 140, 90, 255 };
	finishes_case one;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;

	if ( !finishes_ready ( report, one.drawn ) )
		return;

	materials_picture ( one.drawn, "camo.tga", "abab", dark, light );
	materials_write ( one.drawn, "camo.material", "lathe material 1\npicture \"camo.tga\"\nrough 0.6\ntiling 1.5 1.5\nvary_size 0.3\nvary_turn 180\nvary_place 1\nworn_edge 0.4\n" );

	models::finishing asked = finishes_asked ( "camo.material" );

	asked.wear = 0.45f;
	asked.seed = 12;
	asked.detail = 256;
	asked.stickers [ 0 ].picture = stock::name ( "green.tga" );
	asked.stickers [ 0 ].place [ 3 ] = 20.0f;
	asked.stickers [ 0 ].scrape = 0.3f;
	one.shown [ 0 ] = models::finishing_name ( asked );
	one.drawn.light.output = MESH_OUTPUT_LIT;
	one.drawn.light.ambient [ 1 ] = 0.2f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && finishes_run ( report, on, one, 1, plain );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "finishes_match_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = finishes_run ( report, session.device, one, 1, pixels );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 3 ? 1 : 0;

		report.expect ( drawn && apart < plain.count ( ) / 200, stock::writer ( ).add ( "a worn pattern and its sticker look the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 3 apart" ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.drawn.root );

}

void tests::finishes_leave_nothing_when_half_made ( check& report ) {

	graphics::mesh_drawer drawer;
	graphics::material_slot one;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		int32_t before = gpu::objects_alive ( on );

		drawer.on = on;
		report.expect ( graphics::finishes_make ( drawer, one, 64 ) && gpu::objects_alive ( on ) == before + 2, "a finish is two pictures" );
		gpu::texture_destroy ( on, one.finish.color );
		one.finish.color = gpu::texture ( );
		graphics::finishes_drop ( drawer, one.finish );
		report.same ( gpu::objects_alive ( on ), before, "one whose color could not be made gives its surface back" );
		report.expect ( drawer.finishing.bytes == 0, "and takes nothing from the budget" );

	}

	gpu::device_close ( on );

}

void tests::finishes_tests ( suite& into ) {
	into.add ( "finishes_names_hold_what_they_are_made_of", finishes_names_hold_what_they_are_made_of );
	into.add ( "finishes_cover_and_wear_off", finishes_cover_and_wear_off );
	into.add ( "finishes_differ_by_seed", finishes_differ_by_seed );
	into.add ( "finishes_carry_stickers", finishes_carry_stickers );
	into.add ( "finishes_are_painted_once_and_kept_in_a_budget", finishes_are_painted_once_and_kept_in_a_budget );
	into.add ( "finishes_leave_nothing_when_half_made", finishes_leave_nothing_when_half_made );
	into.add ( "finishes_follow_their_files", finishes_follow_their_files );
	into.add ( "finishes_come_from_entities", finishes_come_from_entities );
	into.add ( "finishes_match_on_the_graphics_card", finishes_match_on_the_graphics_card );

}