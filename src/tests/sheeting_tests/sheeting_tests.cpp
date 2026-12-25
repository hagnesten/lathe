#include "tests/sheeting_tests/sheeting_tests.h"
#include "tests/bending_tests/bending_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/traced_tests/traced_tests.h"
#include "graphics/traced/sheeting/sheeting.h"
#include "os/files/folders/folders.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

stock::shared < graphics::mesh_sheet > tests::sheeting_square ( float across, int32_t steps ) {

	graphics::mesh_sheet made;
	const float normal [ 3 ] = { 0.0f, 0.0f, -1.0f };

	for ( int32_t i = 0; i < ( steps + 1 ) * ( steps + 1 ); i++ ) {

		float x = static_cast < float > ( i % ( steps + 1 ) ) / static_cast < float > ( steps );
		float y = static_cast < float > ( i / ( steps + 1 ) ) / static_cast < float > ( steps );
		const float place [ 3 ] = { ( x - 0.5f ) * across, ( y - 0.5f ) * across, 0.0f };
		const float picture [ 2 ] = { x, y };

		graphics::sheets_point ( made, place, normal, picture );

	}

	for ( int32_t i = 0; i < steps * steps; i++ ) {

		uint32_t at = static_cast < uint32_t > ( i / steps * ( steps + 1 ) + i % steps );
		uint32_t up = at + static_cast < uint32_t > ( steps ) + 1;
		const uint32_t corners [ 6 ] = { at, up, at + 1, at + 1, up, up + 1 };

		made.corners.add ( corners, 6 );

	}

	graphics::sheets_seal ( made );

	return stock::shared < graphics::mesh_sheet > ( stock::move ( made ), stock::memory_tag::RENDER );

}

bool tests::sheeting_begin ( check& report, materials_case& one ) {

	return traced_begin ( report, one ) && report.expect ( materials_write ( one, "sign.material", "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 1.0\nglow 1.0 1.0 1.0 1.0\nglow_strength 1.0\n" ), "a bright sign is written" );

}

void tests::sheeting_hang ( materials_case& one, stock::vector3 at, const stock::shared < graphics::mesh_sheet >& sheet ) {

	graphics::mesh_item& thing = one.items [ one.items.count ( ) - 1 ];
	stock::matrix4 place = stock::translation ( at );

	thing = graphics::mesh_item ( );
	stock::bytes_copy ( thing.model, &place, 64 );
	thing.material = stock::name ( "sign.material" );
	thing.sheet = sheet;

}

void tests::sheeting_shows_sheets_in_mirrors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 3 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && sheeting_begin ( report, one ) ) {

		one.items [ 1 ] = materials_pane ( "sign.material", 1.2f, 4.005f );
		bool drawn = materials_draw ( report, on, one, pixels [ 0 ], SHEETING_TEST_FRAMES );
		sheeting_hang ( one, { 0.0f, 0.0f, 4.0f }, sheeting_square ( 1.2f, 8 ) );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ], SHEETING_TEST_FRAMES );
		sheeting_hang ( one, { 0.0f, 0.0f, 4.0f }, sheeting_square ( 0.6f, 8 ) );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ], SHEETING_TEST_FRAMES );

		if ( drawn )
			bending_same ( report, "a sheet in a mirror", pixels [ 1 ], pixels [ 0 ], pixels [ 2 ] );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::sheeting_follows_what_moves ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && sheeting_begin ( report, one ) ) {

		sheeting_hang ( one, { 0.0f, 0.0f, 4.0f }, sheeting_square ( 1.2f, 8 ) );
		stock::list < stock::shared < graphics::mesh_sheet > > grown;

		for ( int32_t i = 1; i <= SHEETING_TEST_WAVES; i++ )
			grown.push ( sheeting_square ( 0.1f * static_cast < float > ( i ), i < SHEETING_TEST_WAVES ? 6 + i % 3 : 8 ) );

		for ( int32_t i = 1; i <= SHEETING_TEST_WAVES; i++ )
			one.waving.push ( grown [ i < SHEETING_TEST_WAVES ? SHEETING_TEST_WAVES - 2 : SHEETING_TEST_WAVES - 1 ] );

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ], SHEETING_TEST_SETTLED + SHEETING_TEST_WAVES );

		one.waving = grown;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ], SHEETING_TEST_SETTLED + SHEETING_TEST_WAVES );

		if ( drawn ) {

			double worst = bending_worst ( pixels [ 0 ], pixels [ 1 ] );

			report.expect ( worst < 0.05, stock::writer ( ).add ( "a sheet that grew for " ).number ( SHEETING_TEST_WAVES ).add ( " frames, with more or fewer points in each, ends within " ).fixed ( worst, 3 ).add ( " of the light of one that only made the end of that growth, at every pixel" ).get ( ) );
			report.expect ( one.sheets_kept > 0 && one.sheets_kept <= 3, stock::writer ( ).add ( "and its shapes shared " ).number ( one.sheets_kept ).add ( " places in memory" ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::sheeting_casts_traced_shadows ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 3 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && sheeting_begin ( report, one ) && report.expect ( materials_write ( one, "ground.material", "lathe material 1\nrough 1.0\n" ), "a plain wall is written" ) ) {

		bending_shade ( one );
		one.items [ 1 ] = materials_pane ( "sign.material", 1.0f, 2.0f );
		one.items [ 1 ].model [ 10 ] = 0.0001f;
		one.items [ 1 ].model [ 12 ] = -2.4f;
		bool drawn = materials_draw ( report, on, one, pixels [ 0 ], SHEETING_TEST_FRAMES );
		sheeting_hang ( one, { -2.4f, 0.0f, 2.0f }, sheeting_square ( 1.0f, 8 ) );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ], SHEETING_TEST_FRAMES );
		report.expect ( drawn && !one.lacking && one.sheets_kept == 1, "a scene with a sheet needs no shadow maps beside the rays" );
		sheeting_hang ( one, { -2.4f, 0.0f, 2.0f }, sheeting_square ( 0.5f, 8 ) );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ], SHEETING_TEST_FRAMES );

		if ( drawn )
			bending_same ( report, "the traced shadow of a sheet", pixels [ 1 ], pixels [ 0 ], pixels [ 2 ] );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::sheeting_picks_a_place_to_reuse ( check& report ) {

	graphics::sheeting_state state;
	graphics::pool_state pool;
	const uint64_t used [ 5 ] = { 10, 9, 9, 9, 9 };
	const int64_t room [ 5 ] = { 100, 50, 1000, 120, 100 };

	pool.frame = 10;

	for ( int32_t i = 0; i < 5; i++ ) {

		graphics::sheeting_body one;

		one.key = static_cast < uint64_t > ( i ) + 1;
		one.used = used [ i ];
		one.points = i == 4 ? 80 : 90;
		one.corners = one.points;
		one.points_at.count = room [ i ];
		one.indices_at.count = room [ i ];
		state.bodies.push ( stock::move ( one ) );

	}

	report.expect ( graphics::sheeting_find ( state, pool, 2, 80, 80 ) == 1, "a sheet that did not change is found by its key" );
	report.expect ( graphics::sheeting_find ( state, pool, 9, 80, 80 ) == 4, "a changed one takes the place of a sheet of its size that this frame does not use" );
	report.expect ( graphics::sheeting_find ( state, pool, 9, 110, 110 ) == 3, "or the first with the room" );
	report.expect ( graphics::sheeting_find ( state, pool, 9, 2000, 2000 ) == -1 && graphics::sheeting_find ( state, pool, 9, 10, 10 ) == -1, "and none that is too small or far too large" );
	graphics::sheeting_keep ( state, pool, 5 );
	report.expect ( graphics::sheeting_find ( state, pool, 9, 80, 80 ) == 3, "nor one that is still to be drawn in this frame" );

}

void tests::sheeting_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && sheeting_begin ( report, one );

	if ( drawn ) {

		sheeting_hang ( one, { 0.0f, 0.0f, 4.0f }, sheeting_square ( 1.2f, 8 ) );

		for ( int32_t i = 1; i <= SHEETING_TEST_FRAMES; i++ )
			one.waving.push ( sheeting_square ( 0.2f * static_cast < float > ( i ), 6 + i % 3 ) );

	}

	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ], SHEETING_TEST_FRAMES );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "sheeting_matches_on_the_graphics_card", report, session ) ) {

		bool traces = gpu::device_features ( session.device ).ray_tracing;

		drawn = !traces || materials_draw ( report, session.device, one, pixels [ 1 ], SHEETING_TEST_FRAMES );
		gpu_end ( session );

		int32_t off = traces && drawn ? bending_differ ( pixels [ 0 ], pixels [ 1 ], 4 ) : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 100, stock::writer ( ).add ( "a growing sheet in a mirror is within 4 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::sheeting_tests ( suite& into ) {

	into.add ( "sheeting_shows_sheets_in_mirrors", sheeting_shows_sheets_in_mirrors );
	into.add ( "sheeting_follows_what_moves", sheeting_follows_what_moves );
	into.add ( "sheeting_casts_traced_shadows", sheeting_casts_traced_shadows );
	into.add ( "sheeting_picks_a_place_to_reuse", sheeting_picks_a_place_to_reuse );
	into.add ( "sheeting_matches_on_the_graphics_card", sheeting_matches_on_the_graphics_card );

}