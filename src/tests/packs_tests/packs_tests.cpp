#include "tests/packs_tests/packs_tests.h"
#include "tests/block_packing_tests/block_packing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "content/settings/defaults/defaults.h"
#include "content/cooking/serving/serving.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "models/outfits/paging/paging.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::packs_cloth ( image::picture& out, int32_t across, int32_t down ) {

	out.create ( across, down, image::layout::RGBA8 );
	out.srgb = true;

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < across; x++ ) {

			float weave = stock::sin ( static_cast < float > ( x ) * 0.35f ) * stock::sin ( static_cast < float > ( y ) * 0.35f );
			const uint8_t pixel [ 4 ] = { static_cast < uint8_t > ( 150.0f + weave * 60.0f ), static_cast < uint8_t > ( 90.0f + weave * 40.0f ), static_cast < uint8_t > ( 60 + y * 80 / down ), 255 };

			stock::bytes_copy ( out.row ( y ) + x * 4, pixel, 4 );

		}

	}

}

bool tests::packs_begin ( check& report, packs_case& one ) {

	image::picture cloth;
	stock::list < uint8_t > file;
	const char* words = "lathe material 1\npicture \"cloth.png\"\nrough 1\n";

	packs_cloth ( cloth, PACKS_TEST_SIDE, PACKS_TEST_SIDE );

	bool fine = os::folder_temp_make ( "lathe-packs", one.root ) == os::file_error::NONE && image::png_write ( cloth, file );

	fine = fine && os::file_replace ( stock::path_join ( one.root, "cloth.png" ), file ) == os::file_error::NONE;
	fine = fine && os::file_replace ( stock::path_join ( one.root, "cloth.material" ), words, stock::length ( words ) ) == os::file_error::NONE;
	fine = fine && graphics::packs_start ( one.crew, stock::path_join ( one.root, PACKS_FOLDER ), graphics::pack_care::GOOD, 3 );

	return report.expect ( fine, "a folder with a material and its picture is made, and three threads pack for it" );

}

bool tests::packs_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	packs_case& one = *static_cast < packs_case* > ( given );
	graphics::mesh_drawer& drawer = paint.meshes;
	graphics::scene_view view;
	stock::matrix4 both = stock::orthographic ( -1.0f, 1.0f, -1.0f, 1.0f, 0.1f, 10.0f ) * stock::translation ( { 0.0f, 0.0f, -3.0f } );
	stock::matrix4 place = stock::scaling ( { 2.0f, 2.0f, 0.01f } );
	graphics::mesh_item pane;

	paint.content_root = one.root;
	paint.packs = one.packs ? &one.crew : nullptr;

	if ( one.frame > 0 ) {

		one.forms.push ( gpu::texture_about ( paint.on, drawer.picture_files [ 0 ].texture )->pixels );
		graphics::packs_wait ( one.crew );

	}

	if ( one.frame == 2 ) {

		models::material changed = drawer.looks [ 0 ].look;

		changed.packing = models::material_packing::SMALL;
		graphics::materials_show ( drawer, stock::name ( "cloth.material" ), changed );

	}

	one.frame++;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.light.output = MESH_OUTPUT_ALBEDO;
	stock::bytes_copy ( pane.model, &place, 64 );
	pane.material = stock::name ( "cloth.material" );
	view.items.push ( pane );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, PACKS_TEST_SIDE, PACKS_TEST_SIDE );

}

bool tests::packs_draw ( check& report, gpu::device on, packs_case& one, int32_t frames, stock::list < uint8_t >& pixels ) {

	stock::text why;

	one.frame = 0;
	one.forms.clear ( );

	return report.expect ( graphics::offscreen_draw ( on, PACKS_TEST_SIDE, PACKS_TEST_SIDE, nullptr, packs_fill, &one, pixels, why, frames ), why.empty ( ) ? "the material is drawn" : why.get ( ) );

}

stock::text tests::packs_forms ( const packs_case& one, const char* said ) {

	stock::writer out;

	out.add ( said ).add ( ":" );

	for ( gpu::format form : one.forms )
		out.letter ( ' ' ).add ( gpu::format_about ( form ).name );

	return out.take ( );

}

int32_t tests::packs_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, float& mean ) {

	int64_t total = 0;
	int32_t worst = 0;

	for ( int32_t i = 0; i < a.count ( ) && i < b.count ( ); i++ ) {

		int32_t away = stock::abs ( a [ i ] - b [ i ] );

		worst = stock::max ( worst, away );
		total += away;

	}

	mean = static_cast < float > ( total ) / static_cast < float > ( stock::max ( a.count ( ), 1 ) );

	return worst;

}

void tests::packs_look ( check& report, gpu::device on ) {

	packs_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > small;
	stock::list < uint8_t > fine;
	float mean = 0.0f;

	if ( !packs_begin ( report, one ) )
		return;

	one.packs = false;

	bool drawn = packs_draw ( report, on, one, 1, plain );

	one.packs = true;
	drawn = drawn && packs_draw ( report, on, one, 5, small );
	report.expect ( drawn && one.forms.count ( ) == 4 && one.forms [ 0 ] == gpu::format::RGBA8_SRGB && one.forms [ 1 ] == gpu::format::BC7_SRGB && one.forms [ 2 ] == gpu::format::RGBA8_SRGB && one.forms [ 3 ] == gpu::format::BC1_SRGB, packs_forms ( one, "a picture is shown as it is until its fine packing is ready, and again after its material asks for a small one" ).get ( ) );
	drawn = drawn && packs_draw ( report, on, one, 2, fine );
	report.expect ( drawn && one.forms.count ( ) == 1 && one.forms [ 0 ] == gpu::format::BC7_SRGB, packs_forms ( one, "once packed, the next start shows the packed picture from its first frame" ).get ( ) );

	int32_t worst = packs_apart ( plain, fine, mean );

	report.expect ( drawn && worst <= 4 && mean < 0.7f, stock::writer ( ).add ( "packed fine, no channel is more than " ).number ( worst ).add ( " of 255 off, " ).fixed ( mean, 2 ).add ( " on average" ).take ( ).get ( ) );
	worst = packs_apart ( plain, small, mean );
	report.expect ( drawn && worst <= 20 && mean < 3.0f, stock::writer ( ).add ( "packed small, no channel is more than " ).number ( worst ).add ( " of 255 off, " ).fixed ( mean, 2 ).add ( " on average" ).take ( ).get ( ) );
	graphics::packs_stop ( one.crew );
	os::folder_remove_tree ( one.root );

}

bool tests::packs_make ( const stock::list < image::picture >& levels, image::block_kind kind, graphics::pack_care care, graphics::packed_picture& out ) {

	graphics::pack_band band;

	if ( !graphics::packs_ready ( levels, kind, care, out ) )
		return false;

	for ( band.level = 0; band.level < levels.count ( ); band.level++ ) {

		band.rows = ( levels [ band.level ].height + 3 ) / 4;
		graphics::packs_band ( levels, band, out );
		band.at += image::packing_bytes ( kind, levels [ band.level ].width, levels [ band.level ].height );

	}

	return true;

}

void tests::packs_files_hold_every_size ( check& report ) {

	image::picture cloth;
	image::picture back;
	stock::list < image::picture > levels;
	graphics::packed_picture made;
	graphics::packed_picture read;
	stock::text root;
	stock::text key ( "one" );
	stock::list < uint8_t > file;
	int64_t at = 0;
	int32_t worst = 0;

	packs_cloth ( cloth, 37, 21 );

	bool fine = os::folder_temp_make ( "lathe-packs", root ) == os::file_error::NONE && graphics::packs_levels ( cloth, levels ) && packs_make ( levels, image::block_kind::FINE, graphics::pack_care::GOOD, made );

	report.expect ( fine && levels.count ( ) == 6 && made.bytes.count ( ) == ( 10 * 6 + 5 * 3 + 3 * 2 + 1 + 1 + 1 ) * 16, "a picture 37 by 21 is packed in six sizes of 60, 15, 6, 1, 1 and 1 blocks" );
	fine = fine && graphics::packs_save ( root, key, made ) && graphics::packs_load ( root, key, read );
	report.expect ( fine && read.head.width == 37 && read.head.height == 21 && read.head.levels == 6 && read.head.srgb == 1 && read.bytes.count ( ) == made.bytes.count ( ) && stock::bytes_equal ( read.bytes.data ( ), made.bytes.data ( ), made.bytes.count ( ) ), "and read back as it was" );

	for ( int32_t level = 0; fine && level < levels.count ( ); level++ ) {

		const image::picture& from = levels [ level ];

		fine = block_packing_shown ( read.bytes.data ( ) + at, read.bytes.count ( ) - at, image::block_kind::FINE, from.width, from.height, back );
		at += image::packing_bytes ( image::block_kind::FINE, from.width, from.height );

		for ( int32_t y = 0; fine && y < from.height; y++ )
			for ( int32_t x = 0; x < from.width * 4; x++ )
				worst = stock::max ( worst, stock::abs ( back.row ( y ) [ x ] - from.row ( y ) [ x ] ) );

	}

	report.expect ( fine && worst <= 8, stock::writer ( ).add ( "every size is within " ).number ( worst ).add ( " of 255 of its picture" ).take ( ).get ( ) );
	fine = os::file_load ( graphics::packs_path ( root, key ), file ) == os::file_error::NONE;
	os::file_replace ( graphics::packs_path ( root, key ), file.data ( ), file.count ( ) - 1 );
	report.expect ( fine && !graphics::packs_load ( root, key, read ), "a file cut short is not read" );
	file [ 20 ] = 255;
	os::file_replace ( graphics::packs_path ( root, key ), file );
	report.expect ( !graphics::packs_load ( root, key, read ), "nor one whose size does not match what it holds" );
	os::folder_remove_tree ( root );

}

void tests::packs_choose_blocks_a_card_reads ( check& report ) {

	const models::material_packing fine = models::material_packing::FINE;
	const models::material_packing small = models::material_packing::SMALL;
	gpu::features can;

	report.expect ( graphics::packs_blocks ( can, fine ) == graphics::pack_blocks::COUNT, "a card that reads no blocks gets none" );
	can.compression_astc = true;
	report.expect ( graphics::packs_blocks ( can, fine ) == graphics::pack_blocks::SQUARES && graphics::packs_blocks ( can, small ) == graphics::pack_blocks::SQUARES, "one with ASTC alone gets it for everything" );
	can.compression_etc2 = true;
	report.expect ( graphics::packs_blocks ( can, fine ) == graphics::pack_blocks::SQUARES && graphics::packs_blocks ( can, small ) == graphics::pack_blocks::HALVES, "one with ETC2 too gets that where pictures are to be small" );
	can.compression_astc = false;
	report.expect ( graphics::packs_blocks ( can, fine ) == graphics::pack_blocks::HALVES, "and without ASTC for the fine ones too" );
	can.compression_bc = true;
	report.expect ( graphics::packs_blocks ( can, fine ) == graphics::pack_blocks::PAIRS, "BC goes before both" );

}
void tests::packs_crew_makes_the_same_files ( check& report ) {

	packs_case one;
	const models::material_packing hows [ 2 ] = { models::material_packing::FINE, models::material_packing::SMALL };
	const image::block_kind kinds [ 2 ] = { image::block_kind::FINE, image::block_kind::COLOR };
	stock::list < uint8_t > source;
	stock::list < uint8_t > broken;
	image::picture cloth;
	stock::list < image::picture > levels;

	if ( !packs_begin ( report, one ) )
		return;

	bool fine = os::file_load ( stock::path_join ( one.root, "cloth.png" ), source ) == os::file_error::NONE && graphics::packs_open ( source, true, cloth ) && graphics::packs_levels ( cloth, levels );

	broken.add ( source.data ( ), 40 );
	graphics::packs_ask ( one.crew, stock::text ( "broken" ), broken, true, hows [ 0 ] );

	for ( models::material_packing how : hows )
		graphics::packs_ask ( one.crew, graphics::packs_key ( source, true, how ), source, true, how );

	graphics::packs_wait ( one.crew );

	for ( int32_t i = 0; i < 2; i++ ) {

		graphics::packed_picture alone;
		graphics::packed_picture together;
		stock::text key = graphics::packs_key ( source, true, hows [ i ] );
		bool same = fine && packs_make ( levels, kinds [ i ], graphics::pack_care::GOOD, alone ) && graphics::packs_step ( one.crew, key ) == graphics::pack_step::DONE && graphics::packs_find ( one.crew, key, together );

		report.expect ( same && alone.bytes.count ( ) == together.bytes.count ( ) && stock::bytes_equal ( alone.bytes.data ( ), together.bytes.data ( ), alone.bytes.count ( ) ), i == 0 ? "three threads pack a picture into the same bytes as one" : "and into the same small ones" );

	}

	report.expect ( graphics::packs_step ( one.crew, stock::text ( "broken" ) ) == graphics::pack_step::FAILED && !os::file_exists ( graphics::packs_path ( one.crew.folder, stock::text ( "broken" ) ) ), "a file that is no picture fails and leaves nothing" );
	report.expect ( one.crew.jobs.empty ( ), "what is finished takes no memory" );
	report.expect ( os::file_exists ( stock::path_join ( one.crew.folder, ".gitignore" ) ), "Git leaves the packed files out" );
	one.crew.care = graphics::pack_care::BEST;

	graphics::packed_picture old;

	report.expect ( !graphics::packs_find ( one.crew, graphics::packs_key ( source, true, hows [ 0 ] ), old ), "a picture packed with other care is packed again" );
	graphics::packs_stop ( one.crew );
	os::folder_remove_tree ( one.root );

}

void tests::packs_pictures_change_places_when_ready ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	packs_look ( report, on );
	gpu::device_close ( on );

}

void tests::packs_pictures_match_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "packs_pictures_match_on_the_graphics_card", report, session ) )
		return;

	packs_look ( report, session.device );
	gpu_end ( session );

}

void tests::packs_ship_with_the_game ( check& report ) {

	packs_case one;
	ship::ship_request asked;
	ship::ship_result made;
	stock::list < content::folder_default > settings;
	stock::list < uint8_t > source;
	graphics::packed_picture packed;
	graphics::pack_crew player;
	content::serving_hold served;
	stock::text why;

	if ( !packs_begin ( report, one ) )
		return;

	graphics::packs_stop ( one.crew );
	asked.name = stock::text ( "Cloth" );
	asked.content = one.root;
	asked.out = stock::path_join ( one.root, "out" );
	asked.pictures = graphics::pack_care::QUICK;
	content::defaults_set ( settings, content::asset_kind::PICTURE, "largest", "32" );

	bool fine = content::defaults_save ( one.root, settings, why ) && os::folder_ready ( asked.out );

	served.open ( one.root );
	fine = fine && ship::ship_files ( asked, stock::text ( "lathe scene 1\n@1 entity\n@1 material_3d.file \"cloth.material\"\n" ), made ) && ship::ship_pack ( asked, made );
	served.close ( );
	report.expect ( fine && ship::player_mount ( asked.out, asked.name, why ), fine ? why.get ( ) : made.problem.get ( ) );
	report.same ( made.packed.count ( ), 3, "the game's pack holds the material, its picture and the picture packed" );
	fine = content::mounting_load ( stock::path_join ( asked.out, "cloth.png" ), source ) == os::file_error::NONE;
	player.folder = stock::path_join ( asked.out, PACKS_SHIPPED );
	player.care = graphics::pack_care::BEST;
	report.expect ( fine && graphics::packs_find ( player, graphics::packs_key ( source, true, models::material_packing::FINE ), packed ) && packed.head.width == 32, "and the shipped game finds it, as small as the picture's settings make it" );
	content::mounting_drop ( asked.out );
	os::folder_remove_tree ( one.root );

}

void tests::packs_keep_the_numbers_of_bumps ( check& report ) {

	image::picture flat;
	image::picture bumps;
	image::picture shown;
	image::picture page;
	stock::list < uint8_t > file;
	stock::list < image::picture > pages;
	models::model made;
	models::model_image kept;
	models::model_part part;

	report.expect ( flat.create ( 4, 4, image::layout::RGB8 ), "a small picture is made" );
	flat.srgb = false;

	for ( int32_t y = 0; y < 4; y++ )
		for ( int32_t x = 0; x < 12; x++ )
			flat.row ( y ) [ x ] = x % 3 == 2 ? 255 : 128;

	report.expect ( image::png_write ( flat, file ) && graphics::packs_open ( file, false, bumps ) && graphics::packs_open ( file, true, shown ), "a file that says its numbers are light opens as bumps and as a color" );
	report.expect ( !bumps.empty ( ) && bumps.row ( 2 ) [ 4 ] == 128 && bumps.row ( 2 ) [ 5 ] == 128 && bumps.row ( 2 ) [ 6 ] == 255 && !bumps.srgb, "bumps keep their numbers, so flat stays flat" );
	report.expect ( !shown.empty ( ) && shown.row ( 2 ) [ 4 ] == 188 && shown.srgb, "a color is turned into the numbers screens use" );
	kept.bytes = file;
	made.images.push ( kept );
	made.images.push ( kept );
	part.image = 0;
	part.bumps = 1;
	made.parts.push ( part );
	models::outfits_pictures ( made, pages );
	report.expect ( pages.count ( ) == 2 && pages [ 0 ].row ( 1 ) [ 0 ] == 188 && pages [ 1 ].row ( 1 ) [ 0 ] == 128, "and so do the pictures an outfit is painted from" );

}

void tests::packs_tests ( suite& into ) {

	into.add ( "packs_files_hold_every_size", packs_files_hold_every_size );
	into.add ( "packs_choose_blocks_a_card_reads", packs_choose_blocks_a_card_reads );
	into.add ( "packs_crew_makes_the_same_files", packs_crew_makes_the_same_files );
	into.add ( "packs_pictures_change_places_when_ready", packs_pictures_change_places_when_ready );
	into.add ( "packs_pictures_match_on_the_graphics_card", packs_pictures_match_on_the_graphics_card );
	into.add ( "packs_ship_with_the_game", packs_ship_with_the_game );
	into.add ( "packs_keep_the_numbers_of_bumps", packs_keep_the_numbers_of_bumps );

}