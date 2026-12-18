#include "tests/meshes_tests/meshes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "gpu/frames/frames.h"
#include "graphics/solids/solids.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::meshes_solids_are_closed_and_unit_sized ( check& report ) {

	graphics::solid_set made;

	graphics::solids_build ( made );

	bool contiguous = made.ranges [ 0 ].first_index == 0;
	bool inside = true;
	bool unit = true;
	bool whole = made.indices.count ( ) % 3 == 0;

	for ( int32_t i = 1; i < SOLIDS_COUNT; i++ )
		contiguous = contiguous && made.ranges [ i ].first_index == made.ranges [ i - 1 ].first_index + made.ranges [ i - 1 ].index_count && made.ranges [ i ].index_count > 0;

	for ( const graphics::solid_point& one : made.points ) {

		float length = stock::sqrt ( one.normal [ 0 ] * one.normal [ 0 ] + one.normal [ 1 ] * one.normal [ 1 ] + one.normal [ 2 ] * one.normal [ 2 ] );

		unit = unit && stock::abs ( length - 1.0f ) < 0.001f;

		for ( int32_t a = 0; a < 3; a++ )
			inside = inside && stock::abs ( one.position [ a ] ) <= 0.5001f;

	}

	for ( uint32_t index : made.indices )
		whole = whole && index < static_cast < uint32_t > ( made.points.count ( ) );

	report.expect ( made.ranges [ 0 ].index_count == 36 && made.ranges [ 2 ].index_count == 6, "a cube is six faces of two triangles and a plane is one face" );
	report.expect ( made.ranges [ 1 ].index_count == SOLIDS_RINGS * SOLIDS_SEGMENTS * 6, "a sphere has two triangles for every ring and segment" );
	report.expect ( contiguous && whole, "the solids lie one after another and every index names a point" );
	report.expect ( inside && unit, "every solid fits a unit cube about the origin with normals of length one" );

	graphics::solid found = graphics::solid::CUBE;

	report.expect ( graphics::solids_find ( "cylinder", found ) && found == graphics::solid::CYLINDER && !graphics::solids_find ( "teapot", found ), "solids are found by name" );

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

void tests::meshes_tests ( suite& into ) {

	into.add ( "meshes_solids_are_closed_and_unit_sized", meshes_solids_are_closed_and_unit_sized );
	into.add ( "meshes_draw_lit_solids_with_depth", meshes_draw_lit_solids_with_depth );

}