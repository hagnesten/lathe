#include "tests/shelves_tests/shelves_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

graphics::mesh_lamp tests::shelves_lamp ( int32_t kind, float x, float y, float z, uint64_t key ) {

	graphics::mesh_lamp made;

	made.kind = kind;
	made.shadows = true;
	made.range = 5.0f;
	made.position [ 0 ] = x;
	made.position [ 1 ] = y;
	made.position [ 2 ] = z;
	made.key = key;

	return made;

}

bool tests::shelves_apart ( const graphics::mesh_light& light ) {

	for ( int32_t a = 0; a < light.lamp_tiles.count ( ); a++ ) {

		const float* one = light.lamp_tiles [ a ].place;

		if ( one [ 0 ] < 0.0f || one [ 1 ] < 0.0f || one [ 0 ] + one [ 2 ] > 1.0f || one [ 1 ] + one [ 2 ] > 1.0f )
			return false;

		for ( int32_t b = a + 1; b < light.lamp_tiles.count ( ); b++ ) {

			const float* other = light.lamp_tiles [ b ].place;

			if ( one [ 0 ] < other [ 0 ] + other [ 2 ] && other [ 0 ] < one [ 0 ] + one [ 2 ] && one [ 1 ] < other [ 1 ] + other [ 2 ] && other [ 1 ] < one [ 1 ] + one [ 2 ] )
				return false;

		}

	}

	return true;

}

void tests::shelves_give_near_lamps_more ( check& report ) {

	graphics::mesh_light light;
	graphics::lamp_shelf shelf;
	const float eye [ 3 ] = { };

	light.lamps.push ( shelves_lamp ( MESH_LAMP_SPOT, 1.0f, 0.0f, 0.0f, 1 ) );
	light.lamps.push ( shelves_lamp ( MESH_LAMP_SPOT, 20.0f, 0.0f, 0.0f, 2 ) );
	light.lamps.push ( shelves_lamp ( MESH_LAMP_POINT, 30.0f, 0.0f, 0.0f, 3 ) );
	light.lamps.push ( shelves_lamp ( MESH_LAMP_SPOT, 100.0f, 0.0f, 0.0f, 4 ) );
	light.lamps [ 2 ].shadows = false;
	graphics::shelves_lay ( shelf, light, eye, 500.0f );

	bool sized = light.lamp_tiles.count ( ) == 3 && light.lamp_tiles [ 0 ].place [ 2 ] == 0.5f && light.lamp_tiles [ 1 ].place [ 2 ] == 0.125f && light.lamp_tiles [ 2 ].place [ 2 ] == 0.0625f;

	report.expect ( shelf.size == SHELF_SMALL && sized, "lamps 1, 20 and 100 m away get 1024, 256 and 128 texels of a map 2048 across" );
	report.expect ( light.lamps [ 2 ].shadow_first == -1 && light.lamps [ 2 ].shadow_tiles == 0 && light.lamps [ 3 ].shadow_first == 2, "and one without shadows takes none" );
	report.expect ( light.lamp_tiles [ 0 ].place [ 3 ] == 1.0f / 1024.0f, "each says how wide its texels are" );

}

void tests::shelves_keep_places_as_the_eye_walks ( check& report ) {

	graphics::mesh_light light;
	graphics::lamp_shelf shelf;
	stock::list < float > before;
	int32_t moved = 0;
	bool whole = true;

	for ( int32_t i = 0; i < 60; i++ )
		light.lamps.push ( shelves_lamp ( MESH_LAMP_POINT, static_cast < float > ( i ) * 4.0f, 0.0f, 0.0f, static_cast < uint64_t > ( i + 1 ) ) );

	for ( int32_t step = 0; step < 200; step++ ) {

		const float eye [ 3 ] = { static_cast < float > ( step ), 1.0f, 3.0f };

		graphics::shelves_lay ( shelf, light, eye, 900.0f );
		whole = whole && light.lamp_tiles.count ( ) == 360 && shelves_apart ( light );

		for ( int32_t t = 0; whole && t < 360; t++ ) {

			const float* place = light.lamp_tiles [ t ].place;

			if ( step > 0 )
				moved += stock::bytes_equal ( before.data ( ) + t * 4, place, 16 ) ? 0 : 1;

		}

		before.clear ( );

		for ( const graphics::lamp_tile& one : light.lamp_tiles )
			before.add ( one.place, 4 );

	}

	report.expect ( whole && shelf.size == SHELF_LARGE, "sixty point lamps all have their six places, none over another, at every meter of a 200 m walk" );
	report.expect ( whole && moved < 200 * 6 * 4, stock::writer ( ).add ( "and fewer than four lamps a meter change places: " ).number ( moved ).add ( " places in all" ).get ( ) );

}

void tests::shelves_fill_up_in_order ( check& report ) {

	graphics::mesh_light light;
	graphics::lamp_shelf shelf;
	const float eye [ 3 ] = { };
	bool right = true;

	for ( int32_t i = 0; i < 200; i++ )
		light.lamps.push ( shelves_lamp ( MESH_LAMP_POINT, static_cast < float > ( i % 20 ), static_cast < float > ( i / 20 ), -5.0f, static_cast < uint64_t > ( i + 1 ) ) );

	graphics::shelves_lay ( shelf, light, eye, 900.0f );

	for ( int32_t i = 0; i < 200; i++ )
		right = right && ( light.lamps [ i ].shadow_first >= 0 ) == ( i < 170 );

	report.expect ( right && light.lamp_tiles.count ( ) == 1020 && shelves_apart ( light ), stock::writer ( ).add ( "of two hundred point lamps the first 170 have shadows, 128 texels a side: " ).number ( light.lamp_tiles.count ( ) ).add ( " of 1024 places are taken" ).get ( ) );

}

bool tests::shelves_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	shelves_case& from = *static_cast < shelves_case* > ( given );

	from.draws [ from.one.frame ] = paint.meshes.shadow_draws;

	if ( from.one.frame > 0 ) {

		from.one.items [ 0 ].model [ 13 ] += from.item_step;
		from.one.light.origin [ 0 ] += static_cast < double > ( from.eye_step );

		for ( graphics::mesh_item& item : from.one.items )
			item.model [ 12 ] -= from.eye_step;

		for ( graphics::mesh_lamp& lamp : from.one.light.lamps )
			lamp.position [ 0 ] -= from.eye_step;

	}

	return materials_fill ( paint, list, &from.one );

}

void tests::shelves_draw_only_what_changed ( check& report ) {

	const char* kinds [ 3 ] = { "when nothing moves the two lamps are drawn once", "a ball that moves under one lamp is drawn for that one alone", "and none is drawn for an eye that walks" };
	const float item_steps [ 3 ] = { 0.0f, 0.02f, 0.0f };
	const float eye_steps [ 3 ] = { 0.0f, 0.0f, 0.125f };
	const int32_t again [ 3 ] = { 0, 1, 0 };
	gpu::device on = reference_device_open ( report );

	for ( int32_t kind = 0; gpu::device_valid ( on ) && kind < 3; kind++ ) {

		shelves_case from;
		stock::list < uint8_t > pixels;
		stock::text why;
		stock::writer said;

		if ( !materials_begin ( report, from.one ) )
			break;

		from.item_step = item_steps [ kind ];
		from.eye_step = eye_steps [ kind ];

		for ( int32_t side = 0; side < 2; side++ ) {

			graphics::mesh_item ball = materials_pane ( "", 0.3f, 0.0f );
			float across = side == 0 ? -1.0f : 1.0f;

			ball.shape = graphics::solid::SPHERE;
			ball.model [ 12 ] = across;
			from.one.items.push ( ball );
			from.one.light.lamps.push ( shelves_lamp ( MESH_LAMP_SPOT, across, 0.0f, 2.0f, static_cast < uint64_t > ( side + 1 ) ) );
			from.one.light.lamps [ side ].outer = 0.95f;

		}

		bool drawn = graphics::offscreen_draw ( on, from.one.size, from.one.size, nullptr, shelves_fill, &from, pixels, why, SHELVES_TEST_FRAMES );
		bool right = drawn && from.draws [ 1 ] == 2;

		said.add ( kinds [ kind ] ).letter ( ':' );

		for ( int32_t f = 1; f < SHELVES_TEST_FRAMES; f++ ) {

			right = right && ( f == 1 || from.draws [ f ] - from.draws [ f - 1 ] == again [ kind ] );
			said.letter ( ' ' ).number ( from.draws [ f ] );

		}

		report.expect ( right, said.get ( ) );
		os::folder_remove_tree ( from.one.root );

	}

	gpu::device_close ( on );

}

void tests::shelves_crowd ( materials_case& one ) {

	one.light.output = MESH_OUTPUT_LIT;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	one.items.push ( materials_pane ( "", 2.0f, 0.0f ) );
	one.items [ 0 ].rough = 1.0f;

	for ( int32_t i = 0; i < SHELVES_TEST_ACROSS * SHELVES_TEST_ACROSS; i++ ) {

		float x = static_cast < float > ( i % SHELVES_TEST_ACROSS - 2 ) * 0.36f;
		float y = static_cast < float > ( i / SHELVES_TEST_ACROSS - 2 ) * 0.36f;
		graphics::mesh_item screen = materials_pane ( "", 0.06f, 0.3f );
		graphics::mesh_lamp lamp = shelves_lamp ( MESH_LAMP_SPOT, x, y, 0.6f, static_cast < uint64_t > ( i + 1 ) );

		screen.model [ 5 ] = 0.2f;
		screen.model [ 12 ] = x + 0.03f;
		screen.model [ 13 ] = y;
		screen.layers = 2;
		one.items.push ( screen );
		lamp.range = 1.0f;
		lamp.outer = 0.95f;
		lamp.inner = 0.96f;
		lamp.layers = 1;
		one.light.lamps.push ( lamp );

	}

}

void tests::shelves_shade_under_every_lamp ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) ) {

		shelves_crowd ( one );

		if ( materials_draw ( report, on, one, pixels ) ) {

			int32_t lit = 255;
			int32_t shaded = 0;

			for ( const graphics::mesh_lamp& lamp : one.light.lamps ) {

				int32_t row = static_cast < int32_t > ( ( 1.0f - lamp.position [ 1 ] ) * 32.0f );

				for ( int32_t side = 0; side < 2; side++ ) {

					int32_t column = static_cast < int32_t > ( ( 1.0f + lamp.position [ 0 ] + ( side == 0 ? -0.14f : 0.095f ) ) * 32.0f );
					int32_t value = pixels [ ( row * MATERIALS_TEST_SIZE + column ) * 4 ];

					lit = side == 0 ? stock::min ( lit, value ) : lit;
					shaded = side == 1 ? stock::max ( shaded, value ) : shaded;

				}

			}

			report.expect ( lit > 100 && shaded < lit / 4, stock::writer ( ).add ( "under each of 25 lamps the ground is lit on one side and dark behind the screen on the other: at least " ).number ( lit ).add ( " and at most " ).number ( shaded ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::shelves_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_begin ( report, one );

	if ( drawn ) {

		shelves_crowd ( one );
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "shelves_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "25 shadowed lamps are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::shelves_tests ( suite& into ) {

	into.add ( "shelves_give_near_lamps_more", shelves_give_near_lamps_more );
	into.add ( "shelves_keep_places_as_the_eye_walks", shelves_keep_places_as_the_eye_walks );
	into.add ( "shelves_fill_up_in_order", shelves_fill_up_in_order );
	into.add ( "shelves_draw_only_what_changed", shelves_draw_only_what_changed );
	into.add ( "shelves_shade_under_every_lamp", shelves_shade_under_every_lamp );
	into.add ( "shelves_match_on_the_graphics_card", shelves_match_on_the_graphics_card );

}