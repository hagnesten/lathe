#include "tests/panels_tests/panels_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "image/tga/tga.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "gpu/formats/formats.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/panels/panels.h"
#include "graphics/reflections/reflections.h"
#include "graphics/shadows/shadows.h"
#include "play/drawing/drawing.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

float tests::panels_mirror ( stock::vector3 seen, stock::vector3 light, float spread ) {

	if ( light.z <= 0.0f )
		return 0.0f;

	float square = spread * spread;
	float up = stock::normalize ( seen + light ).z;
	float bottom = up * up * ( square - 1.0f ) + 1.0f;
	float open = 0.5f / ( light.z * stock::sqrt ( seen.z * seen.z * ( 1.0f - square ) + square ) + seen.z * stock::sqrt ( light.z * light.z * ( 1.0f - square ) + square ) );

	return square / ( stock::pi_float * bottom * bottom ) * open * light.z;

}

float tests::panels_stretched ( const panels_lobe& lobe, stock::vector3 light ) {

	const float* inverse = lobe.inverse;
	stock::vector3 turned = { inverse [ 0 ] * light.x + inverse [ 1 ] * light.z, light.y, inverse [ 2 ] * light.x + inverse [ 3 ] * light.z };
	float square = stock::dot ( turned, turned );
	float area = stock::abs ( inverse [ 0 ] * inverse [ 3 ] - inverse [ 1 ] * inverse [ 2 ] );

	return stock::max ( turned.z, 0.0f ) * area / ( stock::pi_float * square * square );

}

void tests::panels_target_make ( float facing, float rough, panels_target& out ) {

	float up = stock::max ( facing, 0.01f );
	float total = 0.0f;

	out.spread = stock::max ( rough * rough, REFLECTIONS_LEAST_SPREAD );
	out.seen = { stock::sqrt ( 1.0f - up * up ), 0.0f, up };
	out.middle = { };
	out.count = 0;

	for ( int32_t i = 0; i < PANELS_TEST_SAMPLES * 2; i++ ) {

		stock::vector2 at = graphics::reflections_spread_point ( i / 2, PANELS_TEST_SAMPLES );
		stock::vector3 half = graphics::reflections_half ( at, rough );
		stock::vector3 light = half * ( 2.0f * stock::dot ( out.seen, half ) ) - out.seen;

		if ( i % 2 )
			light = { stock::sqrt ( at.x ) * stock::cos ( at.y * 2.0f * stock::pi_float ), stock::sqrt ( at.x ) * stock::sin ( at.y * 2.0f * stock::pi_float ), stock::sqrt ( 1.0f - at.x ) };

		half = stock::normalize ( light + out.seen );

		if ( light.z <= 0.0f || stock::dot ( out.seen, half ) <= 0.0f )
			continue;

		float bottom = half.z * half.z * ( out.spread * out.spread - 1.0f ) + 1.0f;
		float chance = out.spread * out.spread / ( stock::pi_float * bottom * bottom ) * half.z / ( 4.0f * stock::dot ( out.seen, half ) ) + light.z / stock::pi_float;
		panels_ray& ray = out.rays [ out.count++ ];

		ray.light = light;
		ray.given = panels_mirror ( out.seen, light, out.spread );
		ray.share = 1.0f / ( chance * static_cast < float > ( PANELS_TEST_SAMPLES ) );
		out.middle = out.middle + light * ( ray.given * ray.share );
		total += ray.given * ray.share;

	}

	for ( int32_t i = 0; i < out.count; i++ )
		out.rays [ i ].given /= total;

	out.middle.y = 0.0f;
	out.middle = out.spread < PANELS_TEST_THIN ? stock::vector3 { -out.seen.x, 0.0f, out.seen.z } : stock::normalize ( out.middle );

}

float tests::panels_apart ( const panels_target& target, const panels_lobe& lobe ) {

	float sum = 0.0f;

	for ( int32_t i = 0; i < target.count; i++ ) {

		const panels_ray& ray = target.rays [ i ];
		float off = stock::sqrt ( ray.given ) - stock::sqrt ( panels_stretched ( lobe, ray.light ) );

		sum += off * off * ray.share;

	}

	return sum;

}

tests::panels_lobe tests::panels_fit ( const panels_target& target ) {

	float wide = target.spread * 2.0f;
	bool even = target.seen.z > 0.9999f;
	int32_t free = even ? 1 : 4;
	panels_lobe corners [ 5 ];
	float apart [ 5 ] = { };

	corners [ 0 ] = { { target.middle.z * target.seen.z, -target.middle.x * target.seen.z, target.middle.x * wide * target.seen.z, target.middle.z * wide * target.seen.z } };

	if ( target.spread < PANELS_TEST_THIN )
		return corners [ 0 ];

	for ( int32_t i = 0; i <= free; i++ ) {

		corners [ i ] = corners [ 0 ];

		if ( i > 0 )
			corners [ i ].inverse [ free - i + ( even ? 3 : 0 ) ] += 0.05f;

		apart [ i ] = panels_apart ( target, corners [ i ] );

	}

	for ( int32_t step = 0; step < PANELS_TEST_STEPS; step++ ) {

		for ( int32_t i = 1; i <= free; i++ )
			for ( int32_t k = i; k > 0 && apart [ k ] < apart [ k - 1 ]; k-- ) {

				stock::swap ( apart [ k ], apart [ k - 1 ] );
				stock::swap ( corners [ k ], corners [ k - 1 ] );

			}

		const float tries [ 4 ] = { 1.0f, 2.0f, 0.5f, -0.5f };
		panels_lobe best = corners [ free ];
		float least = apart [ free ];

		for ( float reach : tries ) {

			panels_lobe at;

			for ( int32_t c = 0; c < 4; c++ ) {

				float middle = 0.0f;

				for ( int32_t i = 0; i < free; i++ )
					middle += corners [ i ].inverse [ c ] / static_cast < float > ( free );

				at.inverse [ c ] = middle + ( middle - corners [ free ].inverse [ c ] ) * reach;

			}

			float off = panels_apart ( target, at );

			if ( off < least ) {

				best = at;
				least = off;

			}

		}

		if ( least < apart [ free ] ) {

			corners [ free ] = best;
			apart [ free ] = least;

			continue;

		}

		for ( int32_t i = 1; i <= free; i++ ) {

			for ( int32_t c = 0; c < 4; c++ )
				corners [ i ].inverse [ c ] = ( corners [ i ].inverse [ c ] + corners [ 0 ].inverse [ c ] ) * 0.5f;

			apart [ i ] = panels_apart ( target, corners [ i ] );

		}

	}

	return corners [ 0 ];

}
bool tests::panels_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const panels_case& one = *static_cast < const panels_case* > ( given );
	graphics::scene_view view;
	graphics::mesh_item floor;
	graphics::mesh_lamp& lamp = view.light.lamps.push ( graphics::mesh_lamp ( ) );
	stock::matrix4 both = stock::perspective ( stock::pi_float / 3.0f, 1.0f, 0.1f, 100.0f ) * stock::look_at ( { 0.0f, 1.2f, 2.5f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 place = stock::scaling ( { 40.0f, 1.0f, 40.0f } );

	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 1 ] = 1.2f;
	view.eye [ 2 ] = 2.5f;
	view.post.smoothing = 0.0f;
	lamp.kind = MESH_LAMP_PANEL;
	lamp.position [ 1 ] = one.height;
	lamp.position [ 2 ] = -1.2f;
	lamp.range = 1000.0f;
	lamp.toward [ 2 ] = one.away ? -1.0f : 1.0f;
	lamp.half_wide = 0.6f;
	lamp.half_high = one.form == MESH_LAMP_TUBE ? PANELS_TEST_TUBE : 0.5f;
	lamp.form = one.form;

	if ( one.form == MESH_LAMP_BALL )
		lamp.half_wide = PANELS_TEST_BALL;

	if ( !one.root.empty ( ) ) {

		paint.content_root = one.root;
		lamp.shade = stock::name ( "screen.tga" );
		lamp.across [ 0 ] = -1.0f;

	}

	for ( int32_t c = 0; c < 3; c++ ) {

		view.clear [ c ] = 0.0f;
		view.light.sun_color [ c ] = 0.0f;
		view.light.ambient [ c ] = 0.0f;
		lamp.color [ c ] = one.light;

	}

	floor.shape = graphics::solid::PLANE;
	floor.metal = one.metal;
	floor.rough = one.rough;
	stock::bytes_copy ( floor.model, &place, 64 );
	view.items.push ( floor );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, PANELS_TEST_SIZE, PANELS_TEST_SIZE );

}

bool tests::panels_draw ( check& report, gpu::device on, panels_case& one, stock::list < uint8_t >& pixels ) {

	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, PANELS_TEST_SIZE, PANELS_TEST_SIZE, nullptr, panels_fill, &one, pixels, why );

	return report.expect ( drawn && pixels.count ( ) == PANELS_TEST_SIZE * PANELS_TEST_SIZE * 4, why.empty ( ) ? "a floor under a panel is drawn" : why.get ( ) );

}

stock::vector3 tests::panels_floor ( int32_t x, int32_t y ) {

	const float slope = 0.57735027f;
	stock::vector3 front = stock::normalize ( stock::vector3 { 0.0f, -1.2f, -2.5f } );
	stock::vector3 up = stock::cross ( { 1.0f, 0.0f, 0.0f }, front );
	float across = ( ( static_cast < float > ( x ) + 0.5f ) * 2.0f / PANELS_TEST_SIZE - 1.0f ) * slope;
	float rise = ( 1.0f - ( static_cast < float > ( y ) + 0.5f ) * 2.0f / PANELS_TEST_SIZE ) * slope;
	stock::vector3 ray = front + up * rise + stock::vector3 { across, 0.0f, 0.0f };

	return stock::vector3 { 0.0f, 1.2f, 2.5f } + ray * ( 1.2f / -ray.y );

}

float tests::panels_summed ( const panels_case& one, stock::vector3 at, int32_t channel ) {

	stock::vector3 toward = stock::normalize ( stock::vector3 { 0.0f, 1.2f, 2.5f } - at );
	stock::vector3 seen = { toward.x, toward.z, toward.y };
	stock::vector2 strength = graphics::reflections_strength ( seen.z, one.rough );
	float spread = stock::max ( one.rough * one.rough, REFLECTIONS_LEAST_SPREAD );
	float f0 = 0.04f + 0.96f * one.metal;
	float again = 1.0f + f0 * ( 1.0f / ( strength.x + strength.y ) - 1.0f );
	float matte = ( 1.0f - one.metal ) * ( 1.0f - ( f0 * strength.x + strength.y ) * again );
	float area = 1.2f / static_cast < float > ( PANELS_TEST_POINTS * PANELS_TEST_POINTS );
	float sum = 0.0f;

	for ( int32_t i = 0; i < PANELS_TEST_POINTS * PANELS_TEST_POINTS; i++ ) {

		float x = ( ( static_cast < float > ( i % PANELS_TEST_POINTS ) + 0.5f ) / PANELS_TEST_POINTS - 0.5f ) * 1.2f;
		float y = ( static_cast < float > ( i / PANELS_TEST_POINTS ) + 0.5f ) / PANELS_TEST_POINTS - 0.5f + one.height;
		float turn = ( y - one.height ) * 2.0f * stock::pi_float;
		stock::vector3 faces = { 0.0f, 0.0f, 1.0f };
		stock::vector3 from = { x, y, -1.2f };
		float share = area;

		if ( one.form == MESH_LAMP_TUBE ) {

			faces = { 0.0f, stock::sin ( turn ), stock::cos ( turn ) };
			from = stock::vector3 { x, one.height, -1.2f } + faces * PANELS_TEST_TUBE;
			share = area * 2.0f * stock::pi_float * PANELS_TEST_TUBE;

		} else if ( one.form == MESH_LAMP_BALL ) {

			float level = x / 0.6f;
			float round = stock::sqrt ( 1.0f - level * level );

			faces = { level, stock::sin ( turn ) * round, stock::cos ( turn ) * round };
			from = stock::vector3 { 0.0f, one.height, -1.2f } + faces * PANELS_TEST_BALL;
			share = 4.0f * stock::pi_float * PANELS_TEST_BALL * PANELS_TEST_BALL / static_cast < float > ( PANELS_TEST_POINTS * PANELS_TEST_POINTS );

		} else if ( one.form == MESH_LAMP_DISC && x * x / 0.36f + ( y - one.height ) * ( y - one.height ) / 0.25f > 1.0f ) {

			continue;

		}

		stock::vector3 way = from - at;
		float far = stock::dot ( way, way );
		stock::vector3 light = stock::vector3 { way.x, way.z, way.y } / stock::sqrt ( far );

		bool shown = one.root.empty ( ) || ( channel == 0 ? x < 0.0f : channel == 1 ? x > 0.0f : y > one.height );

		float leaves = -stock::dot ( way, faces ) / stock::sqrt ( far );

		if ( !shown || light.z <= 0.0f || leaves <= 0.0f )
			continue;

		float edge = 1.0f - stock::dot ( stock::normalize ( light + seen ), seen );
		float fresnel = f0 + ( 1.0f - f0 ) * edge * edge * edge * edge * edge;

		sum += ( matte * light.z / stock::pi_float + fresnel * again * panels_mirror ( seen, light, spread ) ) * leaves / far * share;

	}

	return sum * one.light;

}

void tests::panels_table_fits_the_reflection ( check& report ) {

	const int32_t cells [ 7 ] [ 2 ] = { { 0, 9 }, { 1, 16 }, { 4, 3 }, { 6, 12 }, { 9, 7 }, { 13, 15 }, { 16, 0 } };
	float worst = 0.0f;

	for ( const int32_t* cell : cells ) {

		float at = static_cast < float > ( cell [ 1 ] ) / static_cast < float > ( PANELS_SIDE - 1 );
		panels_target target;
		panels_target_make ( 1.0f - at * at, static_cast < float > ( cell [ 0 ] ) / static_cast < float > ( PANELS_SIDE - 1 ), target );

		panels_lobe lobe = panels_fit ( target );

		for ( int32_t i = 0; i < 4; i++ )
			worst = stock::max ( worst, stock::abs ( lobe.inverse [ i ] - graphics::panels_lobes [ cell [ 0 ] * PANELS_SIDE + cell [ 1 ] ] [ i ] ) );

	}

	stock::writer said;

	said.add ( "fitting the reflection again gives the numbers in the table, within " ).fixed ( static_cast < double > ( worst ), 5 );
	report.expect ( worst < 0.002f, said.get ( ) );

}

void tests::panels_off ( const panels_case& one, const stock::list < uint8_t >& pixels, int32_t channel, float* out ) {

	int32_t counted = 0;

	for ( int32_t i = 0; i < 6; i++ )
		out [ i ] = 0.0f;

	for ( int32_t y = 20; y < PANELS_TEST_SIZE; y += 6 ) {

		for ( int32_t x = 5; x < PANELS_TEST_SIZE; x += 9 ) {

			stock::vector3 at = panels_floor ( x, y );

			if ( at.z < -1.1f )
				continue;

			float wanted = panels_summed ( one, at, channel );
			float got = gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( y * PANELS_TEST_SIZE + x ) * 4 + channel ] ) / 255.0f );
			float off = stock::abs ( got - stock::min ( wanted, 1.0f ) );

			out [ 0 ] += off;

			if ( off > out [ 1 ] ) {

				out [ 1 ] = off;
				out [ 3 ] = got;
				out [ 4 ] = at.x;
				out [ 5 ] = at.z;

			}

			out [ 2 ] = stock::max ( out [ 2 ], wanted );
			counted++;

		}

	}

	out [ 0 ] /= static_cast < float > ( stock::max ( counted, 1 ) );

}

void tests::panels_shine_as_the_sum_of_their_points ( check& report ) {

	const char* forms [ 4 ] = { "rectangle", "disc", "tube", "ball" };
	const panels_case cases [ 12 ] = { { 0.0f, 1.0f, 0.8f, 4.0f }, { 0.0f, 0.4f, 0.8f, 4.0f }, { 0.0f, 0.6f, 0.2f, 2.0f }, { 1.0f, 0.3f, 0.8f, 0.8f }, { 1.0f, 0.5f, 0.2f, 0.8f }, { 1.0f, 0.8f, 0.8f, 1.5f }, { 0.0f, 0.6f, 0.8f, 4.0f, MESH_LAMP_DISC }, { 1.0f, 0.4f, 0.8f, 0.8f, MESH_LAMP_DISC }, { 0.0f, 0.6f, 0.6f, 12.0f, MESH_LAMP_TUBE }, { 1.0f, 0.5f, 0.6f, 3.6f, MESH_LAMP_TUBE }, { 0.0f, 0.6f, 0.6f, 8.0f, MESH_LAMP_BALL }, { 1.0f, 0.4f, 0.6f, 0.8f, MESH_LAMP_BALL } };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	for ( const panels_case& each : cases ) {

		panels_case one = each;
		stock::list < uint8_t > pixels;
		float off [ 6 ];

		if ( !panels_draw ( report, on, one, pixels ) )
			break;

		panels_off ( one, pixels, 0, off );

		stock::writer said;

		said.add ( forms [ one.form ] ).add ( ", metal " ).fixed ( one.metal, 0 ).add ( ", rough " ).fixed ( one.rough, 1 ).add ( one.height < 0.5f ? ", partly under the floor" : "" ).add ( ": places up to " ).fixed ( off [ 2 ], 2 ).add ( " bright are off by " ).fixed ( off [ 0 ], 4 ).add ( " and at worst " ).fixed ( off [ 1 ], 4 ).add ( ", where " ).fixed ( off [ 3 ], 3 ).add ( " shows at " ).fixed ( off [ 4 ], 2 ).letter ( ' ' ).fixed ( off [ 5 ], 2 );
		report.expect ( off [ 2 ] > 0.3f && off [ 0 ] < 0.01f && off [ 1 ] < 0.05f, said.get ( ) );

	}

	gpu::device_close ( on );

}

bool tests::panels_picture ( check& report, panels_case& one ) {

	image::picture made;
	stock::list < uint8_t > file;

	made.create ( 64, 64, image::layout::RGBA8 );

	for ( int32_t y = 0; y < 64; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			const uint8_t color [ 4 ] = { static_cast < uint8_t > ( x < 32 ? 255 : 0 ), static_cast < uint8_t > ( x < 32 ? 0 : 255 ), static_cast < uint8_t > ( y < 32 ? 255 : 0 ), 255 };

			stock::bytes_copy ( made.row ( y ) + x * 4, color, 4 );

		}

	}

	return report.expect ( os::folder_temp_make ( "lathe-panels", one.root ) == os::file_error::NONE && image::tga_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, "screen.tga" ), file.data ( ), file.count ( ) ) == os::file_error::NONE, "a picture is written that is red on the left, green on the right and blue in its upper half" );

}

void tests::panels_show_pictures ( check& report ) {

	const panels_case cases [ 4 ] = { { 0.0f, 1.0f, 0.8f, 4.0f }, { 1.0f, 0.3f, 0.8f, 0.8f }, { 1.0f, 0.6f, 0.55f, 1.0f }, { 0.0f, 0.4f, 0.2f, 2.0f } };
	const char* names [ 3 ] = { "red", "green", "blue" };
	panels_case drawn;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !panels_picture ( report, drawn ) )
		return;

	for ( const panels_case& each : cases ) {

		stock::text root = drawn.root;
		stock::list < uint8_t > pixels;

		drawn = each;
		drawn.root = root;

		if ( !panels_draw ( report, on, drawn, pixels ) )
			break;

		for ( int32_t c = 0; c < 3; c++ ) {

			float off [ 6 ];

			panels_off ( drawn, pixels, c, off );

			stock::writer said;

			said.add ( names [ c ] ).add ( " of a picture on a panel, metal " ).fixed ( drawn.metal, 0 ).add ( ", rough " ).fixed ( drawn.rough, 1 ).add ( ": places up to " ).fixed ( off [ 2 ], 2 ).add ( " bright are off by " ).fixed ( off [ 0 ], 4 ).add ( " and at worst " ).fixed ( off [ 1 ], 4 ).add ( ", where " ).fixed ( off [ 3 ], 3 ).add ( " shows at " ).fixed ( off [ 4 ], 2 ).letter ( ' ' ).fixed ( off [ 5 ], 2 );
			report.expect ( off [ 2 ] > 0.15f && off [ 0 ] < 0.02f && off [ 1 ] < 0.1f, said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( drawn.root );

}
void tests::panels_light_only_what_they_face ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	panels_case one;
	stock::list < uint8_t > pixels;
	int32_t near = 0;
	int32_t behind = 0;

	one.light = 4.0f;
	one.away = true;

	if ( panels_draw ( report, on, one, pixels ) ) {

		near = pixels [ ( 40 * PANELS_TEST_SIZE + 32 ) * 4 ];

		for ( int32_t y = 0; y < PANELS_TEST_SIZE; y++ )
			behind = stock::max ( behind, static_cast < int32_t > ( pixels [ ( y * PANELS_TEST_SIZE + 32 ) * 4 ] ) );

	}

	gpu::device_close ( on );
	report.expect ( near == 0 && behind > 40, "a panel turned away leaves the floor before it dark and lights the floor behind it" );

}

void tests::panels_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	panels_case cases [ 2 ] = { { 0.5f, 0.35f, 0.3f, 2.0f }, { 0.5f, 0.5f, 0.6f, 2.0f } };
	stock::list < uint8_t > plain [ 2 ];
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && panels_picture ( report, cases [ 1 ] ) && panels_draw ( report, on, cases [ 0 ], plain [ 0 ] ) && panels_draw ( report, on, cases [ 1 ], plain [ 1 ] );

	gpu::device_close ( on );

	if ( !drawn || !gpu_begin ( "panels_match_on_the_graphics_card", report, session ) ) {

		os::folder_remove_tree ( cases [ 1 ].root );

		return;

	}

	drawn = panels_draw ( report, session.device, cases [ 0 ], pixels [ 0 ] ) && panels_draw ( report, session.device, cases [ 1 ], pixels [ 1 ] );
	gpu_end ( session );
	os::folder_remove_tree ( cases [ 1 ].root );

	for ( int32_t k = 0; drawn && k < 2; k++ ) {

		int32_t worst = 0;
		int32_t lit = 0;

		for ( int32_t i = 0; i < plain [ k ].count ( ); i++ ) {

			worst = stock::max ( worst, stock::abs ( static_cast < int32_t > ( plain [ k ] [ i ] ) - static_cast < int32_t > ( pixels [ k ] [ i ] ) ) );
			lit += i % 4 == 0 && plain [ k ] [ i ] > 20 ? 1 : 0;

		}

		report.expect ( lit > 800 && worst <= 2, stock::writer ( ).add ( k == 0 ? "the graphics card lights the floor the same" : "and under a panel that shows a picture" ).add ( ", at worst " ).number ( worst ).add ( " of 255 apart over " ).number ( lit ).add ( " lit pixels" ).get ( ) );

	}

}
void tests::panels_come_from_area_lights ( check& report ) {

	world::world game;
	lathe::light_3d light;
	graphics::mesh_light out;

	world::world_start ( game );

	world::entity one = world::world_create ( game );
	double at [ 3 ] = { 1.0, 3.0, 0.0 };
	float scale [ 3 ] = { 2.0f, 0.5f, 1.0f };
	float turned [ 4 ] = { -0.7071068f, 0.0f, 0.0f, 0.7071068f };

	light.kind = lathe::LIGHT_3D_AREA;
	light.intensity = 5.0f;
	light.size = { 1.5f, 1.0f };
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.rotation ), turned, 16 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.scale ), scale, 12 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.light_3d ), &light, sizeof ( lathe::light_3d ) );
	play::drawing_light ( game, { 0.0, 0.0, 0.0 }, { }, out );

	const graphics::mesh_lamp& lamp = out.lamps [ 0 ];
	const float at_eye [ 3 ] = { };

	report.expect ( out.lamps.count ( ) == 1 && lamp.kind == MESH_LAMP_PANEL && stock::abs ( lamp.toward [ 1 ] + 1.0f ) < 0.0001f && stock::abs ( lamp.across [ 0 ] - 1.0f ) < 0.0001f, "an area light turned down is a panel facing down" );
	report.expect ( stock::abs ( lamp.half_wide - 1.5f ) < 0.0001f && stock::abs ( lamp.half_high - 0.25f ) < 0.0001f, "as large as its size times its entity's scale" );
	graphics::lamp_shelf shelf;

	graphics::shelves_lay ( shelf, out, at_eye, 500.0f );
	report.expect ( out.lamps [ 0 ].shadow_tiles == 6, "and its shadows look every way" );

}

void tests::panels_tests ( suite& into ) {

	into.add ( "panels_table_fits_the_reflection", panels_table_fits_the_reflection );
	into.add ( "panels_shine_as_the_sum_of_their_points", panels_shine_as_the_sum_of_their_points );
	into.add ( "panels_show_pictures", panels_show_pictures );
	into.add ( "panels_light_only_what_they_face", panels_light_only_what_they_face );
	into.add ( "panels_match_on_the_graphics_card", panels_match_on_the_graphics_card );
	into.add ( "panels_come_from_area_lights", panels_come_from_area_lights );

}