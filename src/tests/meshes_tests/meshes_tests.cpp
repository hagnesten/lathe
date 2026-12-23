#include "tests/meshes_tests/meshes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/shadows/shadows.h"
#include "graphics/skies/skies.h"
#include "graphics/offscreen/offscreen.h"
#include "gpu/formats/formats.h"
#include "play/drawing/drawing.h"
#include "image/hdr/hdr.h"
#include "image/png/png.h"
#include "stock/math/quaternions/quaternions.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "gpu/frames/frames.h"
#include "graphics/solids/solids.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::meshes_solids_are_closed_and_unit_sized ( check& report ) {

	graphics::solid_set made;

	graphics::solids_build ( made );

	bool contiguous = made.ranges [ 0 ] [ 0 ].first_index == 0;
	bool inside = true;
	bool unit = true;
	bool whole = made.indices.count ( ) % 3 == 0;

	for ( int32_t i = 1; i < SOLIDS_COUNT; i++ )
		contiguous = contiguous && made.ranges [ 0 ] [ i ].first_index == made.ranges [ 0 ] [ i - 1 ].first_index + made.ranges [ 0 ] [ i - 1 ].index_count && made.ranges [ 0 ] [ i ].index_count > 0;

	for ( const graphics::solid_point& one : made.points ) {

		float length = stock::sqrt ( one.normal [ 0 ] * one.normal [ 0 ] + one.normal [ 1 ] * one.normal [ 1 ] + one.normal [ 2 ] * one.normal [ 2 ] );

		unit = unit && stock::abs ( length - 1.0f ) < 0.001f;

		for ( int32_t a = 0; a < 3; a++ )
			inside = inside && stock::abs ( one.position [ a ] ) <= 0.5001f;

	}

	for ( uint32_t index : made.indices )
		whole = whole && index < static_cast < uint32_t > ( made.points.count ( ) );

	report.expect ( made.ranges [ 0 ] [ 0 ].index_count == 36 && made.ranges [ 0 ] [ 2 ].index_count == 6, "a cube is six faces of two triangles and a plane is one face" );
	report.expect ( made.ranges [ 0 ] [ 1 ].index_count == 16 * 32 * 6 && made.ranges [ 1 ] [ 1 ].index_count == 8 * 16 * 6 && made.ranges [ 2 ] [ 1 ].index_count == 4 * 8 * 6, "a sphere has two triangles for every ring and segment, and half as many of each at every coarser level" );
	report.expect ( made.ranges [ 2 ] [ 0 ].first_index == made.ranges [ 0 ] [ 0 ].first_index && made.ranges [ 2 ] [ 0 ].index_count == 36, "a cube has no coarser level and keeps its own" );
	report.expect ( contiguous && whole, "the solids lie one after another and every index names a point" );
	report.expect ( inside && unit, "every solid fits a unit cube about the origin with normals of length one" );

	const graphics::solid full [ 4 ] = { graphics::solid::CUBE, graphics::solid::SPHERE, graphics::solid::CAPSULE, graphics::solid::TORUS };
	const float volumes [ 4 ] = { 1.0f, 0.5236f, 0.1636f, 0.1157f };
	bool filled = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		float volume = meshes_solid_volume ( made, made.ranges [ 0 ] [ static_cast < int32_t > ( full [ i ] ) ] );

		filled = filled && volume <= volumes [ i ] * 1.001f && volume > volumes [ i ] * 0.96f;

	}

	report.expect ( filled, "a cube, a ball, a capsule 0.5 wide and 1 tall and a ring 1 wide and 0.25 thick each hold their volume to 4%, every side facing out" );

	graphics::solid found = graphics::solid::CUBE;

	report.expect ( graphics::solids_find ( "cylinder", found ) && found == graphics::solid::CYLINDER && !graphics::solids_find ( "teapot", found ), "solids are found by name" );

}

void tests::meshes_solids_lay_pictures_upright ( check& report ) {

	graphics::solid_set made;

	graphics::solids_build ( made );

	for ( int32_t i = 0; i < SOLIDS_COUNT; i++ ) {

		const graphics::solid_range& range = made.ranges [ 0 ] [ i ];
		int32_t bare = 0;
		int32_t mirrored = 0;
		int32_t turned = 0;

		for ( int32_t at = range.first_index; at < range.first_index + range.index_count; at += 3 ) {

			const graphics::solid_point& a = made.points [ static_cast < int32_t > ( made.indices [ at ] ) ];
			const graphics::solid_point& b = made.points [ static_cast < int32_t > ( made.indices [ at + 1 ] ) ];
			const graphics::solid_point& c = made.points [ static_cast < int32_t > ( made.indices [ at + 2 ] ) ];
			stock::vector3 from = { a.position [ 0 ], a.position [ 1 ], a.position [ 2 ] };
			stock::vector3 side = stock::vector3 { b.position [ 0 ], b.position [ 1 ], b.position [ 2 ] } - from;
			stock::vector3 other = stock::vector3 { c.position [ 0 ], c.position [ 1 ], c.position [ 2 ] } - from;
			stock::vector3 normal = { a.normal [ 0 ] + b.normal [ 0 ] + c.normal [ 0 ], a.normal [ 1 ] + b.normal [ 1 ] + c.normal [ 1 ], a.normal [ 2 ] + b.normal [ 2 ] + c.normal [ 2 ] };
			stock::vector3 tangent = { a.tangent [ 0 ] + b.tangent [ 0 ] + c.tangent [ 0 ], a.tangent [ 1 ] + b.tangent [ 1 ] + c.tangent [ 1 ], a.tangent [ 2 ] + b.tangent [ 2 ] + c.tangent [ 2 ] };
			float u1 = b.uv [ 0 ] - a.uv [ 0 ];
			float v1 = b.uv [ 1 ] - a.uv [ 1 ];
			float u2 = c.uv [ 0 ] - a.uv [ 0 ];
			float v2 = c.uv [ 1 ] - a.uv [ 1 ];
			float share = u1 * v2 - u2 * v1;

			if ( stock::length ( stock::cross ( side, other ) ) < 0.000001f )
				continue;

			if ( stock::abs ( share ) < 0.000001f ) {

				bare++;

				continue;

			}

			stock::vector3 across = ( side * v2 - other * v1 ) * ( 1.0f / share );
			stock::vector3 down = ( other * u1 - side * u2 ) * ( 1.0f / share );

			mirrored += stock::dot ( stock::cross ( down, across ), normal ) > 0.0f ? 0 : 1;
			turned += stock::dot ( across, tangent ) > stock::length ( across ) * stock::length ( tangent ) * 0.99f && stock::dot ( stock::cross ( normal, tangent ) * a.tangent [ 3 ], down ) < 0.0f ? 0 : 1;

		}

		report.expect ( bare == 0 && mirrored == 0 && turned == 0, stock::writer ( ).add ( graphics::solids_name ( static_cast < graphics::solid > ( i ) ) ).add ( ": every triangle has its part of the picture, unmirrored seen from outside, with the green of its bumps up the picture; bare " ).natural ( static_cast < uint64_t > ( bare ) ).add ( ", mirrored " ).natural ( static_cast < uint64_t > ( mirrored ) ).add ( ", turned " ).natural ( static_cast < uint64_t > ( turned ) ).take ( ).get ( ) );

	}

}
float tests::meshes_solid_volume ( const graphics::solid_set& of, const graphics::solid_range& range ) {

	float total = 0.0f;

	for ( int32_t i = range.first_index; i < range.first_index + range.index_count; i += 3 ) {

		stock::vector3 corners [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			stock::bytes_copy ( &corners [ c ], of.points [ static_cast < int32_t > ( of.indices [ i + c ] ) ].position, 12 );

		total += stock::dot ( corners [ 0 ], stock::cross ( corners [ 1 ], corners [ 2 ] ) ) / 6.0f;

	}

	return stock::abs ( total );

}

void tests::meshes_test_view ( graphics::scene_view& view ) {

	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	graphics::mesh_item cube;
	graphics::mesh_item sphere;
	stock::matrix4 behind = stock::translation ( { 0.0f, 0.0f, -2.0f } ) * stock::scaling ( { 3.0f, 3.0f, 3.0f } );
	stock::matrix4 turned = stock::rotation_y ( 0.7f ) * stock::rotation_x ( 0.5f );

	stock::bytes_copy ( cube.model, &turned, 64 );
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	cube.color [ 1 ] = 0.1f;
	cube.color [ 2 ] = 0.1f;
	sphere.shape = graphics::solid::SPHERE;
	sphere.color [ 0 ] = 0.1f;
	sphere.color [ 1 ] = 0.2f;
	stock::bytes_copy ( sphere.model, &behind, 64 );
	view.items.push ( sphere );
	view.items.push ( cube );

}

bool tests::meshes_test_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view view;

	meshes_test_view ( view );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

void tests::meshes_draw_lit_solids_with_depth ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_test_fill, nullptr, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4, why.empty ( ) ? "a scene of solids is drawn on the reference" : why.get ( ) ) )
		return;

	auto at = [ & ] ( int32_t x, int32_t y ) { return pixels.data ( ) + ( y * MESHES_TEST_SIZE + x ) * 4; };

	const uint8_t* middle = at ( 32, 32 );
	const uint8_t* corner = at ( 2, 2 );
	int32_t darkest = 255;
	int32_t brightest = 0;
	int32_t blue = 0;

	for ( int32_t i = 0; i < MESHES_TEST_SIZE * MESHES_TEST_SIZE; i++ )
		blue += pixels [ i * 4 + 2 ] > 30 && pixels [ i * 4 + 2 ] > pixels [ i * 4 ] * 2 ? 1 : 0;

	for ( int32_t y = 22; y < 42; y++ ) {

		for ( int32_t x = 22; x < 42; x++ ) {

			const uint8_t* one = at ( x, y );

			if ( one [ 0 ] <= one [ 2 ] * 2 )
				continue;

			darkest = stock::min ( darkest, static_cast < int32_t > ( one [ 0 ] ) );
			brightest = stock::max ( brightest, static_cast < int32_t > ( one [ 0 ] ) );

		}

	}

	stock::writer seen;

	seen.add ( "the red cube in front hides the blue sphere behind it: " ).number ( middle [ 0 ] ).letter ( ' ' ).number ( middle [ 1 ] ).letter ( ' ' ).number ( middle [ 2 ] );
	report.expect ( middle [ 0 ] > 30 && middle [ 0 ] > middle [ 1 ] * 2 && middle [ 0 ] > middle [ 2 ] * 2, seen.get ( ) );
	report.expect ( blue > 100, "the sphere shows around the cube" );
	report.expect ( corner [ 0 ] < 8 && corner [ 1 ] < 8 && corner [ 2 ] < 8, "and the clear color is left where nothing is" );
	report.expect ( brightest - darkest > 20, "faces turned to the light differently are lit differently" );

}

bool tests::meshes_shadow_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	meshes_shadow_case one;

	one.light = *static_cast < const graphics::mesh_light* > ( given );

	return meshes_shadow_case_fill ( paint, list, &one );

}

bool tests::meshes_shadow_case_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const meshes_shadow_case& one = *static_cast < const meshes_shadow_case* > ( given );
	graphics::scene_view view;
	graphics::mesh_item ground;
	graphics::mesh_item block;
	stock::matrix4 look = stock::look_at ( { 0.0f, MESHES_GROUND_HEIGHT, one.shift }, { 0.0f, 0.0f, one.shift }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	stock::matrix4 wide = stock::translation ( { 0.0f, 0.0f, one.shift } ) * stock::scaling ( { 20.0f, 1.0f, 20.0f } );
	stock::matrix4 raised = one.roof ? stock::translation ( { 0.0f, 6.0f, one.shift } ) * stock::scaling ( { 20.0f, 1.0f, 20.0f } ) : stock::translation ( { 0.0f, 1.0f, one.shift } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( ground.model, &wide, 64 );
	stock::bytes_copy ( block.model, &raised, 64 );
	ground.shape = graphics::solid::PLANE;
	block.color [ 1 ] = 0.2f;
	block.color [ 2 ] = 0.2f;
	view.eye [ 1 ] = MESHES_GROUND_HEIGHT;
	view.eye [ 2 ] = one.shift;
	view.light = one.light;
	view.items.push ( ground );
	view.items.push ( block );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

void tests::meshes_rings_reach_far ( check& report ) {

	graphics::mesh_light light;
	const float distances [ 4 ] = { 6.0f, 25.0f, 80.0f, 240.0f };
	bool chosen = true;

	light.sun [ 0 ] = 0.4f;
	light.sun [ 1 ] = -1.0f;
	light.sun [ 2 ] = 0.3f;

	for ( int32_t d = 0; d < 4; d++ ) {

		for ( int32_t c = 0; c < MESH_RINGS; c++ ) {

			float matrix [ 16 ] = { };
			stock::matrix4 both;

			graphics::shadows_matrix ( light, c, matrix );
			stock::bytes_copy ( &both, matrix, 64 );

			stock::vector4 seen = both * stock::vector4 { distances [ d ], 0.0f, 0.0f, 1.0f };
			bool inside = stock::abs ( seen.x ) < 1.0f && stock::abs ( seen.y ) < 1.0f && seen.z > 0.0f && seen.z < 1.0f;

			chosen = chosen && inside == ( c >= d );

		}

	}

	report.expect ( chosen, "a point 6, 25, 80 and 240 meters from the camera first lands in the first, second, third and fourth ring" );
	report.expect ( stock::abs ( graphics::shadows_ring_reach ( light, 0 ) - 10.0f ) < 0.001f && graphics::shadows_ring_reach ( light, 3 ) == 270.0f, "the rings reach 10, 30, 90 and 270 meters, each three times the last" );

}

void tests::meshes_shadow_rings_blend_and_fade ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	meshes_shadow_case one;
	graphics::mesh_light& light = one.light;
	stock::list < uint8_t > hard;
	stock::list < uint8_t > soft;
	stock::list < uint8_t > two;
	stock::text why;

	one.roof = true;
	light.sun [ 0 ] = 0.0f;
	light.sun [ 1 ] = -1.0f;
	light.sun [ 2 ] = 0.0f;
	light.sun_shadows = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		light.sun_color [ i ] = 0.8f;
		light.ambient [ i ] = 0.0f;

	}

	light.rings = 1;
	light.shadow_reach = 1.8f;
	light.ring_blend = 0.0f;

	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &one, hard, why );

	light.ring_blend = 0.5f;
	drawn = drawn && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &one, soft, why );
	light.rings = 2;
	light.shadow_reach = 7.2f;
	light.ring_step = 4.0f;
	drawn = drawn && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &one, two, why );
	gpu::device_close ( on );

	if ( !report.expect ( drawn && hard.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4 && soft.count ( ) == hard.count ( ) && two.count ( ) == hard.count ( ), why.empty ( ) ? "the ground is drawn under a roof with three ring settings" : why.get ( ) ) )
		return;

	int32_t row = MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE;
	int32_t near = ( row + meshes_ground_x ( 0.5f ) ) * 4;
	int32_t inside = ( row + meshes_ground_x ( 1.35f ) ) * 4;
	int32_t outside = ( row + meshes_ground_x ( 2.1f ) ) * 4;
	int32_t open = hard [ outside ];
	float share = meshes_light ( soft [ inside ] ) / meshes_light ( hard [ outside ] );
	stock::writer said;

	said.add ( "one ring reaching 1.8 m with no blend ends hard: " ).number ( hard [ near ] ).letter ( ' ' ).number ( hard [ inside ] ).letter ( ' ' ).number ( open ).add ( " at 0.5, 1.35 and 2.1 m" );
	report.expect ( hard [ near ] < 4 && hard [ inside ] < 4 && open > 100, said.get ( ) );
	said = stock::writer ( );
	said.add ( "a blend of a half fades it over its outer half, so three quarters out half the light is back: " ).number ( soft [ near ] ).add ( " near, " ).real ( share ).add ( " of the light there, " ).number ( soft [ outside ] ).add ( " outside" );
	report.expect ( soft [ near ] < 4 && stock::abs ( share - 0.5f ) < 0.06f && soft [ outside ] == open, said.get ( ) );

	int32_t brightest = 0;

	for ( int32_t x = meshes_ground_x ( 0.0f ); x <= meshes_ground_x ( 2.1f ); x++ )
		brightest = stock::max < int32_t > ( brightest, two [ ( row + x ) * 4 ] );

	said = stock::writer ( );
	said.add ( "and where a wider ring follows, the two blend with no light seam between them: " ).number ( brightest ).add ( " at the brightest" );
	report.expect ( brightest < 4, said.get ( ) );
	report.expect ( stock::abs ( graphics::shadows_ring_reach ( light, 0 ) - 1.8f ) < 0.001f && graphics::shadows_ring_reach ( light, 1 ) == 7.2f, "each ring reaches its step times as far as the one inside it" );

}

bool tests::meshes_sky_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view view;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.light = *static_cast < const graphics::mesh_light* > ( given );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

void tests::meshes_larger_rings_sharpen_shadows ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	meshes_shadow_case one;
	const int32_t sizes [ 3 ] = { 256, 1024, 2048 };
	int32_t between [ 3 ] = { };
	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = true;

	one.light.sun [ 0 ] = 1.0f;
	one.light.sun [ 1 ] = -1.0f;
	one.light.sun [ 2 ] = 0.0f;
	one.light.sun_shadows = true;
	one.light.rings = 1;
	one.light.shadow_reach = 12.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		one.light.sun_color [ i ] = 1.0f;
		one.light.ambient [ i ] = 0.0f;

	}

	for ( int32_t s = 0; s < 3; s++ ) {

		one.light.ring_size = sizes [ s ];
		drawn = drawn && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &one, pixels, why ) && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4;

		if ( !drawn )
			break;

		float open = meshes_light ( pixels [ ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + meshes_ground_x ( -1.5f ) ) * 4 + 2 ] );

		for ( int32_t i = 2; i < pixels.count ( ); i += 4 ) {

			float light = meshes_light ( pixels [ i ] );

			if ( pixels [ i - 2 ] - pixels [ i ] < 8 && light > open * 0.1f && light < open * 0.9f )
				between [ s ]++;

		}

	}

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "the pixels between shadow and light around a cube's shadow, for rings of 256, 1024 and 2048 texels: " ).number ( between [ 0 ] ).letter ( ' ' ).number ( between [ 1 ] ).letter ( ' ' ).number ( between [ 2 ] );
	report.expect ( drawn && between [ 0 ] > between [ 1 ] * 2 && between [ 1 ] >= between [ 2 ], why.empty ( ) ? said.get ( ) : why.get ( ) );

}

void tests::meshes_sky_fills_the_background ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::mesh_light sky;
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > sunny;
	stock::text why;

	sky.sky = true;
	sky.sky_top [ 2 ] = 1.0f;
	sky.sky_horizon [ 1 ] = 1.0f;
	sky.sky_ground [ 0 ] = 1.0f;
	sky.sun [ 0 ] = 0.0f;
	sky.sun [ 1 ] = 1.0f;
	sky.sun [ 2 ] = 0.0f;

	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_sky_fill, &sky, pixels, why );

	sky.sun [ 1 ] = 0.0f;
	sky.sun [ 2 ] = 1.0f;
	sky.sun_size = 8.0f;
	drawn = drawn && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_sky_fill, &sky, sunny, why );
	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4 && sunny.count ( ) == pixels.count ( ), why.empty ( ) ? "an empty scene under a sky is drawn" : why.get ( ) ) )
		return;

	const uint8_t* top = pixels.data ( ) + ( 1 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	const uint8_t* middle = pixels.data ( ) + ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	const uint8_t* bottom = pixels.data ( ) + ( ( MESHES_TEST_SIZE - 2 ) * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	stock::writer said;

	said.add ( "the sky fills the view: blue toward the top, green at the horizon, red toward the ground: " ).number ( top [ 2 ] ).letter ( ' ' ).number ( middle [ 1 ] ).letter ( ' ' ).number ( bottom [ 0 ] );
	report.expect ( top [ 2 ] > top [ 1 ] && meshes_light ( top [ 2 ] ) > meshes_light ( top [ 0 ] ) + 0.39f && meshes_light ( middle [ 1 ] ) > 0.78f && meshes_light ( middle [ 0 ] ) < 0.12f && meshes_light ( middle [ 2 ] ) < 0.12f && bottom [ 0 ] > bottom [ 1 ] && meshes_light ( bottom [ 2 ] ) < 0.12f, said.get ( ) );

	const uint8_t* sun = sunny.data ( ) + ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;

	report.expect ( sun [ 0 ] == 255 && sun [ 1 ] == 255 && sun [ 2 ] == 255, "looking into the sun shows its disc, far brighter than white" );

}

void tests::meshes_sky_lights_surfaces ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::mesh_light sky;
	stock::list < uint8_t > blue;
	stock::list < uint8_t > dark;
	stock::text why;

	sky.sky = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		sky.sun_color [ i ] = 0.0f;
		sky.sky_horizon [ i ] = 0.3f;
		sky.sky_ground [ i ] = 0.3f;

	}

	sky.sky_top [ 2 ] = 1.0f;
	sky.sky_light = 1.0f;

	bool drawn = meshes_ground_draw ( on, sky, blue, why );

	sky.sky_light = 0.0f;
	drawn = drawn && meshes_ground_draw ( on, sky, dark, why );
	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "a white ground under a blue sky is drawn" : why.get ( ) ) )
		return;

	int32_t middle = ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	stock::writer said;

	said.add ( "ground facing a blue sky takes its light, bluer than it is red: " ).number ( blue [ middle ] ).letter ( ' ' ).number ( blue [ middle + 2 ] );
	report.expect ( blue [ middle + 2 ] > blue [ middle ] + 60, said.get ( ) );
	report.expect ( meshes_light ( dark [ middle + 2 ] ) < 0.12f, "and with the sky's light share at nothing it stays dark, the sky only seen in reflections" );

}

void tests::meshes_sky_comes_from_the_world ( check& report ) {

	world::world game;
	lathe::sky_3d chosen;
	graphics::mesh_light light;
	stock::vector3d origin = { 0.0, 0.0, 0.0 };

	world::world_start ( game );
	play::drawing_light ( game, origin, { }, light );
	report.expect ( !light.sky, "a scene without sky_3d keeps the plain sky light" );

	world::entity one = world::world_create ( game );

	chosen.intensity = 2.0f;
	chosen.light = 0.25f;
	stock::bytes_copy ( world::world_add ( game, one, game.types.sky_3d ), &chosen, sizeof ( lathe::sky_3d ) );
	play::drawing_light ( game, origin, { }, light );
	report.expect ( light.sky && stock::abs ( light.sky_top [ 2 ] - 1.045f ) < 0.001f && light.sky_light == 0.25f && light.sun_size == 1.0f, "a sky_3d gives its colors times its intensity, its light share and its sun's size" );

}

float tests::meshes_sh_at ( const float* sh, float x, float y, float z, int32_t channel ) {

	const float d [ 3 ] = { x, y, z };
	float basis [ MESH_SH_TERMS ] = { };
	float total = 0.0f;

	graphics::skies_basis ( d, basis );

	for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
		total += sh [ k * 3 + channel ] * basis [ k ];

	return total;

}

void tests::meshes_sky_pictures_light_by_harmonics ( check& report ) {

	image::picture even;
	image::picture half;
	float sh [ MESH_SH_TERMS * 3 ] = { };

	even.create ( 64, 32, image::layout::RGBA32F );
	half.create ( 64, 32, image::layout::RGBA32F );

	for ( int32_t y = 0; y < 32; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			const float one [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
			const float split [ 4 ] = { y < 16 ? 1.0f : 0.0f, 0.0f, 0.0f, 1.0f };

			stock::bytes_copy ( even.row ( y ) + x * 16, one, 16 );
			stock::bytes_copy ( half.row ( y ) + x * 16, split, 16 );

		}

	}

	graphics::skies_harmonics ( even, sh );

	bool flat = true;
	const float normals [ 4 ] [ 3 ] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } };

	for ( int32_t i = 0; i < 4; i++ )
		flat = flat && stock::abs ( meshes_sh_at ( sh, normals [ i ] [ 0 ], normals [ i ] [ 1 ], normals [ i ] [ 2 ], 0 ) - 1.0f ) < 0.02f;

	report.expect ( flat, "a sky of even brightness one lights every surface with one, whichever way it faces" );

	graphics::skies_harmonics ( half, sh );

	float up = meshes_sh_at ( sh, 0.0f, 1.0f, 0.0f, 0 );
	float down = meshes_sh_at ( sh, 0.0f, -1.0f, 0.0f, 0 );
	float side = meshes_sh_at ( sh, 1.0f, 0.0f, 0.0f, 0 );
	stock::writer said;

	said.add ( "a sky lit only above lights floors fully, walls by half and ceilings hardly: " ).number ( static_cast < int32_t > ( up * 100.0f ) ).letter ( ' ' ).number ( static_cast < int32_t > ( side * 100.0f ) ).letter ( ' ' ).number ( static_cast < int32_t > ( down * 100.0f ) );
	report.expect ( up > 0.9f && stock::abs ( side - 0.5f ) < 0.05f && down < 0.1f, said.get ( ) );

}

bool tests::meshes_panorama_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const meshes_panorama_case& one = *static_cast < const meshes_panorama_case* > ( given );
	graphics::scene_view view;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = one.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.light = one.light;

	if ( one.floor ) {

		graphics::mesh_item floor;
		stock::matrix4 placed = stock::translation ( { 0.0f, -1.0f, 0.0f } ) * stock::scaling ( { 20.0f, 1.0f, 20.0f } );

		floor.shape = graphics::solid::PLANE;
		stock::bytes_copy ( floor.model, &placed, 64 );
		view.items.push ( floor );

	}

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

void tests::meshes_sky_pictures_draw_and_light ( check& report ) {

	meshes_panorama_case one;

	if ( !report.expect ( os::folder_temp_make ( "lathe-sky", one.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture panorama;
	stock::list < uint8_t > file;

	panorama.create ( 64, 32, image::layout::RGB32F );

	for ( int32_t y = 0; y < 32; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			const float color [ 3 ] = { y < 16 ? 0.0f : 1.0f, 0.0f, y < 16 ? 1.0f : 0.0f };

			stock::bytes_copy ( panorama.row ( y ) + x * 12, color, 12 );

		}

	}

	image::hdr_write ( panorama, file );
	os::file_replace ( stock::path_join ( one.root, "sky.hdr" ), file.data ( ), file.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( one.root );

		return;

	}

	stock::list < uint8_t > open;
	stock::list < uint8_t > floored;
	stock::text why;

	one.light.sky = true;
	one.light.sky_picture = stock::text ( "sky.hdr" );
	one.light.sky_light = 1.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 0.0f;
		one.light.ambient [ c ] = 0.0f;

	}

	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_panorama_fill, &one, open, why );

	one.floor = true;
	drawn = drawn && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_panorama_fill, &one, floored, why );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

	if ( !report.expect ( drawn && open.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4 && floored.count ( ) == open.count ( ), why.empty ( ) ? "a scene under an HDR sky picture is drawn" : why.get ( ) ) )
		return;

	const uint8_t* top = open.data ( ) + ( 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	const uint8_t* bottom = open.data ( ) + ( ( MESHES_TEST_SIZE - 3 ) * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	const uint8_t* ground = floored.data ( ) + ( ( MESHES_TEST_SIZE - 3 ) * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	stock::writer said;

	said.add ( "the picture fills the view, blue above the horizon and red below: " ).number ( top [ 2 ] ).letter ( '/' ).number ( top [ 0 ] ).add ( " and " ).number ( bottom [ 0 ] ).letter ( '/' ).number ( bottom [ 2 ] );
	report.expect ( top [ 2 ] > 200 && top [ 0 ] < 20 && bottom [ 0 ] > 200 && bottom [ 2 ] < 20, said.get ( ) );
	said = stock::writer ( );
	said.add ( "and a white floor facing its blue half is lit blue: " ).number ( ground [ 2 ] ).letter ( '/' ).number ( ground [ 0 ] );
	report.expect ( ground [ 2 ] > ground [ 0 ] + 100, said.get ( ) );

}

void tests::meshes_sprites_face_their_way ( check& report ) {

	world::placed_transform placed;
	stock::vector3d origin = { 0.0, 0.0, 0.0 };
	const float size [ 2 ] = { 2.0f, 3.0f };
	const float pivot [ 2 ] = { 0.5f, 0.0f };
	graphics::mesh_item item;
	stock::matrix4 model;

	placed.position = { 4.0, 0.0, 0.0 };
	play::drawing_sprite_place ( placed, origin, { 0.0f, 0.0f, -1.0f }, TYPES_SPRITE_CAMERA, size, pivot, item );
	stock::bytes_copy ( &model, item.model, 64 );
	report.expect ( stock::abs ( model.columns [ 2 ].z - 1.0f ) < 0.001f && stock::abs ( model.columns [ 0 ].x - 2.0f ) < 0.001f && stock::abs ( model.columns [ 3 ].y - 1.5f ) < 0.001f && stock::abs ( model.columns [ 3 ].x - 4.0f ) < 0.001f, "a sprite facing the camera turns its front to it, two wide and three high, standing on its pivot" );

	play::drawing_sprite_place ( placed, origin, stock::normalize ( stock::vector3 { 1.0f, -1.0f, 0.0f } ), TYPES_SPRITE_UPRIGHT, size, pivot, item );
	stock::bytes_copy ( &model, item.model, 64 );
	report.expect ( stock::abs ( model.columns [ 2 ].x + 1.0f ) < 0.001f && stock::abs ( model.columns [ 1 ].y - 3.0f ) < 0.001f, "an upright sprite turns only about the up axis, so it stays standing when looked down on" );

	placed.rotation = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );
	play::drawing_sprite_place ( placed, origin, { 0.0f, 0.0f, -1.0f }, TYPES_SPRITE_FLAT, size, pivot, item );
	stock::bytes_copy ( &model, item.model, 64 );
	report.expect ( stock::abs ( model.columns [ 2 ].x - 1.0f ) < 0.001f, "a flat sprite keeps its entity's turn whatever the camera does" );

}

bool tests::meshes_card_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const meshes_panorama_case& one = *static_cast < const meshes_panorama_case* > ( given );
	graphics::scene_view view;
	graphics::mesh_item ground;
	graphics::mesh_item card;
	stock::matrix4 look = stock::look_at ( { 0.0f, MESHES_GROUND_HEIGHT, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	stock::matrix4 wide = stock::scaling ( { 20.0f, 1.0f, 20.0f } );
	stock::matrix4 lying;

	lying.columns [ 0 ] = { 2.0f, 0.0f, 0.0f, 0.0f };
	lying.columns [ 1 ] = { 0.0f, 0.0f, -2.0f, 0.0f };
	lying.columns [ 2 ] = { 0.0f, 1.0f, 0.0f, 0.0f };
	lying.columns [ 3 ] = { 0.0f, 1.0f, 0.0f, 1.0f };
	paint.content_root = one.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( ground.model, &wide, 64 );
	stock::bytes_copy ( card.model, &lying, 64 );
	ground.shape = graphics::solid::PLANE;
	card.shape = graphics::solid::CARD;
	card.picture = stock::text ( "card.png" );
	card.cutout = 0.5f;
	view.eye [ 1 ] = MESHES_GROUND_HEIGHT;
	view.light = one.light;
	view.items.push ( ground );
	view.items.push ( card );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

void tests::meshes_sprites_cut_and_shade ( check& report ) {

	meshes_panorama_case one;

	if ( !report.expect ( os::folder_temp_make ( "lathe-card", one.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	image::picture half;
	stock::list < uint8_t > png;

	half.create ( 2, 1, image::layout::RGBA8 );
	half.pixels [ 4 ] = 230;
	half.pixels [ 7 ] = 255;
	image::png_write ( half, png );
	os::file_replace ( stock::path_join ( one.root, "card.png" ), png.data ( ), png.count ( ) );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( one.root );

		return;

	}

	stock::list < uint8_t > pixels;
	stock::text why;

	one.light.sun [ 0 ] = -1.0f;
	one.light.sun [ 1 ] = -1.0f;
	one.light.sun [ 2 ] = 0.0f;
	one.light.sun_shadows = true;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 1.0f;
		one.light.ambient [ c ] = 0.15f;

	}

	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_card_fill, &one, pixels, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

	if ( !report.expect ( drawn && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4, why.empty ( ) ? "a card half see-through lying over the ground is drawn" : why.get ( ) ) )
		return;

	int32_t row = meshes_ground_x ( 0.0f );
	const uint8_t* opaque = pixels.data ( ) + ( row * MESHES_TEST_SIZE + meshes_ground_x ( 0.5f ) ) * 4;
	const uint8_t* under = pixels.data ( ) + ( row * MESHES_TEST_SIZE + meshes_ground_x ( -0.4f ) ) * 4;
	const uint8_t* beyond = pixels.data ( ) + ( row * MESHES_TEST_SIZE + meshes_ground_x ( -1.6f ) ) * 4;
	stock::writer said;

	said.add ( "the card's opaque half shows red, and through its clear half the ground shows, gray: " ).number ( opaque [ 0 ] ).letter ( '/' ).number ( opaque [ 1 ] ).add ( " and " ).number ( under [ 0 ] ).letter ( '/' ).number ( under [ 1 ] );
	report.expect ( meshes_light ( opaque [ 0 ] ) > meshes_light ( opaque [ 1 ] ) * 3.0f && stock::abs ( static_cast < int32_t > ( under [ 0 ] ) - static_cast < int32_t > ( under [ 1 ] ) ) < 12, said.get ( ) );
	said = stock::writer ( );
	said.add ( "the opaque half's shadow falls on the ground seen through the clear half, and the clear half casts none: " ).number ( under [ 1 ] ).add ( " against " ).number ( beyond [ 1 ] );
	report.expect ( under [ 1 ] + 40 < beyond [ 1 ], said.get ( ) );

}

void tests::meshes_particles_follow_their_formula ( check& report ) {

	play::drawing_emitter made;
	stock::list < graphics::mesh_item > items;
	stock::list < graphics::mesh_item > again;
	stock::vector3d origin = { 0.0, 0.0, 0.0 };

	made.numbers [ 2 ] = 10.0f;
	made.numbers [ 3 ] = 1.0f;
	made.numbers [ 4 ] = 2.0f;
	made.numbers [ 5 ] = 0.0f;
	made.numbers [ 6 ] = 0.0f;
	made.key = 77;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.55, items );
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.55, again );

	bool upward = items.count ( ) == 6;

	for ( int32_t i = 0; upward && i < items.count ( ); i++ )
		upward = upward && stock::abs ( items [ i ].model [ 12 ] ) < 0.0001f && stock::abs ( items [ i ].model [ 14 ] ) < 0.0001f && items [ i ].model [ 13 ] > 0.0f && items [ i ].blend == MESH_BLEND_ADD;

	report.expect ( upward && items [ 5 ].model [ 13 ] < items [ 0 ].model [ 13 ], "ten a second living a second, at 0.55 seconds six are alive, rising straight up, the newest lowest" );

	bool same = again.count ( ) == items.count ( );

	for ( int32_t i = 0; same && i < items.count ( ); i++ )
		same = same && items [ i ].model [ 13 ] == again [ i ].model [ 13 ];

	report.expect ( same, "the same moment always gives the same particles, so rewinds and replays show them as they were" );

	made.most = 3;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.55, items );
	report.expect ( items.count ( ) == 6 + 3, "with at most three, only the three newest are kept" );

	stock::list < graphics::mesh_item > falling;

	made.most = 500;
	made.numbers [ 4 ] = 0.0f;
	made.numbers [ 6 ] = 10.0f;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.5, falling );
	report.expect ( falling.count ( ) == 6 && stock::abs ( falling [ 0 ].model [ 13 ] + 1.25f ) < 0.001f, "gravity pulls a still particle half a second old down 1.25 meters" );

	stock::list < graphics::mesh_item > flood;

	made.numbers [ 2 ] = 1.0e30f;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.5, flood );
	report.same ( flood.count ( ), 500, "a rate past anything that can be drawn fills the emitter and no more" );
	made.numbers [ 2 ] = stock::float_infinity;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.5, flood );
	report.same ( flood.count ( ), 500, "and one that is not a number of particles gives none" );
	made.numbers [ 2 ] = 10.0f;
	made.numbers [ 3 ] = stock::float_infinity;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.5, flood );
	report.same ( flood.count ( ), 506, "particles that live forever are all still there" );

}

bool tests::meshes_blend_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view view;
	stock::matrix4 look = stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	const float depths [ 3 ] = { 0.0f, -1.0f, 0.5f };
	const float shifts [ 3 ] = { -0.4f, -0.4f, 0.6f };
	const int32_t blends [ 3 ] = { MESH_BLEND_ALPHA, MESH_BLEND_ALPHA, MESH_BLEND_ADD };

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.light.sun_color [ c ] = 0.0f;
		view.light.ambient [ c ] = 0.0f;

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		graphics::mesh_item card;
		stock::matrix4 placed = stock::translation ( { shifts [ k ], 0.0f, depths [ k ] } );

		stock::bytes_copy ( card.model, &placed, 64 );
		card.shape = graphics::solid::CARD;
		card.blend = blends [ k ];
		card.color [ 0 ] = 0.0f;
		card.color [ 1 ] = 0.0f;
		card.color [ 2 ] = 0.0f;
		card.color [ 3 ] = 0.8f;
		card.glow [ k == 1 ? 2 : k == 0 ? 0 : 1 ] = 1.0f;
		view.items.push ( card );

	}

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

void tests::meshes_blended_cards_sort_and_add ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_blend_fill, nullptr, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4, why.empty ( ) ? "see-through cards are drawn" : why.get ( ) ) )
		return;

	const uint8_t* overlap = pixels.data ( ) + ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 - 10 ) * 4;
	const uint8_t* bright = pixels.data ( ) + ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 + 14 ) * 4;
	stock::writer said;

	said.add ( "the near red card covers the far blue one though it came first in the list, sorted far to near: " ).number ( overlap [ 0 ] ).letter ( '/' ).number ( overlap [ 2 ] );
	report.expect ( overlap [ 0 ] > overlap [ 2 ] * 2 && overlap [ 2 ] > 10, said.get ( ) );
	said = stock::writer ( );
	said.add ( "and an added card brightens what is behind it by its own light: " ).number ( bright [ 1 ] );
	report.expect ( bright [ 1 ] > 150, said.get ( ) );

}

void tests::meshes_lamps_share_the_shadow_tiles ( check& report ) {

	graphics::mesh_light light;

	light.lamps.resize ( 5 );

	for ( int32_t i = 0; i < 5; i++ ) {

		light.lamps [ i ].shadows = true;
		light.lamps [ i ].range = 5.0f;

	}

	light.lamps [ 1 ].shadows = false;
	light.lamps [ 4 ].kind = MESH_LAMP_SPOT;
	graphics::shadows_lamp_tiles ( light );
	report.expect ( light.lamps [ 0 ].shadow_first == 0 && light.lamps [ 0 ].shadow_tiles == 6 && light.lamps [ 1 ].shadow_first == -1 && light.lamps [ 2 ].shadow_first == 6, "point lights take six tiles each, in the order the drawer ranked them, and lights without shadows take none" );
	report.expect ( light.lamps [ 3 ].shadow_first == -1 && light.lamps [ 4 ].shadow_first == 12 && light.lamps [ 4 ].shadow_tiles == 1 && light.lamp_tiles == 13, "a point light that no longer fits in the sixteen tiles goes without, and a spot light after it still gets one" );

	float face [ 16 ] = { };
	stock::matrix4 both;

	graphics::shadows_lamp_matrix ( light.lamps [ 0 ], 0, face );
	stock::bytes_copy ( &both, face, 64 );

	stock::vector4 seen = both * stock::vector4 { 2.0f, 0.0f, 0.0f, 1.0f };

	report.expect ( stock::abs ( seen.x / seen.w ) < 0.001f && stock::abs ( seen.y / seen.w ) < 0.001f, "a point light's first face looks down +X, so a point straight out along X lands in its middle" );

}

void tests::meshes_lamps_cast_shadows ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	meshes_shadow_case one;

	for ( int32_t i = 0; i < 3; i++ ) {

		one.light.sun_color [ i ] = 0.0f;
		one.light.ambient [ i ] = 0.05f;

	}

	one.light.lamps.resize ( 1 );
	one.light.lamps [ 0 ].position [ 0 ] = -2.0f;
	one.light.lamps [ 0 ].position [ 1 ] = 2.5f;
	one.light.lamps [ 0 ].position [ 2 ] = 0.0f;
	one.light.lamps [ 0 ].range = 9.0f;

	for ( int32_t i = 0; i < 3; i++ )
		one.light.lamps [ 0 ].color [ i ] = 3.0f;

	const char* kinds [ 2 ] = { "point", "spot" };
	int32_t shaded = ( meshes_ground_x ( 0.0f ) * MESHES_TEST_SIZE + meshes_ground_x ( 1.8f ) ) * 4;
	int32_t open = ( meshes_ground_x ( 0.0f ) * MESHES_TEST_SIZE + meshes_ground_x ( -1.2f ) ) * 4;

	for ( int32_t k = 0; k < 2; k++ ) {

		stock::list < uint8_t > with;
		stock::list < uint8_t > without;
		stock::text why;
		meshes_shadow_case lit = one;

		if ( k == 1 ) {

			lit.light.lamps [ 0 ].kind = MESH_LAMP_SPOT;
			lit.light.lamps [ 0 ].toward [ 0 ] = 0.7071068f;
			lit.light.lamps [ 0 ].toward [ 1 ] = -0.7071068f;
			lit.light.lamps [ 0 ].toward [ 2 ] = 0.0f;
			lit.light.lamps [ 0 ].outer = stock::cos ( 45.0f * stock::pi_float / 180.0f );
			lit.light.lamps [ 0 ].inner = stock::cos ( 35.0f * stock::pi_float / 180.0f );

		}

		meshes_shadow_case plain = lit;

		lit.light.lamps [ 0 ].shadows = true;

		bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &lit, with, why ) && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &plain, without, why );

		if ( !report.expect ( drawn && with.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4 && without.count ( ) == with.count ( ), why.empty ( ) ? "the cube beside a lamp is drawn with and without its shadow" : why.get ( ) ) )
			break;

		stock::writer said;

		said.add ( "a " ).add ( kinds [ k ] ).add ( " light's shadow falls on the ground past the cube: " ).number ( with [ shaded ] ).add ( " with it, " ).number ( without [ shaded ] ).add ( " without" );
		report.expect ( with [ shaded ] + 40 < without [ shaded ], said.get ( ) );
		said = stock::writer ( );
		said.add ( "and the ground on the lamp's side of the cube stays lit: " ).number ( with [ open ] ).add ( " against " ).number ( without [ open ] );
		report.expect ( stock::abs ( static_cast < int32_t > ( with [ open ] ) - static_cast < int32_t > ( without [ open ] ) ) < 8, said.get ( ) );

	}

	gpu::device_close ( on );

}

void tests::meshes_far_shadows_stay ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	meshes_shadow_case one;
	stock::list < uint8_t > pixels;
	stock::text why;

	one.shift = -70.0f;
	one.light.sun [ 0 ] = 1.0f;
	one.light.sun [ 1 ] = -1.0f;
	one.light.sun [ 2 ] = 0.6f;
	one.light.sun_shadows = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		one.light.sun_color [ i ] = 1.0f;
		one.light.ambient [ i ] = 0.15f;

	}

	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_case_fill, &one, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4, why.empty ( ) ? "a cube 70 meters from the scene's origin is drawn" : why.get ( ) ) )
		return;

	int32_t shadow = ( meshes_ground_x ( 0.65f ) * MESHES_TEST_SIZE + meshes_ground_x ( 1.05f ) ) * 4;
	int32_t lit = ( meshes_ground_x ( -0.65f ) * MESHES_TEST_SIZE + meshes_ground_x ( 1.05f ) ) * 4;
	stock::writer said;

	said.add ( "seventy meters out, past where one shadow map reached, a ring still gives the cube its shadow: " ).number ( pixels [ shadow ] ).add ( " against " ).number ( pixels [ lit ] );
	report.expect ( pixels [ shadow ] + 40 < pixels [ lit ], said.get ( ) );

}

void tests::meshes_sun_casts_shadows ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::mesh_light shaded;
	stock::list < uint8_t > with;
	stock::list < uint8_t > without;
	stock::text why;

	shaded.sun [ 0 ] = 1.0f;
	shaded.sun [ 1 ] = -1.0f;
	shaded.sun [ 2 ] = 0.6f;

	for ( int32_t i = 0; i < 3; i++ ) {

		shaded.sun_color [ i ] = 1.0f;
		shaded.ambient [ i ] = 0.15f;

	}

	graphics::mesh_light open = shaded;

	shaded.sun_shadows = true;

	bool drawn = graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_fill, &shaded, with, why ) && graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_shadow_fill, &open, without, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn && with.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4 && without.count ( ) == with.count ( ), why.empty ( ) ? "a floating cube over the ground is drawn with and without shadows" : why.get ( ) ) )
		return;

	int32_t shadow = ( meshes_ground_x ( 0.65f ) * MESHES_TEST_SIZE + meshes_ground_x ( 1.05f ) ) * 4;
	int32_t lit = ( meshes_ground_x ( -0.65f ) * MESHES_TEST_SIZE + meshes_ground_x ( 1.05f ) ) * 4;
	stock::writer said;

	said.add ( "the ground where the cube's shadow falls is darker than open ground: " ).number ( with [ shadow ] ).add ( " against " ).number ( with [ lit ] );
	report.expect ( with [ shadow ] + 60 < with [ lit ], said.get ( ) );
	said = stock::writer ( );
	said.add ( "and without shadows it is lit like the rest: " ).number ( without [ shadow ] ).add ( " against " ).number ( without [ lit ] );
	report.expect ( stock::abs ( static_cast < int32_t > ( without [ shadow ] ) - static_cast < int32_t > ( without [ lit ] ) ) < 24, said.get ( ) );
	report.expect ( stock::abs ( static_cast < int32_t > ( with [ lit ] ) - static_cast < int32_t > ( without [ lit ] ) ) < 6, "open ground looks the same either way, so the shadow does not darken what it should not" );

}

float tests::meshes_shadow_texel ( const graphics::mesh_light& light, const double* point, int32_t axis ) {

	float matrix [ 16 ] = { };
	stock::matrix4 both;

	graphics::shadows_matrix ( light, 0, matrix );
	stock::bytes_copy ( &both, matrix, 64 );

	stock::vector4 seen = both * stock::vector4 { static_cast < float > ( point [ 0 ] - light.origin [ 0 ] ), static_cast < float > ( point [ 1 ] - light.origin [ 1 ] ), static_cast < float > ( point [ 2 ] - light.origin [ 2 ] ), 1.0f };
	float place = ( ( axis == 0 ? seen.x : seen.y ) / seen.w * 0.5f + 0.5f ) * static_cast < float > ( MESH_RING_SIZE );

	return place - stock::floor ( place );

}

void tests::meshes_shadows_stay_on_the_world_grid ( check& report ) {

	graphics::mesh_light light;
	const double point [ 3 ] = { 3.3, 0.4, 1.7 };
	bool same = true;
	bool moved = false;
	float first_x = 0.0f;
	float first_y = 0.0f;

	light.sun [ 0 ] = 0.4f;
	light.sun [ 1 ] = -1.0f;
	light.sun [ 2 ] = 0.3f;

	for ( int32_t step = 0; step < 6; step++ ) {

		light.origin [ 0 ] = 0.137 * static_cast < double > ( step );
		light.origin [ 1 ] = 0.051 * static_cast < double > ( step );
		light.origin [ 2 ] = -0.093 * static_cast < double > ( step );

		float x = meshes_shadow_texel ( light, point, 0 );
		float y = meshes_shadow_texel ( light, point, 1 );

		if ( step == 0 ) {

			first_x = x;
			first_y = y;

		}

		same = same && stock::abs ( x - first_x ) < 0.02f && stock::abs ( y - first_y ) < 0.02f;

	}

	report.expect ( same, "as the camera moves, a point in the world keeps its place within its shadow texel, so shadow edges do not crawl" );

	light.origin [ 0 ] = 0.0;
	light.origin [ 1 ] = 0.0;
	light.origin [ 2 ] = 0.0;

	float rest = meshes_shadow_texel ( light, point, 0 );

	light.origin [ 0 ] = 0.011;
	moved = stock::abs ( meshes_shadow_texel ( light, point, 0 ) - rest ) < 0.02f;
	report.expect ( moved, "even for a move smaller than a texel" );

}

bool tests::meshes_finish_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const meshes_finish& asked = *static_cast < const meshes_finish* > ( given );
	graphics::scene_view view;
	graphics::mesh_item ground;
	stock::matrix4 look = stock::look_at ( { 0.0f, MESHES_GROUND_HEIGHT, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	stock::matrix4 wide = stock::scaling ( { 20.0f, 1.0f, 20.0f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( ground.model, &wide, 64 );
	ground.shape = graphics::solid::PLANE;
	ground.metal = asked.metal;
	ground.rough = asked.rough;

	for ( int32_t i = 0; i < 3; i++ )
		ground.color [ i ] = 0.3f;

	view.eye [ 1 ] = MESHES_GROUND_HEIGHT;
	view.light = asked.light;
	view.items.push ( ground );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

int32_t tests::meshes_finish_draw ( gpu::device on, float metal, float rough, int32_t at, stock::text& why ) {

	meshes_finish asked;
	stock::list < uint8_t > pixels;

	asked.metal = metal;
	asked.rough = rough;
	asked.light.sun [ 0 ] = 0.0f;
	asked.light.sun [ 1 ] = -1.0f;
	asked.light.sun [ 2 ] = 0.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		asked.light.sun_color [ i ] = 1.0f;
		asked.light.ambient [ i ] = 0.0f;

	}

	if ( !graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_finish_fill, &asked, pixels, why ) || pixels.count ( ) != MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4 )
		return -1;

	return pixels [ ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + at ) * 4 ];

}

void tests::meshes_surfaces_shine_by_metal_and_rough ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::text why;
	int32_t middle = MESHES_TEST_SIZE / 2;
	int32_t aside = meshes_ground_x ( 1.8f );
	int32_t smooth_middle = meshes_finish_draw ( on, 0.0f, 0.12f, middle, why );
	int32_t smooth_aside = meshes_finish_draw ( on, 0.0f, 0.12f, aside, why );
	int32_t rough_middle = meshes_finish_draw ( on, 0.0f, 1.0f, middle, why );
	int32_t rough_aside = meshes_finish_draw ( on, 0.0f, 1.0f, aside, why );
	int32_t metal_aside = meshes_finish_draw ( on, 1.0f, 0.12f, aside, why );

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "a smooth surface gathers the sun's reflection where it mirrors into the eye: " ).number ( smooth_middle ).add ( " there, " ).number ( smooth_aside ).add ( " aside" );
	report.expect ( smooth_middle > smooth_aside + 80, said.get ( ) );
	said = stock::writer ( );
	said.add ( "a rough one spreads it: " ).number ( rough_middle ).add ( " there, " ).number ( rough_aside ).add ( " aside" );
	report.expect ( rough_middle >= 0 && rough_middle - rough_aside < 40 && rough_middle < smooth_middle, said.get ( ) );
	said = stock::writer ( );
	said.add ( "and a metal gives no diffuse light away from its reflection: " ).number ( metal_aside ).add ( " against " ).number ( smooth_aside );
	report.expect ( metal_aside >= 0 && metal_aside * 2 < smooth_aside, said.get ( ) );

}

bool tests::meshes_ground_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view view;
	graphics::mesh_item ground;
	stock::matrix4 look = stock::look_at ( { 0.0f, MESHES_GROUND_HEIGHT, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;
	stock::matrix4 wide = stock::scaling ( { 20.0f, 1.0f, 20.0f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	stock::bytes_copy ( ground.model, &wide, 64 );
	ground.shape = graphics::solid::PLANE;
	view.eye [ 1 ] = MESHES_GROUND_HEIGHT;
	view.light = *static_cast < const graphics::mesh_light* > ( given );
	view.items.push ( ground );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( MESHES_TEST_SIZE ), static_cast < float > ( MESHES_TEST_SIZE ) );

}

float tests::meshes_light ( uint8_t shown ) {

	return gpu::format_srgb_decode ( static_cast < float > ( shown ) / 255.0f );

}

int32_t tests::meshes_ground_x ( float meters ) {

	float half = MESHES_GROUND_HEIGHT * stock::tan ( stock::pi_float / 6.0f );

	return MESHES_TEST_SIZE / 2 + static_cast < int32_t > ( meters / half * static_cast < float > ( MESHES_TEST_SIZE / 2 ) );

}

bool tests::meshes_ground_draw ( gpu::device on, const graphics::mesh_light& light, stock::list < uint8_t >& pixels, stock::text& why ) {

	graphics::mesh_light kept = light;

	return graphics::offscreen_draw ( on, MESHES_TEST_SIZE, MESHES_TEST_SIZE, nullptr, meshes_ground_fill, &kept, pixels, why ) && pixels.count ( ) == MESHES_TEST_SIZE * MESHES_TEST_SIZE * 4;

}

void tests::meshes_lamps_light_what_they_reach ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::mesh_light dark;
	stock::list < uint8_t > unlit;
	stock::list < uint8_t > pointed;
	stock::list < uint8_t > spotted;
	stock::text why;

	for ( int32_t i = 0; i < 3; i++ ) {

		dark.sun_color [ i ] = 0.0f;
		dark.ambient [ i ] = 0.0f;

	}

	graphics::mesh_light point = dark;
	graphics::mesh_light spot = dark;

	point.lamps.resize ( 1 );
	point.lamps [ 0 ].position [ 1 ] = 0.5f;
	point.lamps [ 0 ].range = 1.5f;
	spot.lamps.resize ( 1 );
	spot.lamps [ 0 ].position [ 1 ] = 2.0f;
	spot.lamps [ 0 ].range = 10.0f;
	spot.lamps [ 0 ].kind = MESH_LAMP_SPOT;
	spot.lamps [ 0 ].toward [ 1 ] = -1.0f;
	spot.lamps [ 0 ].toward [ 2 ] = 0.0f;
	spot.lamps [ 0 ].outer = stock::cos ( 20.0f * stock::pi_float / 180.0f );
	spot.lamps [ 0 ].inner = stock::cos ( 12.0f * stock::pi_float / 180.0f );

	bool drawn = meshes_ground_draw ( on, dark, unlit, why ) && meshes_ground_draw ( on, point, pointed, why ) && meshes_ground_draw ( on, spot, spotted, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the ground is drawn under no lamp, a point lamp and a spot lamp" : why.get ( ) ) )
		return;

	int32_t middle = ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	int32_t two_meters = ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + meshes_ground_x ( 2.0f ) ) * 4;
	int32_t one_and_half = ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + meshes_ground_x ( 1.5f ) ) * 4;
	stock::writer said;

	said.add ( "with no light the ground is dark: " ).number ( unlit [ middle ] );
	report.expect ( unlit [ middle ] < 8, said.get ( ) );
	said = stock::writer ( );
	said.add ( "a point lamp half a meter up lights the ground under it: " ).number ( pointed [ middle ] );
	report.expect ( pointed [ middle ] > 120, said.get ( ) );
	report.expect ( pointed [ two_meters ] < 8, "and nothing past its range of a meter and a half" );
	said = stock::writer ( );
	said.add ( "a spot lamp two meters up pointing down lights inside its 40 degree cone: " ).number ( spotted [ middle ] );
	report.expect ( spotted [ middle ] > 60, said.get ( ) );
	report.expect ( spotted [ one_and_half ] < 8, "and nothing outside it, a meter and a half off to the side" );

}

void tests::meshes_lamps_add_up_as_light ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	graphics::mesh_light lit [ 3 ];
	stock::list < uint8_t > pixels [ 3 ];
	stock::text why;
	bool drawn = true;

	for ( int32_t k = 0; k < 3; k++ ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			lit [ k ].sun_color [ i ] = 0.0f;
			lit [ k ].ambient [ i ] = 0.0f;

		}

		for ( int32_t side = 0; side < 2; side++ ) {

			if ( k != 2 && k != side )
				continue;

			graphics::mesh_lamp& lamp = lit [ k ].lamps.push ( graphics::mesh_lamp ( ) );

			lamp.position [ 0 ] = side == 0 ? -1.0f : 1.0f;
			lamp.position [ 1 ] = 1.0f;

			for ( int32_t i = 0; i < 3; i++ )
				lamp.color [ i ] = side == 0 ? 0.4f : 0.2f;

		}

		drawn = drawn && meshes_ground_draw ( on, lit [ k ], pixels [ k ], why );

	}

	gpu::device_close ( on );

	if ( !report.expect ( drawn, why.empty ( ) ? "the ground is drawn under one lamp, the other and both" : why.get ( ) ) )
		return;

	int32_t middle = ( MESHES_TEST_SIZE / 2 * MESHES_TEST_SIZE + MESHES_TEST_SIZE / 2 ) * 4;
	float light [ 3 ] = { };
	stock::writer said;

	for ( int32_t k = 0; k < 3; k++ )
		light [ k ] = ( meshes_light ( pixels [ k ] [ middle - 4 ] ) + meshes_light ( pixels [ k ] [ middle ] ) ) * 0.5f;

	said.add ( "two lamps give the light of one and the light of the other: " ).real ( light [ 0 ] ).add ( " and " ).real ( light [ 1 ] ).add ( " alone, " ).real ( light [ 2 ] ).add ( " together" );
	report.expect ( light [ 1 ] > 0.02f && stock::abs ( light [ 0 ] / light [ 1 ] - 2.0f ) < 0.05f && stock::abs ( light [ 2 ] / ( light [ 0 ] + light [ 1 ] ) - 1.0f ) < 0.02f, said.get ( ) );

}

void tests::meshes_tests ( suite& into ) {

	into.add ( "meshes_solids_are_closed_and_unit_sized", meshes_solids_are_closed_and_unit_sized );
	into.add ( "meshes_solids_lay_pictures_upright", meshes_solids_lay_pictures_upright );
	into.add ( "meshes_draw_lit_solids_with_depth", meshes_draw_lit_solids_with_depth );
	into.add ( "meshes_lamps_light_what_they_reach", meshes_lamps_light_what_they_reach );
	into.add ( "meshes_lamps_add_up_as_light", meshes_lamps_add_up_as_light );
	into.add ( "meshes_sun_casts_shadows", meshes_sun_casts_shadows );
	into.add ( "meshes_shadows_stay_on_the_world_grid", meshes_shadows_stay_on_the_world_grid );
	into.add ( "meshes_rings_reach_far", meshes_rings_reach_far );
	into.add ( "meshes_larger_rings_sharpen_shadows", meshes_larger_rings_sharpen_shadows );
	into.add ( "meshes_shadow_rings_blend_and_fade", meshes_shadow_rings_blend_and_fade );
	into.add ( "meshes_far_shadows_stay", meshes_far_shadows_stay );
	into.add ( "meshes_lamps_share_the_shadow_tiles", meshes_lamps_share_the_shadow_tiles );
	into.add ( "meshes_lamps_cast_shadows", meshes_lamps_cast_shadows );
	into.add ( "meshes_sky_fills_the_background", meshes_sky_fills_the_background );
	into.add ( "meshes_sky_lights_surfaces", meshes_sky_lights_surfaces );
	into.add ( "meshes_sky_comes_from_the_world", meshes_sky_comes_from_the_world );
	into.add ( "meshes_sky_pictures_light_by_harmonics", meshes_sky_pictures_light_by_harmonics );
	into.add ( "meshes_sky_pictures_draw_and_light", meshes_sky_pictures_draw_and_light );
	into.add ( "meshes_sprites_face_their_way", meshes_sprites_face_their_way );
	into.add ( "meshes_sprites_cut_and_shade", meshes_sprites_cut_and_shade );
	into.add ( "meshes_particles_follow_their_formula", meshes_particles_follow_their_formula );
	into.add ( "meshes_blended_cards_sort_and_add", meshes_blended_cards_sort_and_add );
	into.add ( "meshes_surfaces_shine_by_metal_and_rough", meshes_surfaces_shine_by_metal_and_rough );

}