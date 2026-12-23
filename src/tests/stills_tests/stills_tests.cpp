#include "tests/stills_tests/stills_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/panels_tests/panels_tests.h"
#include "gpu/formats/formats.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/stills/rays/rays.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::stills_look ( graphics::scene_view& view, stock::vector3 eye, stock::vector3 at ) {

	stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * stock::look_at ( eye, at, { 0.0f, 1.0f, 0.0f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 0 ] = eye.x;
	view.eye [ 1 ] = eye.y;
	view.eye [ 2 ] = eye.z;
	view.post.smoothing = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.light.sun_color [ c ] = 0.0f;
		view.light.ambient [ c ] = 0.0f;

	}

}

graphics::mesh_item& tests::stills_add ( graphics::scene_view& view, graphics::solid shape, stock::vector3 at, stock::vector3 size, stock::vector3 color ) {

	graphics::mesh_item& item = view.items.push ( graphics::mesh_item ( ) );
	stock::matrix4 place = stock::translation ( at ) * stock::scaling ( size );

	item.shape = shape;
	item.color [ 0 ] = color.x;
	item.color [ 1 ] = color.y;
	item.color [ 2 ] = color.z;
	stock::bytes_copy ( item.model, &place, 64 );

	return item;

}

bool tests::stills_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	return graphics::canvas_scene ( paint, static_cast < stills_case* > ( given )->view, 0.0f, 0.0f, STILLS_TEST_SIZE, STILLS_TEST_SIZE );

}

bool tests::stills_trace ( check& report, const graphics::scene_view& view, int32_t samples, int32_t bounces, image::picture& out ) {

	graphics::still_scene scene;
	graphics::path_settings how;
	jobs::pool workers;

	how.width = STILLS_TEST_SIZE;
	how.height = STILLS_TEST_SIZE;
	how.samples = samples;
	how.bounces = bounces;
	graphics::scenes_begin ( scene, view.light, view.view_projection );
	scene.clear = { view.clear [ 0 ], view.clear [ 1 ], view.clear [ 2 ] };

	for ( int32_t i = 0; i < view.items.count ( ); i++ )
		graphics::scenes_item ( scene, view.items [ i ] );

	bool fine = workers.start ( ) && graphics::scenes_end ( scene ) && graphics::paths_draw ( scene, how, workers, out );

	workers.stop ( );

	return report.expect ( fine, "a still is worked out" );

}

stock::vector3 tests::stills_middle ( const image::picture& from, int32_t x, int32_t y, int32_t around ) {

	stock::vector3 sum;

	for ( int32_t dy = -around; dy <= around; dy++ ) {

		for ( int32_t dx = -around; dx <= around; dx++ ) {

			float color [ 4 ];

			from.read ( x + dx, y + dy, color );
			sum = sum + stock::vector3 { color [ 0 ], color [ 1 ], color [ 2 ] };

		}

	}

	return sum / static_cast < float > ( ( around * 2 + 1 ) * ( around * 2 + 1 ) );

}

void tests::stills_rays_find_the_nearest_triangle ( check& report ) {

	stock::random_state random = stock::random_seeded ( 7 );
	graphics::still_scene scene;
	int32_t wrong = 0;
	int32_t met = 0;

	for ( int32_t i = 0; i < STILLS_TEST_TRIANGLES; i++ ) {

		stock::vector3 middle = { stock::random_between ( random, -10.0f, 10.0f ), stock::random_between ( random, -10.0f, 10.0f ), stock::random_between ( random, -10.0f, 10.0f ) };

		for ( int32_t k = 0; k < 3; k++ )
			scene.points.push ( middle + stock::vector3 { stock::random_between ( random, -1.0f, 1.0f ), stock::random_between ( random, -1.0f, 1.0f ), stock::random_between ( random, -1.0f, 1.0f ) } );

		scene.triangles.push ( { { i * 3, i * 3 + 1, i * 3 + 2 }, 0 } );

	}

	graphics::rays_build ( scene.points, scene.triangles, scene.tree );

	for ( int32_t i = 0; i < STILLS_TEST_RAYS; i++ ) {

		stock::vector3 from = { stock::random_between ( random, -12.0f, 12.0f ), stock::random_between ( random, -12.0f, 12.0f ), stock::random_between ( random, -12.0f, 12.0f ) };
		stock::vector3 way = stock::normalize ( stock::vector3 { stock::random_between ( random, -1.0f, 1.0f ), i % 4 == 0 ? 0.0f : stock::random_between ( random, -1.0f, 1.0f ), stock::random_between ( random, 0.01f, 1.0f ) } );
		graphics::ray_hit hit;
		graphics::ray_hit plain;
		graphics::path_nearest nearest { scene, from, way, hit };

		graphics::rays_walk ( scene.tree, from, way, hit.away, nearest );

		for ( int32_t k = 0; k < STILLS_TEST_TRIANGLES; k++ )
			if ( graphics::rays_touch ( scene.points, scene.triangles [ k ], from, way, plain ) )
				plain.triangle = k;

		wrong += hit.triangle != plain.triangle || hit.away != plain.away ? 1 : 0;
		met += plain.triangle >= 0 ? 1 : 0;

	}

	report.same ( wrong, 0, "every ray meets the triangle that looking at all of them finds" );
	report.expect ( met > STILLS_TEST_RAYS / 4 && met < STILLS_TEST_RAYS, "some rays meet one and some do not" );

}

void tests::stills_mirrors_lose_no_light ( check& report ) {

	const float roughs [ ] = { 0.1f, 0.5f, 1.0f };

	for ( float rough : roughs ) {

		graphics::scene_view view;
		image::picture made;
		stock::writer said;

		stills_look ( view, { 0.0f, 0.0f, 3.0f }, { } );
		view.light.sky = true;

		for ( int32_t c = 0; c < 3; c++ ) {

			view.light.sky_top [ c ] = 1.0f;
			view.light.sky_horizon [ c ] = 1.0f;
			view.light.sky_ground [ c ] = 1.0f;

		}

		graphics::mesh_item& ball = stills_add ( view, graphics::solid::SPHERE, { }, { 2.0f, 2.0f, 2.0f }, { 1.0f, 1.0f, 1.0f } );

		ball.metal = 1.0f;
		ball.rough = rough;

		if ( !stills_trace ( report, view, 512, 8, made ) )
			return;

		float seen = stills_middle ( made, 32, 32, 6 ).x;

		said.add ( "a white metal ball in an even white sky cannot be told from it: " );
		said.fixed ( static_cast < double > ( seen ), 4 );
		report.expect ( stock::abs ( seen - 1.0f ) < 0.01f, said.get ( ) );

	}

}

void tests::stills_match_the_drawn_picture ( check& report ) {

	stills_case one;
	image::picture made;
	stock::list < uint8_t > pixels;
	stock::text why;
	gpu::device on = reference_device_open ( report );
	int32_t far = 0;
	int32_t worst = 0;

	stills_look ( one.view, { 0.0f, 2.0f, 4.0f }, { 0.0f, 0.5f, 0.0f } );
	stills_add ( one.view, graphics::solid::PLANE, { }, { 40.0f, 1.0f, 40.0f }, { 0.4f, 0.5f, 0.3f } );
	stills_add ( one.view, graphics::solid::SPHERE, { -0.8f, 0.6f, 0.0f }, { 1.2f, 1.2f, 1.2f }, { 0.7f, 0.2f, 0.1f } ).rough = 0.4f;
	stills_add ( one.view, graphics::solid::CUBE, { 0.9f, 0.5f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.6f, 0.6f, 0.2f } ).metal = 1.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.view.light.sun_color [ c ] = 0.7f;

	graphics::mesh_lamp& lamp = one.view.light.lamps.push ( graphics::mesh_lamp ( ) );

	lamp.position [ 1 ] = 2.0f;
	lamp.position [ 2 ] = 1.5f;
	lamp.color [ 1 ] = 0.5f;

	bool drawn = graphics::offscreen_draw ( on, STILLS_TEST_SIZE, STILLS_TEST_SIZE, nullptr, stills_fill, &one, pixels, why );

	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == STILLS_TEST_SIZE * STILLS_TEST_SIZE * 4, "the scene is drawn" ) || !stills_trace ( report, one.view, 256, 0, made ) )
		return;

	for ( int32_t i = 0; i < STILLS_TEST_SIZE * STILLS_TEST_SIZE; i++ ) {

		float color [ 4 ];
		int32_t off = 0;

		made.read ( i % STILLS_TEST_SIZE, i / STILLS_TEST_SIZE, color );

		for ( int32_t c = 0; c < 3; c++ )
			off = stock::max ( off, stock::abs ( static_cast < int32_t > ( gpu::format_srgb_encode ( stock::clamp ( color [ c ], 0.0f, 1.0f ) ) * 255.0f + 0.5f ) - pixels [ i * 4 + c ] ) );

		far += off > 3 ? 1 : 0;
		worst = stock::max ( worst, off );

	}

	stock::writer said;

	said.add ( "a still with no bounces is the drawn picture, but for edges: " );
	said.number ( far );
	said.add ( " pixels are more than 3 of 255 apart, the worst " );
	said.number ( worst );
	report.expect ( far < STILLS_TEST_SIZE * STILLS_TEST_SIZE / 25, said.get ( ) );

}

void tests::stills_area_lights_add_up ( check& report ) {

	const int32_t forms [ ] = { MESH_LAMP_FLAT, MESH_LAMP_DISC, MESH_LAMP_TUBE, MESH_LAMP_BALL };

	for ( int32_t form : forms ) {

		panels_case one;
		graphics::scene_view view;
		image::picture made;
		float total = 0.0f;
		float most = 0.0f;
		int32_t counted = 0;

		one.form = form;
		one.light = form == MESH_LAMP_TUBE ? 3.0f : 1.0f;
		stills_look ( view, { 0.0f, 1.2f, 2.5f }, { } );
		stills_add ( view, graphics::solid::PLANE, { }, { 40.0f, 1.0f, 40.0f }, { 1.0f, 1.0f, 1.0f } );

		graphics::mesh_lamp& lamp = view.light.lamps.push ( graphics::mesh_lamp ( ) );

		lamp.kind = MESH_LAMP_PANEL;
		lamp.form = form;
		lamp.position [ 1 ] = one.height;
		lamp.position [ 2 ] = -1.2f;
		lamp.range = 1000.0f;
		lamp.toward [ 2 ] = 1.0f;
		lamp.half_wide = form == MESH_LAMP_BALL ? PANELS_TEST_BALL : 0.6f;
		lamp.half_high = form == MESH_LAMP_TUBE ? PANELS_TEST_TUBE : 0.5f;

		for ( int32_t c = 0; c < 3; c++ )
			lamp.color [ c ] = one.light;

		if ( !stills_trace ( report, view, 1024, 0, made ) )
			return;

		for ( int32_t y = 26; y < 62; y += 6 ) {

			for ( int32_t x = 8; x < 60; x += 12 ) {

				stock::vector3 at = panels_floor ( x, y );

				if ( at.z < -1.0f )
					continue;

				float wanted = panels_summed ( one, at, 0 );
				float off = stock::abs ( stills_middle ( made, x, y, 1 ).x - wanted );

				total += off;
				most = stock::max ( most, off );
				counted++;

			}

		}

		stock::writer said;

		said.add ( "light shape " );
		said.number ( form );
		said.add ( " lights a floor as the sum of its points, off by " );
		said.fixed ( total / static_cast < float > ( stock::max ( counted, 1 ) ), 4 );
		said.add ( " on average and at most " );
		said.fixed ( most, 4 );
		report.expect ( counted > 10 && total < 0.01f * static_cast < float > ( counted ) && most < 0.03f, said.get ( ) );

	}

}

void tests::stills_throw_light_between_surfaces ( check& report ) {

	graphics::scene_view view;
	image::picture without;
	image::picture with;

	stills_look ( view, { 0.0f, 0.5f, 3.0f }, { 0.0f, 0.5f, 0.0f } );
	stills_add ( view, graphics::solid::PLANE, { }, { 400.0f, 1.0f, 400.0f }, { 0.8f, 0.4f, 0.0f } ).rough = 1.0f;
	stills_add ( view, graphics::solid::CUBE, { 0.0f, 0.5f, -0.5f }, { 1.0f, 1.0f, 1.0f }, { 0.5f, 0.5f, 0.5f } ).rough = 1.0f;
	view.light.sun [ 0 ] = 0.0f;
	view.light.sun [ 1 ] = -1.0f;
	view.light.sun [ 2 ] = 0.0f;
	view.light.sun_shadows = true;

	for ( int32_t c = 0; c < 3; c++ )
		view.light.sun_color [ c ] = 1.0f;

	if ( !stills_trace ( report, view, 64, 0, without ) || !stills_trace ( report, view, 1024, 1, with ) )
		return;

	stock::vector3 dark = stills_middle ( without, 32, 32, 3 );
	stock::vector3 lit = stills_middle ( with, 32, 32, 3 );
	stock::writer said;

	said.add ( "a wall beside a sunlit floor is lit by half of what the floor gives back: " );
	said.fixed ( lit.x, 4 );
	said.add ( " and " );
	said.fixed ( lit.y, 4 );
	report.expect ( graphics::paths_most ( dark ) < 0.0001f, "with no bounces the side of a cube under a sun straight above is black" );
	report.expect ( stock::abs ( lit.x - 0.8f * 0.96f * 0.5f * 0.5f ) < 0.02f && stock::abs ( lit.y - 0.4f * 0.96f * 0.5f * 0.5f ) < 0.02f && lit.z < 0.02f, said.get ( ) );

}

void tests::stills_repeat_exactly ( check& report ) {

	graphics::scene_view view;
	image::picture first;
	image::picture second;

	stills_look ( view, { 0.0f, 1.0f, 3.0f }, { } );
	stills_add ( view, graphics::solid::TORUS, { }, { 2.0f, 2.0f, 2.0f }, { 0.5f, 0.6f, 0.7f } );
	view.light.ambient [ 0 ] = 1.0f;

	if ( stills_trace ( report, view, 8, 4, first ) && stills_trace ( report, view, 8, 4, second ) )
		report.expect ( first.same ( second ), "the same still comes out the same however the work was shared out" );

}

void tests::stills_tests ( suite& into ) {

	into.add ( "stills_rays_find_the_nearest_triangle", stills_rays_find_the_nearest_triangle );
	into.add ( "stills_mirrors_lose_no_light", stills_mirrors_lose_no_light );
	into.add ( "stills_match_the_drawn_picture", stills_match_the_drawn_picture );
	into.add ( "stills_area_lights_add_up", stills_area_lights_add_up );
	into.add ( "stills_throw_light_between_surfaces", stills_throw_light_between_surfaces );
	into.add ( "stills_repeat_exactly", stills_repeat_exactly );

}