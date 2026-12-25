#include "tests/stills_tests/stills_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/panels_tests/panels_tests.h"
#include "gpu/formats/formats.h"
#include "image/tga/tga.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "graphics/offscreen/offscreen.h"
#include "stock/math/rays/rays.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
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

	stills_case& one = *static_cast < stills_case* > ( given );

	paint.content_root = one.root;
	paint.still = one.still;

	return graphics::canvas_scene ( paint, one.view, 0.0f, 0.0f, STILLS_TEST_SIZE, STILLS_TEST_SIZE );

}

bool tests::stills_trace ( check& report, const stills_case& one, int32_t samples, int32_t bounces, image::picture& out ) {

	graphics::still_scene scene;
	graphics::path_settings how;
	jobs::pool workers;
	const graphics::scene_view& view = one.view;

	how.width = STILLS_TEST_SIZE;
	how.height = STILLS_TEST_SIZE;
	how.samples = samples;
	how.bounces = bounces;
	scene.root = one.root;
	graphics::scenes_begin ( scene, view.light, view.view_projection );
	scene.clear = { view.clear [ 0 ], view.clear [ 1 ], view.clear [ 2 ] };

	for ( int32_t i = 0; i < view.items.count ( ); i++ )
		graphics::scenes_item ( scene, view.items [ i ] );

	bool fine = workers.start ( ) && graphics::scenes_end ( scene ) && graphics::paths_draw ( scene, how, workers, out );

	workers.stop ( );

	return report.expect ( fine && scene.problems.empty ( ), scene.problems.empty ( ) ? "a still is worked out" : scene.problems [ 0 ].get ( ) );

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

	scene.surfaces.push ( graphics::still_surface ( ) );
	scene.uvs.fill ( scene.points.count ( ), stock::vector2 ( ) );
	stock::rays_build ( scene.points, scene.triangles, scene.tree );

	for ( int32_t i = 0; i < STILLS_TEST_RAYS; i++ ) {

		stock::vector3 from = { stock::random_between ( random, -12.0f, 12.0f ), stock::random_between ( random, -12.0f, 12.0f ), stock::random_between ( random, -12.0f, 12.0f ) };
		stock::vector3 way = stock::normalize ( stock::vector3 { stock::random_between ( random, -1.0f, 1.0f ), i % 4 == 0 ? 0.0f : stock::random_between ( random, -1.0f, 1.0f ), stock::random_between ( random, 0.01f, 1.0f ) } );
		stock::ray_hit hit;
		stock::ray_hit plain;
		graphics::path_nearest nearest { scene, from, way, hit, random };

		stock::rays_walk ( scene.tree, from, way, hit.away, nearest );

		for ( int32_t k = 0; k < STILLS_TEST_TRIANGLES; k++ )
			if ( stock::rays_touch ( scene.points, scene.triangles [ k ], from, way, plain ) )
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

		stills_case one;
		graphics::scene_view& view = one.view;
		image::picture made;
		stock::writer said;

		stills_look ( view, { 0.0f, 0.0f, 3.0f }, { } );
		stills_even_sky ( view );

		graphics::mesh_item& ball = stills_add ( view, graphics::solid::SPHERE, { }, { 2.0f, 2.0f, 2.0f }, { 1.0f, 1.0f, 1.0f } );

		ball.metal = 1.0f;
		ball.rough = rough;

		if ( !stills_trace ( report, one, 512, 8, made ) )
			return;

		float seen = stills_middle ( made, 32, 32, 6 ).x;

		said.add ( "a white metal ball in an even white sky cannot be told from it: " );
		said.fixed ( static_cast < double > ( seen ), 4 );
		report.expect ( stock::abs ( seen - 1.0f ) < 0.01f, said.get ( ) );

	}

}

void tests::stills_even_sky ( graphics::scene_view& view ) {

	view.light.sky = true;
	view.light.sky_light = 1.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.light.sky_top [ c ] = 1.0f;
		view.light.sky_horizon [ c ] = 1.0f;
		view.light.sky_ground [ c ] = 1.0f;

	}

}

void tests::stills_compare ( check& report, stills_case& one, const char* what ) {

	graphics::still_order still;
	jobs::pool workers;
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > traced;
	stock::text why;
	stock::writer said;
	gpu::device on = reference_device_open ( report );
	int32_t far = 0;
	int32_t worst = 0;
	int32_t lit = 0;
	bool drawn = graphics::offscreen_draw ( on, STILLS_TEST_SIZE, STILLS_TEST_SIZE, nullptr, stills_fill, &one, pixels, why );

	still.samples = 256;
	still.bounces = 0;
	still.crew = &workers;
	one.still = &still;
	drawn = drawn && workers.start ( ) && graphics::offscreen_draw ( on, STILLS_TEST_SIZE, STILLS_TEST_SIZE, nullptr, stills_fill, &one, traced, why, 2 );
	one.still = nullptr;
	workers.stop ( );
	report.expect ( still.problems.empty ( ), still.problems.empty ( ) ? "nothing is missing" : still.problems [ 0 ].get ( ) );
	report.same ( still.shots.count ( ), 1, "two frames of one view are traced once" );
	graphics::developing_end ( still, on );
	gpu::device_close ( on );

	if ( !report.expect ( drawn && pixels.count ( ) == STILLS_TEST_SIZE * STILLS_TEST_SIZE * 4 && traced.count ( ) == pixels.count ( ), why.empty ( ) ? "the scene is drawn and traced" : why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < STILLS_TEST_SIZE * STILLS_TEST_SIZE; i++ ) {

		int32_t off = 0;

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t low = 255;
			int32_t high = 0;

			for ( int32_t k = 0; k < 9; k++ ) {

				int32_t x = stock::clamp ( i % STILLS_TEST_SIZE + k % 3 - 1, 0, STILLS_TEST_SIZE - 1 );
				int32_t y = stock::clamp ( i / STILLS_TEST_SIZE + k / 3 - 1, 0, STILLS_TEST_SIZE - 1 );
				int32_t near = pixels [ ( y * STILLS_TEST_SIZE + x ) * 4 + c ];

				low = stock::min ( low, near );
				high = stock::max ( high, near );

			}

			off = stock::max ( off, stock::max ( low - traced [ i * 4 + c ], traced [ i * 4 + c ] - high ) );

		}

		lit += pixels [ i * 4 + 1 ] > 40 ? 1 : 0;
		far += off > 3 ? 1 : 0;
		worst = stock::max ( worst, off );

	}

	said.add ( what ).add ( ": " ).number ( far ).add ( " pixels are more than 3 of 255 outside what is drawn within a pixel of them, the worst " ).number ( worst );
	report.expect ( lit > STILLS_TEST_SIZE * STILLS_TEST_SIZE / 4, "much of the picture is lit" );
	report.expect ( far < 8, said.get ( ) );

}

void tests::stills_match_the_drawn_picture ( check& report ) {

	stills_case one;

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
	stills_compare ( report, one, "a still with no bounces is the drawn picture" );

}

bool tests::stills_picture ( const stills_case& one, const char* name, const uint8_t* first, const uint8_t* second ) {

	image::picture made;
	stock::list < uint8_t > file;

	made.create ( 8, 8, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 64; i++ )
		stock::bytes_copy ( made.row ( i / 8 ) + i % 8 * 4, ( i / 8 / 2 + i % 8 / 2 ) % 2 == 0 ? first : second, 4 );

	return image::tga_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, name ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

void tests::stills_materials_match_the_drawn_picture ( check& report ) {

	stills_case one;
	const char* words = "lathe material 1\ncolor 0.9 1 0.8 1\nrough 0.8\npicture \"color.tga\"\nbumps \"bumps.tga\"\nfinish \"finish.tga\"\ntiling 0.5 0.5\n";
	const uint8_t colors [ 2 ] [ 4 ] = { { 230, 120, 40, 255 }, { 60, 200, 90, 90 } };
	const uint8_t bumps [ 2 ] [ 4 ] = { { 170, 128, 245, 255 }, { 128, 90, 240, 255 } };
	const uint8_t finish [ 2 ] [ 4 ] = { { 255, 255, 0, 255 }, { 255, 120, 200, 255 } };
	bool written = os::folder_temp_make ( "lathe-stills", one.root ) == os::file_error::NONE && stills_picture ( one, "color.tga", colors [ 0 ], colors [ 1 ] ) && stills_picture ( one, "bumps.tga", bumps [ 0 ], bumps [ 1 ] ) && stills_picture ( one, "finish.tga", finish [ 0 ], finish [ 1 ] ) && os::file_replace ( stock::path_join ( one.root, "one.material" ), words, stock::length ( words ) ) == os::file_error::NONE;

	if ( report.expect ( written, "a material with pictures is written" ) ) {

		stills_look ( one.view, { 1.1f, 1.3f, 1.3f }, { 0.0f, -0.1f, 0.0f } );
		stills_add ( one.view, graphics::solid::PLANE, { 0.0f, -1.0f, 0.0f }, { 40.0f, 1.0f, 40.0f }, { 0.4f, 0.5f, 0.3f } );
		stills_add ( one.view, graphics::solid::CUBE, { }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } ).material = stock::name ( "one.material" );
		one.view.items [ 1 ].metal = 1.0f;
		one.view.items [ 1 ].rough = 1.0f;

		for ( int32_t c = 0; c < 3; c++ )
			one.view.light.sun_color [ c ] = 1.0f;

		stills_compare ( report, one, "pictures, bumps and finish of a material show as they are drawn" );

	}

	os::folder_remove_tree ( one.root );

}

void tests::stills_models_match_the_drawn_picture ( check& report ) {

	stills_case one;
	const char* shape = "mtllib corner.mtl\n"
		"v -1 0 1\nv 1 0 1\nv 1 0 -1\nv -1 0 -1\nv 1 1.5 -1\nv -1 1.5 -1\nv -1 0 -1.4\nv -1 1.5 -1.4\n"
		"vt 0 0\nvt 2 0\nvt 2 2\nvt 0 2\nvn 0 1 0\nvn 0 0 1\nvn -1 0 0\n"
		"usemtl tiles\nf 1/1/1 2/2/1 3/3/1 4/4/1\nusemtl brass\nf 4/1/2 3/2/2 5/3/2 6/4/2\nf 7/1/3 4/2/3 6/3/3 8/4/3\n";
	const char* looks = "newmtl tiles\nKd 1 1 1\nPr 0.7\nmap_Kd tiles.tga\nnewmtl brass\nKd 0.8 0.6 0.2\nPm 1\nPr 0.5\n";
	const uint8_t tiles [ 2 ] [ 4 ] = { { 220, 210, 190, 255 }, { 60, 90, 140, 255 } };
	bool written = os::folder_temp_make ( "lathe-stills", one.root ) == os::file_error::NONE && stills_picture ( one, "tiles.tga", tiles [ 0 ], tiles [ 1 ] ) && os::file_replace ( stock::path_join ( one.root, "corner.obj" ), shape, stock::length ( shape ) ) == os::file_error::NONE && os::file_replace ( stock::path_join ( one.root, "corner.mtl" ), looks, stock::length ( looks ) ) == os::file_error::NONE;

	if ( report.expect ( written, "a model of two parts is written" ) ) {

		stills_look ( one.view, { -1.2f, 1.6f, 2.6f }, { 0.0f, 0.4f, -0.2f } );

		graphics::mesh_item& corner = stills_add ( one.view, graphics::solid::CUBE, { 0.1f, 0.0f, 0.0f }, { 1.2f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f } );

		corner.file = stock::name ( "corner.obj" );
		corner.metal = 1.0f;
		corner.rough = 1.0f;

		for ( int32_t c = 0; c < 3; c++ )
			one.view.light.sun_color [ c ] = 1.0f;

		stills_compare ( report, one, "the parts of a model and their pictures show as they are drawn" );

	}

	os::folder_remove_tree ( one.root );

}

void tests::stills_glass_loses_no_light ( check& report ) {

	stills_case one;
	image::picture made;
	stock::writer said;
	const char* words = "lathe material 1\ncolor 1 1 1 1\nrough 0\nglass 1\nbend 1.5\n";

	if ( report.expect ( os::folder_temp_make ( "lathe-stills", one.root ) == os::file_error::NONE && os::file_replace ( stock::path_join ( one.root, "glass.material" ), words, stock::length ( words ) ) == os::file_error::NONE, "a glass is written" ) ) {

		stills_look ( one.view, { 0.0f, 0.0f, 3.0f }, { } );
		stills_even_sky ( one.view );
		stills_add ( one.view, graphics::solid::SPHERE, { }, { 2.0f, 2.0f, 2.0f }, { 1.0f, 1.0f, 1.0f } ).material = stock::name ( "glass.material" );

		if ( stills_trace ( report, one, 128, 16, made ) ) {

			float seen = stills_middle ( made, 32, 32, 10 ).x;

			said.add ( "a clear ball in an even white sky cannot be told from it: " ).fixed ( static_cast < double > ( seen ), 4 );
			report.expect ( stock::abs ( seen - 1.0f ) < 0.02f, said.get ( ) );

		}

		one.view.light.sky_top [ 0 ] = 0.0f;
		one.view.light.sky_horizon [ 0 ] = 0.0f;

		if ( stills_trace ( report, one, 128, 16, made ) ) {

			float above = stills_middle ( made, 32, 18, 2 ).x;
			float below = stills_middle ( made, 32, 46, 2 ).x;

			said.clear ( );
			said.add ( "and shows what is behind it upside down: " ).fixed ( static_cast < double > ( above ), 3 ).add ( " of the ground's red above and " ).fixed ( static_cast < double > ( below ), 3 ).add ( " below" );
			report.expect ( above > 0.3f && below < 0.1f, said.get ( ) );

		}

	}

	os::folder_remove_tree ( one.root );

}

void tests::stills_see_through_things ( check& report ) {

	stills_case one;
	image::picture made;
	stock::writer said;

	stills_look ( one.view, { 0.0f, 0.0f, 3.0f }, { } );
	one.view.clear [ 0 ] = 1.0f;

	graphics::mesh_item& pane = stills_add ( one.view, graphics::solid::CARD, { }, { 2.0f, 2.0f, 2.0f }, { 0.0f, 0.0f, 0.0f } );

	pane.color [ 3 ] = 0.25f;
	pane.blend = MESH_BLEND_ALPHA;
	pane.glow [ 1 ] = 1.0f;

	if ( !stills_trace ( report, one, 1024, 0, made ) )
		return;

	stock::vector3 seen = stills_middle ( made, 32, 32, 4 );

	said.add ( "a pane a quarter there shows a quarter of its glow and three of what is behind it: " ).fixed ( static_cast < double > ( seen.y ), 3 ).add ( " and " ).fixed ( static_cast < double > ( seen.x ), 3 );
	report.expect ( stock::abs ( seen.y - 0.25f ) < 0.01f && stock::abs ( seen.x - 0.75f ) < 0.01f, said.get ( ) );

	const char* words = "lathe material 1\ncolor 0 0 0 1\nglow 0 1 0 1\npicture \"holes.tga\"\ncutout 0.5\n";
	const uint8_t whole [ 4 ] = { 255, 255, 255, 255 };
	const uint8_t gone [ 4 ] = { 255, 255, 255, 0 };

	if ( report.expect ( os::folder_temp_make ( "lathe-stills", one.root ) == os::file_error::NONE && stills_picture ( one, "holes.tga", whole, gone ) && os::file_replace ( stock::path_join ( one.root, "holes.material" ), words, stock::length ( words ) ) == os::file_error::NONE, "a material with holes is written" ) ) {

		pane.color [ 3 ] = 1.0f;
		pane.blend = MESH_BLEND_OPAQUE;
		pane.material = stock::name ( "holes.material" );

		if ( stills_trace ( report, one, 16, 0, made ) ) {

			stock::vector3 kept = stills_middle ( made, 28, 28, 2 );
			stock::vector3 cut = stills_middle ( made, 36, 28, 2 );

			said.clear ( );
			said.add ( "a square the cut keeps glows and shows nothing behind it, " ).fixed ( static_cast < double > ( kept.y ), 3 ).letter ( ' ' ).fixed ( static_cast < double > ( kept.x ), 3 ).add ( ", and the next is a hole, " ).fixed ( static_cast < double > ( cut.y ), 3 ).letter ( ' ' ).fixed ( static_cast < double > ( cut.x ), 3 );
			report.expect ( kept.y > 0.99f && kept.x < 0.01f && cut.y < 0.01f && cut.x > 0.99f, said.get ( ) );

		}

	}

	os::folder_remove_tree ( one.root );

}
void tests::stills_area_lights_add_up ( check& report ) {

	const int32_t forms [ ] = { MESH_LAMP_FLAT, MESH_LAMP_DISC, MESH_LAMP_TUBE, MESH_LAMP_BALL };

	for ( int32_t form : forms ) {

		panels_case one;
		stills_case lit;
		graphics::scene_view& view = lit.view;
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

		if ( !stills_trace ( report, lit, 1024, 0, made ) )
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

	stills_case one;
	graphics::scene_view& view = one.view;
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

	if ( !stills_trace ( report, one, 64, 0, without ) || !stills_trace ( report, one, 1024, 1, with ) )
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

	stills_case one;
	graphics::scene_view& view = one.view;
	image::picture first;
	image::picture second;

	stills_look ( view, { 0.0f, 1.0f, 3.0f }, { } );
	stills_add ( view, graphics::solid::TORUS, { }, { 2.0f, 2.0f, 2.0f }, { 0.5f, 0.6f, 0.7f } );
	view.light.ambient [ 0 ] = 1.0f;

	if ( stills_trace ( report, one, 8, 4, first ) && stills_trace ( report, one, 8, 4, second ) )
		report.expect ( first.same ( second ), "the same still comes out the same however the work was shared out" );

}

bool tests::stills_gather ( const stills_case& one, int32_t samples, int32_t enough, graphics::still_gathering& made, image::picture& out ) {

	const graphics::scene_view& view = one.view;
	int64_t until = os::clock_now ( ) + STILLS_TEST_PATIENCE;
	int32_t seen = 0;

	made.how.width = STILLS_TEST_SIZE;
	made.how.height = STILLS_TEST_SIZE;
	made.how.samples = samples;
	made.how.bounces = 4;
	graphics::scenes_begin ( made.scene, view.light, view.view_projection );

	for ( const graphics::mesh_item& item : view.items )
		graphics::scenes_item ( made.scene, item );

	if ( !graphics::scenes_end ( made.scene ) || !graphics::gathering_start ( made ) )
		return false;

	while ( seen < enough && made.done.load ( ) == 0 && os::clock_now ( ) < until ) {

		graphics::gathering_read ( made, seen, out );
		os::thread_yield ( );

	}

	graphics::gathering_read ( made, seen, out );

	return seen >= enough;

}

void tests::stills_gather_in_rounds ( check& report ) {

	stills_case one;
	graphics::scene_view& view = one.view;
	graphics::still_gathering first;
	graphics::still_gathering second;
	image::picture whole;
	image::picture shown;
	image::picture again;
	image::picture clean;
	double apart = 0.0;
	double grain = 0.0;
	double drift = 0.0;
	double bright = 0.0;
	int32_t gathered = 0;
	int32_t rounds = 0;

	stills_look ( view, { 0.0f, 1.0f, 3.0f }, { } );
	stills_add ( view, graphics::solid::TORUS, { }, { 2.0f, 2.0f, 2.0f }, { 0.5f, 0.6f, 0.7f } );
	view.light.ambient [ 0 ] = 1.0f;

	for ( ; gathered < 100; rounds++ )
		gathered += graphics::gathering_round ( gathered, 100 );

	report.expect ( gathered == 100 && graphics::gathering_round ( 0, 100 ) == 1 && rounds > 12, "a still shows its first sample at once and ends with exactly as many as asked for" );

	if ( !stills_trace ( report, one, 128, 4, whole ) || !stills_trace ( report, one, 2048, 4, clean ) || !report.expect ( stills_gather ( one, 128, 128, first, shown ) && stills_gather ( one, 128, 128, second, again ), "a still gathers all its samples by itself" ) )
		return;

	for ( int32_t i = 0; i < STILLS_TEST_SIZE * STILLS_TEST_SIZE; i++ ) {

		float right [ 4 ];
		float a [ 4 ];
		float b [ 4 ];

		clean.read ( i % STILLS_TEST_SIZE, i / STILLS_TEST_SIZE, right );
		whole.read ( i % STILLS_TEST_SIZE, i / STILLS_TEST_SIZE, a );
		shown.read ( i % STILLS_TEST_SIZE, i / STILLS_TEST_SIZE, b );
		grain += stock::abs ( a [ 0 ] - right [ 0 ] );
		apart += stock::abs ( b [ 0 ] - right [ 0 ] );
		drift += b [ 0 ] - right [ 0 ];
		bright += right [ 0 ];

	}

	report.expect ( bright > 0.0 && stock::abs ( drift ) < bright * 0.005, stock::writer ( ).add ( "the rounds add up to a picture " ).fixed ( drift / bright * 100.0, 2 ).add ( " percent brighter than one with 2048 samples" ).get ( ) );
	report.expect ( apart < grain * 1.1, stock::writer ( ).add ( "with " ).fixed ( apart / bright * 100.0, 2 ).add ( " percent of grain, where 128 samples in one go leave " ).fixed ( grain / bright * 100.0, 2 ).get ( ) );
	report.expect ( shown.same ( again ), "and comes out the same each time" );

}

void tests::stills_gathering_stops_when_told ( check& report ) {

	stills_case one;
	graphics::still_gathering made;
	image::picture shown;

	stills_look ( one.view, { 0.0f, 1.0f, 3.0f }, { } );
	stills_add ( one.view, graphics::solid::TORUS, { }, { 2.0f, 2.0f, 2.0f }, { 0.5f, 0.6f, 0.7f } );
	one.view.light.ambient [ 0 ] = 1.0f;

	if ( !report.expect ( stills_gather ( one, STILLS_SAMPLES_MOST * 64, 1, made, shown ), "a long still shows what it has early" ) )
		return;

	graphics::gathering_stop ( made );
	report.expect ( made.gathered < STILLS_SAMPLES_MOST * 64 && !made.thread.started ( ) && !made.crew.running ( ), "and stops when told, with nothing left running" );

}

void tests::stills_tests ( suite& into ) {

	into.add ( "stills_rays_find_the_nearest_triangle", stills_rays_find_the_nearest_triangle );
	into.add ( "stills_mirrors_lose_no_light", stills_mirrors_lose_no_light );
	into.add ( "stills_match_the_drawn_picture", stills_match_the_drawn_picture );
	into.add ( "stills_materials_match_the_drawn_picture", stills_materials_match_the_drawn_picture );
	into.add ( "stills_models_match_the_drawn_picture", stills_models_match_the_drawn_picture );
	into.add ( "stills_glass_loses_no_light", stills_glass_loses_no_light );
	into.add ( "stills_see_through_things", stills_see_through_things );
	into.add ( "stills_area_lights_add_up", stills_area_lights_add_up );
	into.add ( "stills_throw_light_between_surfaces", stills_throw_light_between_surfaces );
	into.add ( "stills_repeat_exactly", stills_repeat_exactly );
	into.add ( "stills_gather_in_rounds", stills_gather_in_rounds );
	into.add ( "stills_gathering_stops_when_told", stills_gathering_stops_when_told );

}