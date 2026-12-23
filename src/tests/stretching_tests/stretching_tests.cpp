#include "tests/stretching_tests/stretching_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "code/reflect/model/model.h"
#include "play/glowing/glowing.h"
#include "play/lineup/lineup.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::stretching_bench_start ( stretching_bench& bench ) {

	world::store_handle picture;

	world::world_start ( bench.game );
	bench.one = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	world::store_text_set ( bench.game.data, picture, "panel.png" );
	world::cells_hold ( bench.sprite.picture, picture );
	bench.sprite.size = { 8.0f, 4.0f };
	bench.stretch.art = { 2.0f, 2.0f };
	bench.frame.scale = 10.0f;
	bench.frame.width = 100.0f;
	bench.frame.height = 100.0f;

}

void tests::stretching_pieces ( stretching_bench& bench, stock::list < code::module_picture >& out ) {

	out.clear ( );
	world::cells_put ( bench.game, bench.one, bench.game.types.sprite_2d, bench.sprite );
	world::cells_put ( bench.game, bench.one, bench.game.types.stretch_2d, bench.stretch );
	play::stretching_pictures ( bench.game, play::drawing_item_of ( bench.game, bench.one ), bench.frame, out );

}

bool tests::stretching_is ( const code::module_picture& one, float left, float top, float right, float bottom, float u, float v, float wide, float tall ) {

	const float wanted [ 8 ] = { ( left + right ) * 0.5f, ( top + bottom ) * 0.5f, right - left, bottom - top, u, v, wide, tall };
	const float held [ 8 ] = { one.center [ 0 ], one.center [ 1 ], one.size [ 0 ], one.size [ 1 ], one.window [ 0 ], one.window [ 1 ], one.window [ 2 ], one.window [ 3 ] };

	for ( int32_t i = 0; i < 8; i++ )
		if ( stock::abs ( wanted [ i ] - held [ i ] ) > 1.0e-3f )
			return false;

	return true;

}

void tests::stretching_corners_keep_their_size ( check& report ) {

	stretching_bench bench;
	stock::list < code::module_picture > pieces;

	stretching_bench_start ( bench );
	stretching_pieces ( bench, pieces );

	if ( !report.expect ( pieces.count ( ) == 9, "a sprite cut on every side is drawn in nine parts" ) )
		return;

	report.expect ( stretching_is ( pieces [ 0 ], 10.0f, 30.0f, 15.0f, 35.0f, 0.0f, 0.0f, 0.25f, 0.25f ), "the top left corner is as large as in the art, whatever the sprite's size" );
	report.expect ( stretching_is ( pieces [ 4 ], 15.0f, 35.0f, 85.0f, 65.0f, 0.25f, 0.25f, 0.5f, 0.5f ), "the middle fills what is left" );
	report.expect ( stretching_is ( pieces [ 8 ], 85.0f, 65.0f, 90.0f, 70.0f, 0.75f, 0.75f, 0.25f, 0.25f ), "and the bottom right corner ends where the sprite does" );
	bench.sprite.columns = 2;
	bench.sprite.frame = 1;
	bench.stretch.cut = { 0.5f, 0.0f, 0.0f, 0.0f };
	stretching_pieces ( bench, pieces );
	report.expect ( pieces.count ( ) == 2 && stretching_is ( pieces [ 0 ], 10.0f, 30.0f, 20.0f, 70.0f, 0.5f, 0.0f, 0.25f, 1.0f ) && stretching_is ( pieces [ 1 ], 20.0f, 30.0f, 90.0f, 70.0f, 0.75f, 0.0f, 0.25f, 1.0f ), "one cell of a sheet cut on one side is two parts of that cell" );
	bench.sprite.size = { 0.5f, 4.0f };
	bench.stretch.cut = { 0.5f, 0.0f, 0.5f, 0.0f };
	stretching_pieces ( bench, pieces );
	report.expect ( pieces.count ( ) == 2 && pieces [ 0 ].size [ 0 ] + pieces [ 1 ].size [ 0 ] == 5.0f, "a sprite smaller than its kept parts shrinks them to fit" );
	world::world_remove ( bench.game, bench.one, bench.game.types.stretch_2d );
	pieces.clear ( );
	play::stretching_pictures ( bench.game, play::drawing_item_of ( bench.game, bench.one ), bench.frame, pieces );
	report.expect ( pieces.count ( ) == 1 && pieces [ 0 ].size [ 0 ] == 5.0f, "and without the component a sprite is one picture" );

}

void tests::stretching_repeats_and_cuts_the_last ( check& report ) {

	stretching_bench bench;
	stock::list < code::module_picture > pieces;

	stretching_bench_start ( bench );
	bench.sprite.size = { 5.0f, 2.0f };
	bench.stretch.cut = { 0.0f, 0.0f, 0.0f, 0.0f };
	bench.stretch.fill = lathe::STRETCH_2D_REPEAT;
	stretching_pieces ( bench, pieces );
	report.expect ( pieces.count ( ) == 3 && stretching_is ( pieces [ 0 ], 25.0f, 40.0f, 45.0f, 60.0f, 0.0f, 0.0f, 1.0f, 1.0f ) && stretching_is ( pieces [ 2 ], 65.0f, 40.0f, 75.0f, 60.0f, 0.0f, 0.0f, 0.5f, 1.0f ), "a picture two units wide repeats over five units, the third time cut in half" );
	bench.stretch.fill = lathe::STRETCH_2D_WHOLE;
	stretching_pieces ( bench, pieces );
	report.expect ( pieces.count ( ) == 3 && pieces [ 2 ].window [ 2 ] == 1.0f && stock::abs ( pieces [ 0 ].size [ 0 ] - 17.0f ) <= 1.0f, "or three whole ones made to fit" );
	bench.stretch.art = { 0.001f, 2.0f };
	stretching_pieces ( bench, pieces );
	report.same ( pieces.count ( ), 1, "repeats too small to see are drawn as one" );
	bench.stretch.art = { 0.0f, 0.0f };
	bench.stretch.cut = { 0.3f, 0.3f, 0.3f, 0.3f };
	stretching_pieces ( bench, pieces );
	report.same ( pieces.count ( ), 1, "and art of no size leaves only the middle" );

}

void tests::stretching_flips_the_whole_and_leaves_a_frame_hollow ( check& report ) {

	stretching_bench bench;
	stock::list < code::module_picture > pieces;

	stretching_bench_start ( bench );
	bench.sprite.flip_x = true;
	bench.stretch.cut = { 0.5f, 0.0f, 0.0f, 0.0f };
	stretching_pieces ( bench, pieces );
	report.expect ( pieces.count ( ) == 2 && pieces [ 0 ].flip_x && stretching_is ( pieces [ 0 ], 80.0f, 30.0f, 90.0f, 70.0f, 0.0f, 0.0f, 0.5f, 1.0f ), "flipped, the left end stands on the right" );
	bench.sprite.flip_x = false;
	bench.stretch.cut = { 0.25f, 0.25f, 0.25f, 0.25f };
	bench.stretch.hollow = true;
	stretching_pieces ( bench, pieces );
	report.same ( pieces.count ( ), 8, "a hollow one leaves its middle out" );
	bench.stretch.hollow = false;

	const float quarter = 1.5707963f;

	stock::bytes_copy ( world::world_add ( bench.game, bench.one, bench.game.types.rotation_2d ), &quarter, 4 );
	stretching_pieces ( bench, pieces );
	report.expect ( stock::abs ( pieces [ 0 ].center [ 0 ] - 32.5f ) < 1.0e-3f && stock::abs ( pieces [ 0 ].center [ 1 ] - 87.5f ) < 1.0e-3f, "and the parts turn with the sprite about its middle" );

}

void tests::stretching_pieces_meet_exactly ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 9 );
	int32_t wrong = 0;

	for ( int32_t i = 0; i < STRETCHING_TEST_ROUNDS; i++ ) {

		stock::list < play::stretching_piece > pieces;
		float size = stock::random_between ( dice, 1.0f, 900.0f );
		float start = stock::random_between ( dice, -400.0f, 400.0f );

		play::stretching_lay ( size, stock::random_between ( dice, 0.5f, 300.0f ), stock::random_between ( dice, 0.0f, 0.7f ), stock::random_between ( dice, 0.0f, 0.7f ), static_cast < uint32_t > ( i % 3 ), pieces );
		play::stretching_settle ( pieces, start, size );

		bool fine = !pieces.empty ( ) && pieces [ 0 ].low == 0.0f && pieces.back ( ).high == size;

		for ( int32_t k = 0; k < pieces.count ( ); k++ ) {

			fine = fine && pieces [ k ].from >= 0.0f && pieces [ k ].share > 0.0f && pieces [ k ].from + pieces [ k ].share <= 1.0001f;

			if ( k == 0 )
				continue;

			fine = fine && pieces [ k ].low == pieces [ k - 1 ].high && stock::abs ( stock::round ( start + pieces [ k ].low ) - ( start + pieces [ k ].low ) ) < 1.0e-3f;

		}

		wrong += fine ? 0 : 1;

	}

	report.expect ( wrong == 0, stock::writer ( ).add ( "the parts cover the length from end to end and meet on whole pixels; wrong of " ).number ( STRETCHING_TEST_ROUNDS ).add ( ": " ).number ( wrong ).take ( ).get ( ) );

}

void tests::stretching_draws_and_glows_in_pieces ( check& report ) {

	stretching_bench bench;
	stock::list < code::module_picture > pieces;
	play::lineup_state kept;
	lathe::glow_2d glow;

	stretching_bench_start ( bench );
	stretching_pieces ( bench, pieces );
	play::lineup_update ( kept, bench.game, bench.frame );
	bench.game.tick++;
	report.expect ( kept.spans.count ( ) == 1 && kept.spans [ 0 ].way == play::lineup_way::STRETCHED, "a stretched sprite is drawn apart from the plain ones" );
	world::cells_put ( bench.game, bench.one, bench.game.types.glow_2d, glow );
	play::glowing_gather ( bench.game, bench.frame, kept );
	report.same ( kept.glows.count ( ), 9, "and glows in the same nine parts" );
	world::world_remove ( bench.game, bench.one, bench.game.types.stretch_2d );
	play::lineup_update ( kept, bench.game, bench.frame );
	report.expect ( kept.spans.count ( ) == 1 && kept.spans [ 0 ].way == play::lineup_way::SPRITES, "with the component gone it joins the plain ones again" );

}

void tests::stretching_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::stretch_2d stretch;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.stretch_2d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::stretch_2d" ), stock::text ( ) );

	report.expect ( record && record->size == static_cast < int32_t > ( sizeof ( stretch ) ) && stock::bytes_equal ( record->defaults.data ( ), &stretch, sizeof ( stretch ) ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( ), "stretch_2d has the same size, defaults and fields in the engine, the SDK and the generator" );

}

void tests::stretching_tests ( suite& into ) {

	into.add ( "stretching_corners_keep_their_size", stretching_corners_keep_their_size );
	into.add ( "stretching_repeats_and_cuts_the_last", stretching_repeats_and_cuts_the_last );
	into.add ( "stretching_flips_the_whole_and_leaves_a_frame_hollow", stretching_flips_the_whole_and_leaves_a_frame_hollow );
	into.add ( "stretching_pieces_meet_exactly", stretching_pieces_meet_exactly );
	into.add ( "stretching_draws_and_glows_in_pieces", stretching_draws_and_glows_in_pieces );
	into.add ( "stretching_types_match_the_sdk", stretching_types_match_the_sdk );

}