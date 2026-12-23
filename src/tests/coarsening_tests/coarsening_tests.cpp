#include "tests/coarsening_tests/coarsening_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/details/details.h"
#include "models/loading/loading.h"
#include "models/coarsening/coarsening.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::coarsening_ball ( models::model& made, int32_t across, int32_t down, float radius ) {

	int32_t first = made.vertices.count ( );

	for ( int32_t r = 0; r <= down; r++ ) {

		for ( int32_t c = 0; c <= across; c++ ) {

			models::model_vertex one;
			float turn = static_cast < float > ( c % across ) * 2.0f * stock::pi_float / static_cast < float > ( across );
			float drop = static_cast < float > ( r ) * stock::pi_float / static_cast < float > ( down );
			float out = r == 0 || r == down ? 0.0f : stock::sin ( drop );

			one.normal [ 0 ] = stock::cos ( turn ) * out;
			one.normal [ 1 ] = r == down ? -1.0f : stock::cos ( drop );
			one.normal [ 2 ] = stock::sin ( turn ) * out;
			one.uv [ 0 ] = static_cast < float > ( c ) / static_cast < float > ( across );
			one.uv [ 1 ] = static_cast < float > ( r ) / static_cast < float > ( down );

			for ( int32_t a = 0; a < 3; a++ )
				one.position [ a ] = one.normal [ a ] * radius;

			made.vertices.push ( one );

		}

	}

	for ( int32_t i = 0; i < across * down * 6; i++ ) {

		const int32_t steps [ 6 ] = { 0, across + 2, across + 1, 0, 1, across + 2 };
		int32_t cell = i / 6;
		int32_t row = cell / across;

		if ( ( row == 0 && i % 6 >= 3 ) || ( row == down - 1 && i % 6 < 3 ) )
			continue;

		made.indices.push ( static_cast < uint32_t > ( first + row * ( across + 1 ) + cell % across + steps [ i % 6 ] ) );

	}

	coarsening_finish ( made );

}

void tests::coarsening_sheet ( models::model& made, int32_t side, float left, float wide ) {

	int32_t first = made.vertices.count ( );

	for ( int32_t i = 0; i < ( side + 1 ) * ( side + 1 ); i++ ) {

		models::model_vertex one;

		one.uv [ 0 ] = static_cast < float > ( i % ( side + 1 ) ) / static_cast < float > ( side );
		one.uv [ 1 ] = static_cast < float > ( i / ( side + 1 ) ) / static_cast < float > ( side );
		one.position [ 0 ] = left + one.uv [ 0 ] * wide;
		one.position [ 2 ] = one.uv [ 1 ];
		made.vertices.push ( one );

	}

	for ( int32_t i = 0; i < side * side * 6; i++ ) {

		const int32_t steps [ 6 ] = { 0, side + 1, side + 2, 0, side + 2, 1 };

		made.indices.push ( static_cast < uint32_t > ( first + i / 6 / side * ( side + 1 ) + i / 6 % side + steps [ i % 6 ] ) );

	}

	coarsening_finish ( made );

}

void tests::coarsening_finish ( models::model& made ) {

	models::model_part part;

	if ( !made.parts.empty ( ) )
		part.first_index = made.parts.back ( ).first_index + made.parts.back ( ).index_count;

	part.index_count = made.indices.count ( ) - part.first_index;
	made.parts.push ( part );
	models::model_bounds ( made );

}

float tests::coarsening_far ( const models::model& made, const models::model_part& part, int32_t level, stock::vector3 at ) {

	const models::model_level& shown = part.levels [ level ];
	float nearest = 1000000.0f;

	for ( int32_t i = shown.first_index; i < shown.first_index + shown.index_count; i += 3 ) {

		stock::vector3 corners [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			stock::bytes_copy ( &corners [ k ], made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position, 12 );

		stock::vector3 shares = models::coarsening_nearest ( at, corners [ 0 ], corners [ 1 ], corners [ 2 ] );

		nearest = stock::min ( nearest, stock::length ( corners [ 0 ] * shares.x + corners [ 1 ] * shares.y + corners [ 2 ] * shares.z - at ) );

	}

	return nearest;

}

bool tests::coarsening_whole ( const models::model& made, const models::model_level& level ) {

	for ( int32_t i = level.first_index; i < level.first_index + level.index_count; i++ ) {

		int32_t triangle = i / 3 * 3;
		const float* from = made.vertices [ static_cast < int32_t > ( made.indices [ i ] ) ].position;
		const float* to = made.vertices [ static_cast < int32_t > ( made.indices [ triangle + ( i - triangle + 1 ) % 3 ] ) ].position;
		int32_t sharing = 0;

		for ( int32_t j = level.first_index; j < level.first_index + level.index_count; j++ ) {

			int32_t other = j / 3 * 3;
			const float* start = made.vertices [ static_cast < int32_t > ( made.indices [ j ] ) ].position;
			const float* end = made.vertices [ static_cast < int32_t > ( made.indices [ other + ( j - other + 1 ) % 3 ] ) ].position;

			sharing += start [ 0 ] == to [ 0 ] && start [ 1 ] == to [ 1 ] && start [ 2 ] == to [ 2 ] && end [ 0 ] == from [ 0 ] && end [ 1 ] == from [ 1 ] && end [ 2 ] == from [ 2 ] ? 1 : 0;

		}

		if ( sharing != 1 )
			return false;

	}

	return true;

}

void tests::coarsening_keeps_a_ball_round ( check& report ) {

	models::model made;

	coarsening_ball ( made, 48, 24, 1.0f );
	models::coarsening_levels ( made );

	const models::model_part& part = made.parts [ 0 ];

	if ( !report.expect ( part.level_count >= 3, stock::writer ( ).add ( "a ball of 2208 triangles gets several levels: " ).number ( part.level_count ).get ( ) ) )
		return;

	for ( int32_t l = 0; l < part.level_count; l++ ) {

		float worst = 0.0f;

		for ( const models::model_vertex& one : made.vertices ) {

			stock::vector3 at;

			stock::bytes_copy ( &at, one.position, 12 );
			worst = stock::max ( worst, coarsening_far ( made, part, l, at ) );

		}

		report.expect ( worst <= part.levels [ l ].error * 1.02f + 0.0001f && part.levels [ l ].error < 0.1f, stock::writer ( ).add ( "with " ).number ( part.levels [ l ].index_count / 3 ).add ( " triangles no point is farther off than " ).fixed ( static_cast < double > ( worst ), 4 ).add ( ", " ).fixed ( static_cast < double > ( part.levels [ l ].error ), 4 ).add ( " stated" ).get ( ) );
		report.expect ( coarsening_whole ( made, part.levels [ l ] ), "and the ball stays closed" );

	}

}

void tests::coarsening_flattens_what_is_flat ( check& report ) {

	models::model made;

	coarsening_sheet ( made, 32, 0.0f, 1.0f );
	models::coarsening_levels ( made );

	const models::model_part& part = made.parts [ 0 ];

	if ( !report.expect ( part.level_count > 0, "a flat sheet gets levels" ) )
		return;

	const models::model_level& last = part.levels [ part.level_count - 1 ];
	double area = 0.0;

	for ( int32_t i = last.first_index; i < last.first_index + last.index_count; i += 3 ) {

		stock::vector3 corners [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			stock::bytes_copy ( &corners [ k ], made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ].position, 12 );

		area += static_cast < double > ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ).y ) * 0.5;

	}

	report.expect ( last.index_count <= 40 * 3 && last.error < 0.0001f, stock::writer ( ).add ( "of its 2048 triangles " ).number ( last.index_count / 3 ).add ( " are left at no error" ).get ( ) );
	report.expect ( stock::abs ( area - 1.0 ) < 0.00001, "and they still cover the whole square once" );

}

void tests::coarsening_keeps_the_picture_in_place ( check& report ) {

	models::model made;

	coarsening_ball ( made, 48, 24, 1.0f );
	models::coarsening_levels ( made );

	const models::model_part& part = made.parts [ 0 ];
	bool fine = part.level_count > 0;

	for ( int32_t l = 0; l < part.level_count; l++ ) {

		for ( int32_t i = part.levels [ l ].first_index; i < part.levels [ l ].first_index + part.levels [ l ].index_count; i += 3 ) {

			float low = 1.0f;
			float high = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				const models::model_vertex& one = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ];

				if ( stock::abs ( one.position [ 1 ] ) > 0.99f )
					continue;

				low = stock::min ( low, one.uv [ 0 ] );
				high = stock::max ( high, one.uv [ 0 ] );

			}

			fine = fine && high - low < 0.5f;

		}

	}

	report.expect ( fine, "no triangle reaches over the seam where the picture around the ball starts and ends" );

}

void tests::coarsening_leaves_no_gap_between_parts ( check& report ) {

	models::model made;

	coarsening_sheet ( made, 16, 0.0f, 1.0f );
	coarsening_sheet ( made, 16, 1.0f, 1.0f );
	models::coarsening_levels ( made );

	bool fine = made.parts [ 0 ].level_count > 0 && made.parts [ 1 ].level_count > 0;

	for ( int32_t p = 0; p < 2; p++ ) {

		for ( int32_t l = 0; l < made.parts [ p ].level_count; l++ ) {

			const models::model_level& level = made.parts [ p ].levels [ l ];
			bool met [ 17 ] = { };

			for ( int32_t i = level.first_index; i < level.first_index + level.index_count; i++ ) {

				const float* at = made.vertices [ static_cast < int32_t > ( made.indices [ i ] ) ].position;

				if ( at [ 0 ] == 1.0f )
					met [ static_cast < int32_t > ( at [ 2 ] * 16.0f + 0.5f ) ] = true;

			}

			for ( bool one : met )
				fine = fine && one;

		}

	}

	report.expect ( fine, "all seventeen points where two parts meet stay in every level of both, so any two levels fit together" );

}

void tests::coarsening_keeps_what_bones_and_morphs_need ( check& report ) {

	models::model plain;
	models::model bent;
	models::model bulged;
	models::model_morph bulge;

	coarsening_sheet ( plain, 32, 0.0f, 1.0f );
	coarsening_sheet ( bent, 32, 0.0f, 1.0f );
	coarsening_sheet ( bulged, 32, 0.0f, 1.0f );
	bulge.count = bulged.vertices.count ( );

	for ( const models::model_vertex& one : bent.vertices ) {

		models::model_bind bind;
		float share = stock::clamp ( ( one.position [ 2 ] - 0.4f ) * 5.0f, 0.0f, 1.0f );

		bind.joints [ 1 ] = 1;
		bind.weights [ 0 ] = 1.0f - share;
		bind.weights [ 1 ] = share;
		bent.binds.push ( bind );
		bulge.positions.push ( 0.0f );
		bulge.positions.push ( one.position [ 2 ] == 0.5f ? 0.2f : 0.0f );
		bulge.positions.push ( 0.0f );

	}

	bulged.morphs.push ( stock::move ( bulge ) );
	models::coarsening_levels ( plain );
	models::coarsening_levels ( bent );
	models::coarsening_levels ( bulged );

	bool fine = true;

	const models::model* both [ 2 ] = { &bent, &bulged };

	for ( const models::model* made : both ) {

		const models::model_part& part = made->parts [ 0 ];

		for ( int32_t l = 0; l < part.level_count; l++ ) {

			bool met = false;

			for ( int32_t i = part.levels [ l ].first_index; i < part.levels [ l ].first_index + part.levels [ l ].index_count; i++ )
				met = met || stock::abs ( made->vertices [ static_cast < int32_t > ( made->indices [ i ] ) ].position [ 2 ] - 0.5f ) < 0.1f;

			fine = fine && ( met || part.levels [ l ].error > 0.02f );

		}

	}

	const models::model_part& flat = plain.parts [ 0 ];

	report.expect ( flat.level_count > 0 && flat.levels [ flat.level_count - 1 ].error < 0.0001f && fine && bent.parts [ 0 ].level_count > 0 && bulged.parts [ 0 ].level_count > 0, "a flat sheet that a bone bends or a morph bulges keeps the points it does so at, or states the error of leaving them out" );

	graphics::detail_pick picks [ 2 ];

	report.expect ( graphics::details_pick ( flat, 0.0f, 0.25f, picks ) == 1 && picks [ 0 ].index_count == flat.index_count, "and where nothing may be off, even a level with no error at rest is not drawn, for the wind may bend it" );

}

void tests::coarsening_picks_a_level_by_its_error ( check& report ) {

	const float low [ 3 ] = { -1.0f, -1.0f, -1.0f };
	const float high [ 3 ] = { 1.0f, 1.0f, 1.0f };
	models::model_part part;
	graphics::detail_view view;
	graphics::detail_pick picks [ 2 ];
	stock::matrix4 lens = stock::perspective ( stock::pi_float * 0.5f, 1.0f, 0.1f, 1000.0f );
	stock::matrix4 model = stock::translation ( { 0.0f, 0.0f, -102.0f } ) * stock::scaling ( { 2.0f, 2.0f, 2.0f } );

	part.index_count = 300;
	part.level_count = 2;
	part.levels [ 0 ] = models::model_level { 300, 150, 0.02f };
	part.levels [ 1 ] = models::model_level { 450, 75, 0.08f };
	graphics::details_view ( &lens.columns [ 0 ].x, 1000.0f, 1.0f, 0.25f, view );

	float allowed = graphics::details_allowed ( view, &model.columns [ 0 ].x, low, high );

	report.expect ( stock::abs ( allowed - ( 102.0f - 2.0f * stock::sqrt ( 3.0f ) ) * 0.001f ) < 0.0001f, stock::writer ( ).add ( "a box twice its size 102 m away in a view 90 degrees and 1000 pixels high may be off by a pixel at its nearest, " ).fixed ( static_cast < double > ( allowed ), 4 ).add ( " of its own units" ).get ( ) );
	report.expect ( graphics::details_pick ( part, 0.019f, 0.25f, picks ) == 1 && picks [ 0 ].index_count == 300 && picks [ 0 ].share == 0.0f, "below the first level's error the whole mesh is drawn" );
	report.expect ( graphics::details_pick ( part, 0.0225f, 0.25f, picks ) == 2 && picks [ 0 ].index_count == 150 && picks [ 1 ].index_count == 300 && stock::abs ( picks [ 0 ].share - 0.5f ) < 0.001f && picks [ 1 ].share == -picks [ 0 ].share, "an eighth above it half of each is" );
	report.expect ( graphics::details_pick ( part, 0.05f, 0.25f, picks ) == 1 && picks [ 0 ].index_count == 150, "then that level alone" );
	report.expect ( graphics::details_pick ( part, 1.0f, 0.25f, picks ) == 1 && picks [ 0 ].index_count == 75, "and the last one from there on" );

}

int32_t tests::coarsening_strays ( const stock::list < uint8_t >& whole, const stock::list < uint8_t >& pixels ) {

	int32_t strays = 0;

	for ( int32_t i = 0; i < MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE; i++ ) {

		int32_t low = 255;
		int32_t high = 0;

		for ( int32_t k = 0; k < 9; k++ ) {

			int32_t x = stock::clamp ( i % MATERIALS_TEST_SIZE + k % 3 - 1, 0, MATERIALS_TEST_SIZE - 1 );
			int32_t y = stock::clamp ( i / MATERIALS_TEST_SIZE + k / 3 - 1, 0, MATERIALS_TEST_SIZE - 1 );

			low = stock::min < int32_t > ( low, whole [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ] );
			high = stock::max < int32_t > ( high, whole [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ] );

		}

		strays += pixels [ i * 4 ] < low - 8 || pixels [ i * 4 ] > high + 8 ? 1 : 0;

	}

	return strays;

}

void tests::coarsening_draws_far_models_with_less ( check& report ) {

	materials_case one;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) ) {

		graphics::mesh_item ball;

		ball.file = stock::name ( "ball.obj" );
		one.items.push ( ball );
		one.detail.error = 0.0f;

		if ( report.expect ( coarsening_write ( one, "ball.obj" ), "a ball of 2208 triangles is written" ) && materials_draw ( report, on, one, whole, 2 ) ) {

			int32_t all = one.triangles;

			one.detail.error = 1.0f;

			if ( materials_draw ( report, on, one, pixels, 2 ) ) {

				int32_t off = coarsening_strays ( whole, pixels );

				report.expect ( all == 2208 && one.triangles <= all / 2 && one.triangles > 0, stock::writer ( ).add ( "at 32 pixels a meter it is drawn with " ).number ( one.triangles ).add ( " of " ).number ( all ).get ( ) );
				report.expect ( off == 0, stock::writer ( ).add ( "and all but " ).number ( off ).add ( " pixels look like the whole one's within a pixel of them" ).get ( ) );

			}

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

bool tests::coarsening_write ( const materials_case& one, const char* name ) {

	models::model made;
	stock::writer out;

	coarsening_ball ( made, 48, 24, 0.5f );

	for ( const models::model_vertex& vertex : made.vertices )
		out.add ( "v " ).fixed ( static_cast < double > ( vertex.position [ 0 ] ), 6 ).letter ( ' ' ).fixed ( static_cast < double > ( vertex.position [ 1 ] ), 6 ).letter ( ' ' ).fixed ( static_cast < double > ( vertex.position [ 2 ] ), 6 ).add ( "\nvn " ).fixed ( static_cast < double > ( vertex.normal [ 0 ] ), 6 ).letter ( ' ' ).fixed ( static_cast < double > ( vertex.normal [ 1 ] ), 6 ).letter ( ' ' ).fixed ( static_cast < double > ( vertex.normal [ 2 ] ), 6 ).letter ( '\n' );

	for ( int32_t i = 0; i < made.indices.count ( ); i++ ) {

		int32_t vertex = static_cast < int32_t > ( made.indices [ i ] ) + 1;

		out.add ( i % 3 == 0 ? "f " : " " ).number ( vertex ).add ( "//" ).number ( vertex ).add ( i % 3 == 2 ? "\n" : "" );

	}

	return materials_write ( one, name, out.get ( ) );

}

void tests::coarsening_fades_between_levels ( check& report ) {

	materials_case one;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && coarsening_write ( one, "ball.obj" ) ) {

		graphics::mesh_item ball;
		models::model known;
		stock::text why;

		ball.file = stock::name ( "ball.obj" );
		ball.model [ 0 ] = 2.0f;
		ball.model [ 5 ] = 2.0f;
		ball.model [ 10 ] = 2.0f;
		one.items.push ( ball );
		one.anti_aliasing = POST_ALIASED;
		one.detail.error = 0.0f;

		bool drawn = materials_draw ( report, on, one, whole, 2 ) && report.expect ( models::model_load ( stock::text ( stock::path_join ( one.root, "ball.obj" ).get ( ) ), known, why ), "the ball is read" );

		if ( drawn ) {

			int32_t all = one.triangles;

			models::coarsening_levels ( known );

			const float middle = known.parts [ 0 ].levels [ 0 ].error * 1.125f;
			const float pixel = 2.0f / ( MATERIALS_TEST_SIZE * 3.0f ) * ( 3.0f - stock::sqrt ( 3.0f ) ) * 0.5f;

			one.detail.error = middle / pixel;

			if ( materials_draw ( report, on, one, pixels, 2 ) ) {

				int32_t holes = coarsening_strays ( whole, pixels );

				report.expect ( one.triangles == all + known.parts [ 0 ].levels [ 0 ].index_count / 3, stock::writer ( ).add ( "between two levels both are drawn, " ).number ( one.triangles ).add ( " triangles" ).get ( ) );
				report.expect ( holes == 0, stock::writer ( ).add ( "each in half the pixels, with no holes: all but " ).number ( holes ).add ( " pixels look like the whole one's within a pixel of them" ).get ( ) );

			}

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::coarsening_draws_repeats_at_once ( check& report ) {

	const int32_t places [ 4 ] = { 16 * MATERIALS_TEST_SIZE + 16, 16 * MATERIALS_TEST_SIZE + 48, 48 * MATERIALS_TEST_SIZE + 16, 48 * MATERIALS_TEST_SIZE + 48 };
	materials_case one;
	stock::list < uint8_t > alone [ 4 ];
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_begin ( report, one ) && coarsening_write ( one, "ball.obj" );
	int32_t draws = 0;
	int32_t triangles = 0;
	int32_t off = 0;

	for ( int32_t i = 0; drawn && i < 4; i++ ) {

		graphics::mesh_item ball;

		ball.file = stock::name ( "ball.obj" );
		ball.model [ 12 ] = i % 2 == 0 ? -0.5f : 0.5f;
		ball.model [ 13 ] = i < 2 ? 0.5f : -0.5f;
		ball.color [ i % 3 ] = 0.1f;
		ball.rough = 0.2f * static_cast < float > ( i + 1 );
		one.items.clear ( );
		one.items.push ( ball );
		drawn = materials_draw ( report, on, one, alone [ i ], 2 );
		draws = one.draws;
		triangles = one.triangles;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		graphics::mesh_item ball = one.items [ 0 ];

		ball.model [ 12 ] = i % 2 == 0 ? -0.5f : 0.5f;
		ball.model [ 13 ] = i < 2 ? 0.5f : -0.5f;
		ball.color [ 0 ] = i == 0 ? 0.1f : 1.0f;
		ball.color [ 1 ] = i == 1 ? 0.1f : 1.0f;
		ball.color [ 2 ] = i == 2 ? 0.1f : 1.0f;
		ball.rough = 0.2f * static_cast < float > ( i + 1 );
		one.items.push ( ball );

	}

	if ( drawn && materials_draw ( report, on, one, pixels, 2 ) ) {

		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t c = 0; c < 3; c++ )
				off = stock::max ( off, stock::abs ( pixels [ places [ i ] * 4 + c ] - alone [ i ] [ places [ i ] * 4 + c ] ) );

		report.expect ( one.draws == draws && one.triangles == triangles * 4, stock::writer ( ).add ( "four balls of one model take the " ).number ( draws ).add ( " draws one takes, and " ).number ( one.triangles ).add ( " triangles" ).get ( ) );
		report.expect ( off <= 1, stock::writer ( ).add ( "each in its own place and color, within " ).number ( off ).add ( " of 255 of itself drawn alone" ).get ( ) );

		for ( int32_t i = 0; i < 40; i++ ) {

			graphics::mesh_item away = one.items [ 0 ];

			away.model [ 12 ] = static_cast < float > ( i % 2 == 0 ? 20 + i : -20 - i );
			one.items.push ( away );

		}

		drawn = materials_draw ( report, on, one, pixels, 2 );
		report.expect ( drawn && one.draws == draws && one.triangles == triangles * 4, stock::writer ( ).add ( "and forty more outside the picture are left out, with " ).number ( one.triangles ).add ( " triangles drawn" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::coarsening_comes_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	lathe::camera_3d lens;
	lathe::detail_3d detail;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.detail.error == 1.0f && eye.detail.fade == 0.25f, "a camera without detail_3d lets an outline be a pixel off" );
	detail.error = 3.0f;
	detail.fade = 9.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.detail_3d ), &detail, sizeof ( detail ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.detail.error == 3.0f && eye.detail.fade == 1.0f, "one with it as much as it says" );

}

void tests::coarsening_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_begin ( report, one ) && coarsening_write ( one, "ball.obj" );

	if ( drawn ) {

		graphics::mesh_item ball;

		ball.file = stock::name ( "ball.obj" );
		one.items.push ( ball );
		one.detail.fade = 1.0f;
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "coarsening_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a ball between two levels is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::coarsening_tests ( suite& into ) {

	into.add ( "coarsening_keeps_a_ball_round", coarsening_keeps_a_ball_round );
	into.add ( "coarsening_flattens_what_is_flat", coarsening_flattens_what_is_flat );
	into.add ( "coarsening_keeps_the_picture_in_place", coarsening_keeps_the_picture_in_place );
	into.add ( "coarsening_leaves_no_gap_between_parts", coarsening_leaves_no_gap_between_parts );
	into.add ( "coarsening_keeps_what_bones_and_morphs_need", coarsening_keeps_what_bones_and_morphs_need );
	into.add ( "coarsening_picks_a_level_by_its_error", coarsening_picks_a_level_by_its_error );
	into.add ( "coarsening_draws_far_models_with_less", coarsening_draws_far_models_with_less );
	into.add ( "coarsening_fades_between_levels", coarsening_fades_between_levels );
	into.add ( "coarsening_draws_repeats_at_once", coarsening_draws_repeats_at_once );
	into.add ( "coarsening_comes_from_the_component", coarsening_comes_from_the_component );
	into.add ( "coarsening_matches_on_the_graphics_card", coarsening_matches_on_the_graphics_card );

}