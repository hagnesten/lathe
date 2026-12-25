#include "tests/covering_tests/covering_tests.h"
#include "tests/flats_tests/flats_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/areas/areas.h"
#include "tests/heavens_tests/heavens_tests.h"
#include "tests/lighting_tests/lighting_tests.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/encoding/encoding.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/strings/writer/writer.h"

constinit const tests::covering_row tests::covering_rows [ COVERING_ROWS ] = {

	{ "air_whole_pixel", "airs_match_on_the_graphics_card" },
	{ "air_smaller_pixel", "airs_match_on_the_graphics_card" },
	{ "air_rough_pixel", "airs_match_on_the_graphics_card" },
	{ "behind_vertex", "glass_matches_on_the_graphics_card" },
	{ "behind_pixel", "glass_matches_on_the_graphics_card" },
	{ "crease_vertex", "creases_match_on_the_graphics_card" },
	{ "crease_trace", "creases_match_on_the_graphics_card" },
	{ "crease_trace_lit", "creases_throw_light_the_same_on_the_graphics_card" },
	{ "crease_smooth", "creases_match_on_the_graphics_card" },
	{ "crease_spread", "creases_throw_light_the_same_on_the_graphics_card" },
	{ "decal_pixel", "decals_match_on_the_graphics_card" },
	{ "encoding_vertex", "hdr_encoding_matches_on_the_graphics_card" },
	{ "encoding_pixel", "hdr_encoding_matches_on_the_graphics_card" },
	{ "enlarging_pixel", "scaling_matches_on_the_graphics_card" },
	{ "exposure_meter", "exposure_matches_on_the_graphics_card" },
	{ "exposure_settle", "exposure_matches_on_the_graphics_card" },
	{ "exposure_spread", "exposure_matches_on_the_graphics_card" },
	{ "fan_vertex", "covering_flat_pictures_match_on_the_graphics_card" },
	{ "fan_pixel", "covering_flat_pictures_match_on_the_graphics_card" },
	{ "normal_vertex", "covering_flat_pictures_match_on_the_graphics_card" },
	{ "normal_pixel", "covering_flat_pictures_match_on_the_graphics_card" },
	{ "beam_vertex", "covering_flat_pictures_match_on_the_graphics_card" },
	{ "beam_pixel", "covering_flat_pictures_match_on_the_graphics_card" },
	{ "filter_pixel", "filters_match_on_the_graphics_card" },
	{ "finish_vertex", "finishes_match_on_the_graphics_card" },
	{ "finish_pixel", "finishes_match_on_the_graphics_card" },
	{ "finish_shrink", "finishes_match_on_the_graphics_card" },
	{ "flare_vertex", "flares_match_on_the_graphics_card" },
	{ "flare_pixel", "flares_match_on_the_graphics_card" },
	{ "focusing_halve", "focusing_matches_on_the_graphics_card" },
	{ "focusing_reach", "focusing_matches_on_the_graphics_card" },
	{ "focusing_around", "focusing_matches_on_the_graphics_card" },
	{ "focusing_behind", "focusing_matches_on_the_graphics_card" },
	{ "focusing_before", "focusing_matches_on_the_graphics_card" },
	{ "focusing_mix", "focusing_matches_on_the_graphics_card" },
	{ "fog_vertex", "fogs_match_on_the_graphics_card" },
	{ "fog_pixel", "fogs_match_on_the_graphics_card" },
	{ "glows_gather", "glows_match_on_the_graphics_card" },
	{ "glows_turn", "glows_match_on_the_graphics_card" },
	{ "glows_shape", "glows_match_on_the_graphics_card" },
	{ "glows_join", "glows_match_on_the_graphics_card" },
	{ "glows_lay", "glows_match_on_the_graphics_card" },
	{ "cloud_vertex", "clouds_match_on_the_graphics_card" },
	{ "cloud_march", "clouds_match_on_the_graphics_card" },
	{ "cloud_shade", "clouds_match_on_the_graphics_card" },
	{ "cloud_sky_vertex", "clouds_match_on_the_graphics_card" },
	{ "cloud_sky", "clouds_match_on_the_graphics_card" },
	{ "haze_vertex", "hazes_match_on_the_graphics_card" },
	{ "haze_march", "hazes_match_on_the_graphics_card" },
	{ "haze_lay", "hazes_match_on_the_graphics_card" },
	{ "bend_run", "bending_matches_on_the_graphics_card" },
	{ "met_trace","traced_mirrors_match_on_the_graphics_card" },
	{ "met_marks_vertex", "traced_mirrors_match_on_the_graphics_card" },
	{ "met_marks_pixel", "traced_mirrors_match_on_the_graphics_card" },
	{ "met_vertex", "traced_mirrors_match_on_the_graphics_card" },
	{ "met_pixel", "traced_mirrors_match_on_the_graphics_card" },
	{ "met_sky", "traced_mirrors_match_on_the_graphics_card" },
	{ "settle_vertex", "traced_mirrors_match_on_the_graphics_card" },
	{ "settle_blend", "traced_mirrors_match_on_the_graphics_card" },
	{ "settle_smooth", "traced_mirrors_match_on_the_graphics_card" },
	{ "met_lend", "traced_mirrors_light_matches_on_the_graphics_card" },
	{ "lend_vertex", "traced_mirrors_light_matches_on_the_graphics_card" },
	{ "lend_blend", "traced_mirrors_light_matches_on_the_graphics_card" },
	{ "lend_smooth", "traced_mirrors_light_matches_on_the_graphics_card" },
	{ "mesh_vertex", "materials_match_on_the_graphics_card" },
	{ "mesh_pixel", "materials_match_on_the_graphics_card" },
	{ "palette_pixel", "palettes_match_on_the_graphics_card" },
	{ "sky_vertex", "materials_match_on_the_graphics_card" },
	{ "line_vertex", "covering_slices_match_on_the_graphics_card" },
	{ "line_pixel", "covering_slices_match_on_the_graphics_card" },
	{ "relief_vertex", "covering_slices_match_on_the_graphics_card" },
	{ "relief_card_pixel", "covering_slices_match_on_the_graphics_card" },
	{ "relief_deep_pixel", "covering_slices_match_on_the_graphics_card" },
	{ "relief_shadow_vertex", "covering_slices_match_on_the_graphics_card" },
	{ "relief_shadow_pixel", "covering_slices_match_on_the_graphics_card" },
	{ "shadow_vertex", "covering_slices_match_on_the_graphics_card" },
	{ "shadow_pixel", "covering_slices_match_on_the_graphics_card" },
	{ "standing_vertex", "covering_slices_match_on_the_graphics_card" },
	{ "standing_shadow_vertex", "covering_slices_match_on_the_graphics_card" },
	{ "mixing_vertex", "ordering_matches_on_the_graphics_card" },
	{ "mixing_whole", "ordering_matches_on_the_graphics_card" },
	{ "mixing_samples", "ordering_matches_on_the_graphics_card" },
	{ "night_vertex", "heavens_match_on_the_graphics_card" },
	{ "night_pixel", "heavens_match_on_the_graphics_card" },
	{ "post_vertex", "lens_matches_on_the_graphics_card" },
	{ "post_down", "lens_matches_on_the_graphics_card" },
	{ "post_up", "lens_matches_on_the_graphics_card" },
	{ "post_finish", "lens_matches_on_the_graphics_card" },
	{ "post_over", "lens_matches_on_the_graphics_card" },
	{ "resolving_vertex", "post_samples_match_on_the_graphics_card" },
	{ "resolving_pixel", "post_samples_match_on_the_graphics_card" },
	{ "resolving_first_pixel", "pixeling_matches_on_the_graphics_card" },
	{ "ribbon_vertex", "trailing_matches_on_the_graphics_card" },
	{ "ribbon_pixel", "trailing_matches_on_the_graphics_card" },
	{ "shape_vertex", "shapes_match_vulkan" },
	{ "shape_pixel", "shapes_match_vulkan" },
	{ "sky_pixel", "reflections_match_on_the_graphics_card" },
	{ "skinned_vertex", "skinning_matches_vulkan" },
	{ "skinned_shadow_vertex", "skinning_matches_vulkan" },
	{ "lensing_share", "lensing_matches_on_the_graphics_card" },
	{ "softening_gather", "fogs_soften_the_same_on_the_graphics_card" },
	{ "softening_down", "fogs_soften_the_same_on_the_graphics_card" },
	{ "softening_up", "fogs_soften_the_same_on_the_graphics_card" },
	{ "softening_lay", "fogs_soften_the_same_on_the_graphics_card" },
	{ "spreading_across", "spreading_matches_on_the_graphics_card" },
	{ "spreading_down", "spreading_matches_on_the_graphics_card" },
	{ "sprite_vertex", "sprites_match_vulkan" },
	{ "sprite_pixel", "sprites_match_vulkan" },
	{ "sprite_coverage_pixel", "glyphs_match_vulkan" },
	{ "steadying_mix", "steadying_matches_on_the_graphics_card" },
	{ "streak_vertex", "streaks_match_on_the_graphics_card" },
	{ "streak_pixel", "streaks_match_on_the_graphics_card" },
	{ "streaks_whole", "streaks_match_on_the_graphics_card" },
	{ "streaks_tiles", "streaks_match_on_the_graphics_card" },
	{ "streaks_around", "streaks_match_on_the_graphics_card" },
	{ "streaks_blur", "streaks_match_on_the_graphics_card" },
	{ "surround_whole_pixel", "surrounds_match_on_the_graphics_card" },
	{ "surround_lit_pixel", "surrounds_match_on_the_graphics_card" }

};

int32_t tests::covering_find ( const char* entry ) {

	for ( int32_t i = 0; i < COVERING_ROWS; i++ )
		if ( stock::text ( covering_rows [ i ].entry ) == entry )
			return i;

	return -1;

}

void tests::covering_collect ( gpu::device on, stock::list < stock::text >& out ) {

	const gpu::slots < gpu::shader_record >& made = gpu::device_find ( on )->shaders;

	for ( int32_t i = 0; i < made.records.count ( ); i++ )
		if ( !made.records [ i ].name.empty ( ) && out.find ( made.records [ i ].name ) < 0 )
			out.push ( made.records [ i ].name );

}

bool tests::covering_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	covering_case& one = *static_cast < covering_case* > ( given );

	paint.content_root = one.root;

	if ( one.scene.frames == 0 )
		one.ready = graphics::canvas_ready ( paint, one.wish );
	else
		covering_collect ( paint.on, one.entries );

	return airs_fill ( paint, list, &one.scene );

}

void tests::covering_every_shader_has_a_card_test ( check& report ) {

	materials_case files;
	covering_case one;
	graphics::encoding_drawer encoder;
	suite all;
	stock::list < uint8_t > pixels;
	stock::list < stock::text > names;
	stock::text why;
	stock::writer unlisted;
	stock::writer unknown;
	stock::writer unmade;

	if ( !materials_begin ( report, files ) )
		return;

	gpu::device on = reference_device_open ( report );
	bool written = materials_write ( files, "plain.shade", "float3 filter ( float3 color, filter_place at ) {\n\treturn color;\n}\n" );

	one.root = files.root;
	one.wish.samples.push ( 4 );
	one.wish.filters.push ( stock::text ( "plain.shade" ) );
	one.wish.liquids = one.wish.decals = one.wish.mixed = one.wish.surfaces = one.wish.surrounds = one.wish.traced = one.wish.clouds = one.wish.reliefs = one.wish.trails = one.wish.lights = one.wish.skins = true;
	one.scene = heavens_case ( heavens_date ( 2026, 3, 3, 0.0f, 40.0f ) );
	one.scene.light.air = airs_day ( 0.6f ).light.air;

	bool drawn = written && gpu::device_valid ( on ) && graphics::offscreen_draw ( on, AIRS_SIDE, AIRS_SIDE, nullptr, covering_fill, &one, pixels, why, 2 );

	drawn = drawn && graphics::encoding_begin ( encoder, on, gpu::format::RGB10A2_UNORM );

	if ( drawn )
		covering_collect ( on, one.entries );

	graphics::encoding_end ( encoder );
	gpu::device_close ( on );
	os::folder_remove_tree ( files.root );

	if ( !report.expect ( drawn && one.ready, why.empty ( ) ? "everything the renderer can draw is made ready" : why.get ( ) ) )
		return;

	areas_add ( all );

	for ( const entry& test : all.entries )
		names.push ( stock::text ( test.name ) );

	for ( const stock::text& entry : one.entries )
		if ( covering_find ( entry.get ( ) ) < 0 )
			unlisted.letter ( ' ' ).add ( entry );

	for ( const covering_row& row : covering_rows ) {

		if ( one.entries.find ( stock::text ( row.entry ) ) < 0 )
			unmade.letter ( ' ' ).add ( row.entry );

		if ( names.find ( stock::text ( row.test ) ) < 0 )
			unknown.letter ( ' ' ).add ( row.test );

	}

	report.expect ( unlisted.empty ( ), stock::writer ( ).add ( "every shader of the engine names the test that compares it on the graphics card; without one:" ).add ( unlisted.get ( ) ).get ( ) );
	report.expect ( unmade.empty ( ), stock::writer ( ).add ( "every one of the " ).number ( COVERING_ROWS ).add ( " listed shaders is made; not made:" ).add ( unmade.get ( ) ).get ( ) );
	report.expect ( unknown.empty ( ), stock::writer ( ).add ( "every test named is one that runs; missing:" ).add ( unknown.get ( ) ).get ( ) );

}

bool tests::covering_flat_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const float points [ 6 ] = { 3.0f, 4.0f, 29.0f, 7.0f, 14.0f, 28.0f };
	const float corners [ 6 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f };
	const float tint [ 4 ] = { 1.0f, 0.7f, 0.4f, 0.8f };

	paint.content_root = static_cast < const lighting_stage* > ( given )->root;

	return graphics::canvas_game_mesh ( paint, stock::text ( "halves.tga" ), points, corners, 3, tint, true ) && lighting_stage_fill ( paint, list, given ) && graphics::canvas_game_mesh ( paint, stock::text ( "halves.tga" ), points, corners, 3, tint, false );

}

bool tests::covering_flat_draw ( check& report, gpu::device on, stock::list < uint8_t >* pixels ) {

	const uint8_t left [ 4 ] = { 200, 60, 20, 255 };
	const uint8_t right [ 4 ] = { 90, 160, 220, 255 };
	materials_case files;
	lighting_stage stage;
	lighting_faces sprite;
	lighting_faces fan;
	stock::text why;

	if ( !materials_begin ( report, files ) )
		return false;

	stage.root = files.root;
	stage.lamp.center [ 0 ] = 16.0f;
	stage.lamp.center [ 1 ] = 16.0f;
	stage.lamp.radius = 12.0f;
	stage.lamp.soft = 1.0f;
	lighting_box ( stage, 19.0f, 13.0f, 22.0f, 20.0f );
	fan.shadowed = true;

	bool drawn = materials_picture ( files, "halves.tga", "abba", left, right ) && graphics::offscreen_draw ( on, LIGHTING_TESTS_SIZE, LIGHTING_TESTS_SIZE, nullptr, covering_flat_fill, &stage, pixels [ 0 ], why );

	os::folder_remove_tree ( files.root );

	return report.expect ( drawn, why.empty ( ) ? "a bent sprite in the light is drawn" : why.get ( ) ) && lighting_faces_draw_on ( report, on, sprite, pixels [ 1 ] ) && lighting_faces_draw_on ( report, on, fan, pixels [ 2 ] );

}

void tests::covering_flat_pictures_match_on_the_graphics_card ( check& report ) {

	const char* kinds [ 3 ] = { "a bent sprite in and over a light with a wall in it", "a sprite with normals", "one in a light with shadows" };
	gpu_session session;
	stock::list < uint8_t > plain [ 3 ];
	stock::list < uint8_t > card [ 3 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && covering_flat_draw ( report, on, plain );

	gpu::device_close ( on );

	if ( !drawn || !gpu_begin ( "covering_flat_pictures_match_on_the_graphics_card", report, session ) )
		return;

	drawn = covering_flat_draw ( report, session.device, card );
	gpu_end ( session );

	for ( int32_t i = 0; drawn && i < 3; i++ ) {

		int32_t off = 0;

		for ( int32_t b = 0; b < plain [ i ].count ( ); b++ )
			off += stock::abs ( plain [ i ] [ b ] - card [ i ] [ b ] ) > 2 ? 1 : 0;

		report.expect ( off <= plain [ i ].count ( ) / 200, stock::writer ( ).add ( kinds [ i ] ).add ( " is the same on the graphics card within 2 of 255 in all but " ).number ( off ).add ( " of " ).number ( plain [ i ].count ( ) ).add ( " values" ).get ( ) );

	}

}

bool tests::covering_slices_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	flats_scene& scene = *static_cast < flats_scene* > ( given );
	graphics::mesh_line line;

	line.from [ 0 ] = static_cast < float > ( -2.0 - scene.eye.x );
	line.to [ 0 ] = static_cast < float > ( 2.0 - scene.eye.x );
	line.from [ 1 ] = line.to [ 1 ] = static_cast < float > ( 2.2 - scene.eye.y );
	line.from [ 2 ] = line.to [ 2 ] = static_cast < float > ( -scene.eye.z );
	line.color [ 2 ] = 0.0f;
	scene.kept.view.lines.clear ( );
	scene.kept.view.lines.push ( line );

	return flats_fill ( paint, list, given );

}

void tests::covering_slices_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	flats_scene scene;
	play::drawing_eye eye;
	stock::list < uint8_t > pixels [ 2 ];
	stock::text why;
	int32_t yellow = 0;
	int32_t off = 0;

	if ( !flats_build ( report, scene, 0.3f ) || !report.expect ( play::drawing_find_eye ( scene.game, eye ), "the scene has a camera" ) )
		return;

	scene.eye = eye.place;
	play::drawing_scene_view ( scene.game, eye, 1.0f, scene.kept );

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && graphics::offscreen_draw ( on, FLATS_TEST_SIZE, FLATS_TEST_SIZE, nullptr, covering_slices_fill, &scene, pixels [ 0 ], why );

	gpu::device_close ( on );

	if ( report.expect ( drawn, why.empty ( ) ? "a carved slice, solids that stand still and a line are drawn" : why.get ( ) ) && gpu_begin ( "covering_slices_match_on_the_graphics_card", report, session ) ) {

		drawn = graphics::offscreen_draw ( session.device, FLATS_TEST_SIZE, FLATS_TEST_SIZE, nullptr, covering_slices_fill, &scene, pixels [ 1 ], why );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ ) {

			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;
			yellow += i % 4 == 0 && pixels [ 0 ] [ i ] > 150 && pixels [ 0 ] [ i + 1 ] > 150 && pixels [ 0 ] [ i + 2 ] < 100 ? 1 : 0;

		}

		report.expect ( drawn && yellow > 40, stock::writer ( ).add ( "the line shows, in " ).number ( yellow ).add ( " pixels" ).get ( ) );
		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a carved slice, solids that stand still, their shadows and a line are the same on the graphics card within 2 of 255 in all but " ).number ( off ).add ( " of " ).number ( pixels [ 0 ].count ( ) ).add ( " values" ).get ( ) );

	}

	os::folder_remove_tree ( scene.root );

}

void tests::covering_tests ( suite& into ) {

	into.add ( "covering_every_shader_has_a_card_test", covering_every_shader_has_a_card_test );
	into.add ( "covering_flat_pictures_match_on_the_graphics_card", covering_flat_pictures_match_on_the_graphics_card );
	into.add ( "covering_slices_match_on_the_graphics_card", covering_slices_match_on_the_graphics_card );

}