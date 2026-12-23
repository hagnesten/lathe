#include "tests/creases_tests/creases_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "graphics/creases/creases.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "play/drawing/drawing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

bool tests::creases_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "ground.material", 8.0f, 0.0f ) );

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 0.0f;
		one.light.ambient [ c ] = 0.8f;

	}

	return report.expect ( materials_write ( one, "ground.material", "lathe material 1\nrough 1.0\n" ), "the ground's material is written" );

}

graphics::mesh_item tests::creases_box ( float left, float right, float tall ) {

	graphics::mesh_item made = materials_pane ( "ground.material", 1.0f, 0.0f );
	stock::matrix4 place = stock::translation ( { ( left + right ) * 0.5f, 0.0f, 0.005f } ) * stock::scaling ( { right - left, 8.0f, tall * 2.0f } );

	stock::bytes_copy ( made.model, &place, 64 );

	return made;

}

void tests::creases_say ( check& report, bool passed, stock::writer& words ) {

	stock::writer line;

	line.add ( "  " ).add ( words.get ( ) ).letter ( '\n' );
	os::console_write ( line.get ( ), line.size ( ) );
	report.expect ( passed, words.get ( ) );

}

float tests::creases_light ( const stock::list < uint8_t >& pixels, int32_t x ) {

	return gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4 ] ) / 255.0f );

}

float tests::creases_left ( const stock::list < uint8_t > ( &pixels ) [ 2 ], int32_t x, int32_t y ) {

	int32_t at = ( y * MATERIALS_TEST_SIZE + x ) * 4;

	return gpu::format_srgb_decode ( static_cast < float > ( pixels [ 1 ] [ at ] ) / 255.0f ) / gpu::format_srgb_decode ( static_cast < float > ( pixels [ 0 ] [ at ] ) / 255.0f );

}

void tests::creases_read_the_camera ( check& report ) {

	const stock::vector3 eye = { 3.0f, 2.0f, 5.0f };
	const stock::vector3 ahead = stock::normalize ( stock::vector3 { -3.0f, -1.0f, -9.0f } );
	stock::matrix4 seen = stock::look_at ( eye, eye + ahead, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 shifted = stock::perspective ( 1.0f, 1.5f, 0.1f, 200.0f );

	shifted.columns [ 2 ].x = 0.25f;
	shifted.columns [ 2 ].y = -0.5f;

	const stock::matrix4 lenses [ 3 ] = { stock::perspective ( 1.0f, 1.5f, 0.1f, 200.0f ) * seen, shifted * seen, stock::orthographic ( -6.0f, 4.0f, -2.0f, 3.0f, 0.1f, 200.0f ) * seen };
	const char* names [ 3 ] = { "a perspective camera", "a shifted camera", "a camera without perspective" };

	for ( int32_t k = 0; k < 3; k++ ) {

		graphics::crease_lens lens;
		float worst = 0.0f;

		graphics::creases_lens ( &lenses [ k ].columns [ 0 ].x, &eye.x, lens );

		stock::vector3 right = { lens.right [ 0 ], lens.right [ 1 ], lens.right [ 2 ] };
		stock::vector3 up = { lens.up [ 0 ], lens.up [ 1 ], lens.up [ 2 ] };
		stock::vector3 forward = { lens.ahead [ 0 ], lens.ahead [ 1 ], lens.ahead [ 2 ] };

		for ( int32_t i = 0; i < 125; i++ ) {

			stock::vector3 gap = right * static_cast < float > ( i % 5 - 2 ) + up * static_cast < float > ( i / 5 % 5 - 2 ) + ahead * ( 3.0f + 4.0f * static_cast < float > ( i / 25 ) );
			stock::vector4 on = lenses [ k ] * stock::vector4 { eye.x + gap.x, eye.y + gap.y, eye.z + gap.z, 1.0f };
			float depth = on.z / on.w;
			float away = ( lens.deep_by [ 0 ] * depth + lens.deep_by [ 1 ] ) / ( lens.deep_by [ 2 ] * depth + lens.deep_by [ 3 ] );
			float wide = lens.ahead [ 3 ] > 0.5f ? 1.0f : away;
			stock::vector3 found = right * ( ( on.x / on.w - lens.middle [ 0 ] ) * lens.right [ 3 ] * wide ) + up * ( ( on.y / on.w - lens.middle [ 1 ] ) * lens.up [ 3 ] * wide ) + forward * away;

			worst = stock::max ( worst, stock::length ( found - gap ) );

		}

		report.expect ( worst < 0.02f, stock::writer ( ).add ( names [ k ] ).add ( " leads back from a pixel and its depth to the point within " ).fixed ( worst * 1000.0f, 3 ).add ( " mm at 3 to 19 m" ).get ( ) );

	}

}

void tests::creases_leave_open_ground_alone ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && creases_begin ( report, one );
	const stock::vector3 eyes [ 2 ] = { { 0.0f, 0.0f, 3.0f }, { 0.0f, -2.4f, 1.0f } };

	for ( int32_t e = 0; fine && e < 2; e++ ) {

		one.eye = eyes [ e ];

		for ( int32_t w = 0; fine && w < 2; w++ ) {

			one.crease.strength = static_cast < float > ( w );
			fine = materials_draw ( report, on, one, pixels [ w ] );

		}

		if ( fine )
			report.expect ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) <= 2, stock::writer ( ).add ( e == 0 ? "ground seen from above" : "ground seen from low" ).add ( " with nothing on it stays as bright, within " ).number ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) ).add ( " of 255" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::creases_leave_no_specks_at_edges ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && creases_begin ( report, one );
	graphics::mesh_item column = materials_pane ( "ground.material", 1.0f, 0.0f );
	int32_t clear = 0;
	float worst = 0.0f;

	column.shape = graphics::solid::CYLINDER;
	one.items.push ( column );
	one.crease.reach = 0.9f;

	for ( int32_t turn = 0; fine && turn < 6; turn++ ) {

		stock::matrix4 place = stock::translation ( { 0.013f * static_cast < float > ( turn ), 0.0f, turn < 3 ? 1.5f : 0.6f } ) * stock::rotation ( stock::axis_angle ( stock::normalize ( stock::vector3 { 0.03f, 1.0f, 0.05f } ), static_cast < float > ( turn ) * 0.05f ) ) * stock::scaling ( { 0.5f, 6.0f, 0.5f } );

		stock::bytes_copy ( one.items [ 1 ].model, &place, 64 );

		for ( int32_t w = 0; fine && w < 2; w++ ) {

			one.crease.strength = static_cast < float > ( w );
			fine = materials_draw ( report, on, one, pixels [ w ] );

		}

		if ( fine && turn < 3 )
			clear = stock::max ( clear, materials_apart ( pixels [ 0 ], pixels [ 1 ] ) );

		for ( int32_t i = 0; fine && turn >= 3 && i < MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE; i++ ) {

			int32_t x = i % MATERIALS_TEST_SIZE;
			int32_t y = i / MATERIALS_TEST_SIZE;
			float around = 1.0f;

			if ( x < 1 || y < 1 || x > MATERIALS_TEST_SIZE - 2 || y > MATERIALS_TEST_SIZE - 2 )
				continue;

			for ( int32_t k = 0; k < 9; k++ )
				if ( k != 4 )
					around = stock::min ( around, creases_left ( pixels, x + k % 3 - 1, y + k / 3 - 1 ) );

			worst = stock::max ( worst, around - creases_left ( pixels, x, y ) );

		}

	}

	stock::writer words;

	words.add ( "a column 1.25 m clear of the wall changes nothing by more than " ).number ( clear ).add ( " of 255, and one 0.35 m from it leaves no pixel darker than those around it by more than " ).fixed ( worst, 3 ).add ( " of the sky" );
	creases_say ( report, fine && clear <= 3 && worst < 0.05f, words );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::creases_darken_as_a_wall_hides_the_sky ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && creases_begin ( report, one );
	const int32_t places [ 4 ] = { 34, 36, 39, 42 };

	one.items.push ( creases_box ( -1.0f, 0.0f, 0.4f ) );
	one.crease.reach = 8.0f;

	for ( int32_t w = 0; fine && w < 2; w++ ) {

		one.crease.strength = static_cast < float > ( w );
		fine = materials_draw ( report, on, one, pixels [ w ] );

	}

	for ( int32_t i = 0; fine && i < 4; i++ ) {

		float away = ( static_cast < float > ( places [ i ] ) + 0.5f - 32.0f ) / 32.0f;
		float expected = 0.5f + 0.5f * away / stock::sqrt ( away * away + 0.16f );
		float open = creases_light ( pixels [ 1 ], places [ i ] ) / creases_light ( pixels [ 0 ], places [ i ] );

		stock::writer words;

		words.add ( "beside a wall 0.4 m tall, at " ).fixed ( away, 3 ).add ( " m, " ).fixed ( open, 3 ).add ( " of the sky is left where " ).fixed ( expected, 3 ).add ( " can be seen" );
		creases_say ( report, stock::abs ( open - expected ) < 0.04f, words );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::creases_contacts_shade_what_is_near ( check& report ) {

	materials_case one;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && creases_begin ( report, one );
	const char* names [ 2 ] = { "the sun", "a lamp" };

	one.items.push ( creases_box ( -0.3f, 0.0f, 0.1f ) );

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.0f;

	for ( int32_t k = 0; fine && k < 2; k++ ) {

		stock::list < uint8_t > pixels [ 2 ];

		for ( int32_t w = 0; fine && w < 2; w++ ) {

			float contact = w == 0 ? 0.0f : 0.3f;

			one.light.lamps.clear ( );

			for ( int32_t c = 0; c < 3; c++ )
				one.light.sun_color [ c ] = k == 0 ? 1.0f : 0.0f;

			one.light.sun [ 0 ] = 0.70710678f;
			one.light.sun [ 2 ] = -0.70710678f;
			one.light.sun_contact = contact;

			if ( k == 1 ) {

				graphics::mesh_lamp lamp;

				lamp.position [ 0 ] = -20.0f;
				lamp.position [ 2 ] = 20.0f;
				lamp.range = 100.0f;
				lamp.contact = contact;
				one.light.lamps.push ( lamp );

			}

			fine = materials_draw ( report, on, one, pixels [ w ] );

		}

		if ( !fine )
			break;

		float near = creases_light ( pixels [ 1 ], 33 ) / creases_light ( pixels [ 0 ], 33 );
		float past = creases_light ( pixels [ 1 ], 37 ) / creases_light ( pixels [ 0 ], 37 );
		float top = creases_light ( pixels [ 1 ], 27 ) / creases_light ( pixels [ 0 ], 27 );

		stock::writer words;

		words.add ( "from 45 degrees, a step 10 cm tall keeps " ).add ( names [ k ] ).add ( " off the ground 5 cm behind it (" ).fixed ( near, 3 ).add ( " left) and not 17 cm behind it (" ).fixed ( past, 3 ).add ( ") or on its own top (" ).fixed ( top, 3 ).add ( ")" );
		creases_say ( report, near < 0.02f && past > 0.98f && top > 0.98f, words );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::creases_throw_light_begin ( check& report, materials_case& one ) {

	if ( !creases_begin ( report, one ) || !report.expect ( materials_write ( one, "sign.material", "lathe material 1\ncolor 0 0 0 1\nrough 1.0\nglow 1 0 0 1\n" ), "a material that glows red is written" ) )
		return;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.0f;

	one.eye = { 1.5f, 0.0f, 1.5f };
	one.items.push ( creases_box ( -1.0f, 0.0f, 0.5f ) );
	one.items [ 1 ].material = stock::name ( "sign.material" );
	one.crease.reach = 8.0f;
	one.crease.bounce = 1.0f;

}

void tests::creases_throw_light_on_what_is_near ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t places [ 4 ] = { 36, 40, 46, 52 };

	creases_throw_light_begin ( report, one );

	if ( gpu::device_valid ( on ) && one.items.count ( ) == 2 ) {

		one.items [ 1 ].model [ 5 ] = 1.2f;

		if ( !materials_draw ( report, on, one, pixels ) )
			return;

		for ( int32_t x : places ) {

			float seen = ( static_cast < float > ( x ) + 0.5f - 32.0f ) / 32.0f;
			float away = 3.0f * seen / ( 3.0f + seen );
			float slant = stock::sqrt ( away * away + 0.25f );
			float expected = ( stock::atan ( 0.6f / away ) - away / slant * stock::atan ( 0.6f / slant ) ) / static_cast < float > ( stock::pi );
			float shown = creases_light ( pixels, x );
			int32_t green = pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4 + 1 ];
			stock::writer words;

			words.add ( "a glowing wall 1.2 m long and 0.5 m tall throws " ).fixed ( shown, 3 ).add ( " of its red on the ground " ).fixed ( away, 3 ).add ( " m away, where it fills " ).fixed ( expected, 3 ).add ( " of what the ground sees, and " ).number ( green ).add ( " of green" );
			creases_say ( report, stock::abs ( shown - expected ) < 0.04f && green == 0, words );

		}

		one.crease.bounce = 0.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.same ( pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 40 ) * 4 ], 0, "and nothing without bounce" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::creases_throw_light_evenly ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	stock::matrix4 place = stock::translation ( { -0.6f, 0.0f, 0.25f } ) * stock::scaling ( { 0.1f, 0.3f, 0.5f } );

	creases_throw_light_begin ( report, one );
	one.size = 256;

	if ( gpu::device_valid ( on ) && one.items.count ( ) == 2 && report.expect ( materials_write ( one, "sign.material", "lathe material 1\ncolor 0 0 0 1\nrough 1.0\nglow 1 1 1 1\nglow_strength 8\n" ), "a small bright sign is written" ) ) {

		stock::bytes_copy ( one.items [ 1 ].model, &place, 64 );

		if ( materials_draw ( report, on, one, pixels ) ) {

			const int32_t steps [ 4 ] [ 2 ] = { { -6, 0 }, { 6, 0 }, { 0, -6 }, { 0, 6 } };
			float whole = 0.0f;
			float off = 0.0f;

			for ( int32_t y = 108; y < 148; y++ ) {

				for ( int32_t x = 100; x < 160; x++ ) {

					float seen = gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( y * 256 + x ) * 4 ] ) / 255.0f );
					float around = 0.0f;

					for ( int32_t i = 0; i < 4; i++ )
						around += gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( ( y + steps [ i ] [ 1 ] ) * 256 + x + steps [ i ] [ 0 ] ) * 4 ] ) / 255.0f ) * 0.25f;

					whole += seen;
					off += stock::abs ( seen - around );

				}

			}

			stock::writer words;

			words.add ( "on open ground beside a small bright sign the light differs by " ).fixed ( off / stock::max ( whole, 0.0001f ) * 100.0f, 2 ).add ( " percent from the light around it, at " ).fixed ( whole / 2400.0f, 3 ).add ( " of white" );
			creases_say ( report, whole > 120.0f && off < whole * 0.02f, words );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::creases_throw_light_the_same_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];

	creases_throw_light_begin ( report, one );
	one.crease.strength = 1.0f;
	one.light.ambient [ 2 ] = 0.4f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && one.items.count ( ) == 2 && materials_draw ( report, on, one, pixels [ 0 ], 3 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "creases_throw_light_the_same_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ], 3 );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "thrown light is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of " ).number ( pixels [ 0 ].count ( ) ).add ( " values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::creases_come_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	graphics::mesh_light light;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	const double place [ 3 ] = { 0.0, 1.0, 4.0 };
	lathe::camera_3d lens;

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.crease.strength == 0.0f, "a camera without crease_3d darkens nothing" );

	lathe::crease_3d creases;

	creases.strength = 9.0f;
	creases.reach = 1.5f;
	creases.bounce = -1.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.crease_3d ), &creases, sizeof ( creases ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.crease.strength == 4.0f && eye.post.crease.reach == 1.5f && eye.post.crease.bounce == 0.0f, "one with it takes its reach, a strength held to 4 and a bounce no less than 0" );

	for ( uint32_t kind = lathe::LIGHT_3D_SUN; kind <= lathe::LIGHT_3D_POINT; kind++ ) {

		lathe::light_3d made;
		world::entity one = world::world_create ( game );

		made.kind = kind;
		made.contact = 0.25f;
		stock::bytes_copy ( world::world_add ( game, one, game.types.position ), place, 24 );
		stock::bytes_copy ( world::world_add ( game, one, game.types.light_3d ), &made, sizeof ( made ) );

	}

	play::drawing_light ( game, { }, { }, light );
	report.expect ( light.sun_contact == 0.25f && light.lamps.count ( ) == 1 && light.lamps [ 0 ].contact == 0.25f, "the sun and a lamp take how far they look for contacts" );

}

void tests::creases_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];

	if ( !creases_begin ( report, one ) )
		return;

	one.items.push ( creases_box ( -0.5f, 0.0f, 0.2f ) );
	one.light.sun [ 0 ] = 0.6f;
	one.light.sun [ 2 ] = -0.8f;
	one.light.sun_contact = 0.4f;
	one.crease.strength = 1.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.3f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_draw ( report, on, one, pixels [ 0 ] );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "creases_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i += 4 )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 200, stock::writer ( ).add ( "creases and contacts are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::creases_tests ( suite& into ) {

	into.add ( "creases_read_the_camera", creases_read_the_camera );
	into.add ( "creases_leave_open_ground_alone", creases_leave_open_ground_alone );
	into.add ( "creases_leave_no_specks_at_edges", creases_leave_no_specks_at_edges );
	into.add ( "creases_darken_as_a_wall_hides_the_sky", creases_darken_as_a_wall_hides_the_sky );
	into.add ( "creases_contacts_shade_what_is_near", creases_contacts_shade_what_is_near );
	into.add ( "creases_throw_light_on_what_is_near", creases_throw_light_on_what_is_near );
	into.add ( "creases_come_from_the_components", creases_come_from_the_components );
	into.add ( "creases_throw_light_evenly", creases_throw_light_evenly );
	into.add ( "creases_throw_light_the_same_on_the_graphics_card", creases_throw_light_the_same_on_the_graphics_card );
	into.add ( "creases_match_on_the_graphics_card", creases_match_on_the_graphics_card );

}