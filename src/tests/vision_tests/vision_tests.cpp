#include "tests/vision_tests/vision_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/interface_tests/interface_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/previewing/previewing.h"
#include "workshop/shell/shell.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/showing/showing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const float tests::vision_patches [ VISION_TESTS_PATCHES ] [ 4 ] = {
	{ 0.8f, 0.2f, 0.2f, 1.0f },
	{ 0.2f, 0.6f, 0.2f, 1.0f },
	{ 0.2f, 0.4f, 1.0f, 1.0f },
	{ 0.6f, 0.6f, 0.6f, 1.0f }
};

float tests::vision_apart ( const graphics::vision_filter& seen, const float* one, const float* other ) {

	float first [ 3 ] = { };
	float second [ 3 ] = { };
	float sum = 0.0f;

	graphics::vision_apply ( seen, one, first );
	graphics::vision_apply ( seen, other, second );

	for ( int32_t c = 0; c < 3; c++ )
		sum += ( first [ c ] - second [ c ] ) * ( first [ c ] - second [ c ] );

	return stock::sqrt ( sum );

}

void tests::vision_filters_keep_grays_and_part_confused_colors ( check& report ) {

	const char* names [ VISION_KINDS ] = { "full color vision", "weak red", "weak green", "weak blue" };
	const float pairs [ VISION_KINDS ] [ 2 ] [ 3 ] = {
		{ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
		{ { 0.65f, 0.30f, 0.25f }, { 0.36f, 0.40f, 0.25f } },
		{ { 0.70f, 0.40f, 0.30f }, { 0.48f, 0.52f, 0.30f } },
		{ { 0.30f, 0.60f, 0.40f }, { 0.30f, 0.58f, 0.62f } }
	};

	for ( int32_t kind = 1; kind < VISION_KINDS; kind++ ) {

		graphics::vision_filter seen;
		graphics::vision_filter helped;
		float gray = 0.0f;

		seen.kind = static_cast < graphics::vision_kind > ( kind );
		seen.seen = true;
		helped.kind = seen.kind;

		for ( int32_t i = 0; i <= 10; i++ ) {

			const float level [ 3 ] = { static_cast < float > ( i ) * 0.1f, static_cast < float > ( i ) * 0.1f, static_cast < float > ( i ) * 0.1f };
			float out [ 2 ] [ 3 ] = { };

			graphics::vision_apply ( seen, level, out [ 0 ] );
			graphics::vision_apply ( helped, level, out [ 1 ] );

			for ( int32_t c = 0; c < 3; c++ )
				gray = stock::max ( gray, stock::max ( stock::abs ( out [ 0 ] [ c ] - level [ c ] ), stock::abs ( out [ 1 ] [ c ] - level [ c ] ) ) );

		}

		float first [ 3 ] = { };
		float second [ 3 ] = { };

		graphics::vision_apply ( helped, pairs [ kind ] [ 0 ], first );
		graphics::vision_apply ( helped, pairs [ kind ] [ 1 ], second );

		float before = vision_apart ( seen, pairs [ kind ] [ 0 ], pairs [ kind ] [ 1 ] );
		float after = vision_apart ( seen, first, second );

		report.expect ( gray < 0.001f, stock::writer ( ).add ( names [ kind ] ).add ( ": grays stay as they are" ).take ( ).get ( ) );
		report.expect ( after > before * 1.3f, stock::writer ( ).add ( names [ kind ] ).add ( ": two colors that look " ).fixed ( static_cast < double > ( before ), 3 ).add ( " apart look " ).fixed ( static_cast < double > ( after ), 3 ).add ( " apart with the filter" ).take ( ).get ( ) );

	}

	graphics::vision_filter none;
	graphics::vision_filter half;
	float whole [ 9 ] = { };
	float part [ 9 ] = { };
	bool between = true;

	half.kind = graphics::vision_kind::GREEN_WEAK;
	graphics::vision_matrix ( half, whole );
	half.strength = 0.5f;
	graphics::vision_matrix ( half, part );

	for ( int32_t i = 0; i < 9; i++ )
		between = between && stock::abs ( part [ i ] - ( ( i % 4 == 0 ? 1.0f : 0.0f ) + whole [ i ] ) * 0.5f ) < 0.0001f;

	report.expect ( between, "half the strength is halfway to the whole filter" );
	half.strength = 0.0f;
	report.expect ( !graphics::vision_wanted ( none ) && !graphics::vision_wanted ( half ), "full color vision and no strength ask for no filter" );

}

bool tests::vision_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	const graphics::vision_filter& filter = *static_cast < const graphics::vision_filter* > ( given );
	const float side = static_cast < float > ( VISION_TESTS_WIDTH / VISION_TESTS_PATCHES );

	for ( int32_t i = 0; i < VISION_TESTS_PATCHES; i++ )
		graphics::canvas_rectangle ( paint, static_cast < float > ( i ) * side, 0.0f, side, static_cast < float > ( VISION_TESTS_HEIGHT ), vision_patches [ i ] );

	graphics::showing_filter ( paint, filter, 0.0f, static_cast < float > ( VISION_TESTS_HEIGHT / 2 ), static_cast < float > ( VISION_TESTS_WIDTH ), static_cast < float > ( VISION_TESTS_HEIGHT / 2 ) );

	return true;

}

void tests::vision_look ( check& report, gpu::device on ) {

	const int32_t side = VISION_TESTS_WIDTH / VISION_TESTS_PATCHES;
	graphics::vision_filter none;
	stock::list < uint8_t > plain;
	stock::text why;
	bool fine = graphics::offscreen_draw ( on, VISION_TESTS_WIDTH, VISION_TESTS_HEIGHT, nullptr, vision_fill, &none, plain, why );

	if ( !report.expect ( fine, why.get ( ) ) )
		return;

	for ( int32_t kind = 1; kind < VISION_KINDS; kind++ ) {

		graphics::vision_filter filter;
		stock::list < uint8_t > pixels;
		int32_t above = 0;
		int32_t below = 0;

		filter.kind = static_cast < graphics::vision_kind > ( kind );
		filter.seen = kind == 2;
		fine = graphics::offscreen_draw ( on, VISION_TESTS_WIDTH, VISION_TESTS_HEIGHT, nullptr, vision_fill, &filter, pixels, why );

		if ( !report.expect ( fine, why.get ( ) ) )
			return;

		for ( int32_t i = 0; i < VISION_TESTS_WIDTH * VISION_TESTS_HEIGHT / 2 * 4; i++ )
			above += pixels [ i ] != plain [ i ] ? 1 : 0;

		for ( int32_t i = 0; i < VISION_TESTS_PATCHES; i++ ) {

			int32_t at = ( VISION_TESTS_HEIGHT * 3 / 4 * VISION_TESTS_WIDTH + i * side + side / 2 ) * 4;
			float stored [ 3 ] = { };
			float wanted [ 3 ] = { };

			for ( int32_t c = 0; c < 3; c++ )
				stored [ c ] = static_cast < float > ( plain [ at + c ] ) / 255.0f;

			graphics::vision_apply ( filter, stored, wanted );

			for ( int32_t c = 0; c < 3; c++ )
				below = stock::max ( below, stock::abs ( static_cast < int32_t > ( pixels [ at + c ] ) - static_cast < int32_t > ( stock::round ( wanted [ c ] * 255.0f ) ) ) );

		}

		report.same ( above, 0, "what lies outside the filtered part stays the same to the last bit" );
		report.expect ( below <= 1, stock::writer ( ).add ( "inside it every color is the one worked out by hand, off by " ).number ( below ).add ( " of 255 at most" ).take ( ).get ( ) );

	}

}

void tests::vision_filters_one_part_of_the_picture ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	vision_look ( report, on );
	gpu::device_close ( on );

}

void tests::vision_filters_match_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "vision_filters_match_on_the_graphics_card", report, session ) )
		return;

	vision_look ( report, session.device );
	gpu_end ( session );

}

void tests::vision_is_picked_by_games_and_in_the_game_view ( check& report ) {

	interface_bench game;

	if ( !report.expect ( interface_bench_start ( game ), "the pixel font opens" ) )
		return;

	graphics::vision_filter& asked = game.on.vision;

	game.screen.color_vision ( lathe::ui_vision::GREEN_WEAK, 0.75f );
	report.expect ( asked.kind == graphics::vision_kind::GREEN_WEAK && asked.strength == 0.75f && !asked.seen, "a game asks for a filter and its strength" );
	game.screen.color_vision ( static_cast < lathe::ui_vision > ( 9 ), 1.0f );
	game.screen.color_vision ( lathe::ui_vision::RED_WEAK, __builtin_nanf ( "" ) );
	report.expect ( asked.kind == graphics::vision_kind::GREEN_WEAK && asked.strength == 0.75f, "a kind that does not exist and a strength that is no number change nothing" );
	game.screen.color_vision ( lathe::ui_vision::FULL );
	report.expect ( !graphics::vision_wanted ( asked ), "and full color vision takes it away" );

	shell_bench bench;
	workshop::shell& made = bench.made;

	workshop::project open;

	shell_bench_start ( bench );
	open.width = 1280;
	open.height = 720;
	bench.at.game = &open;
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::GAME );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	workshop::action_result seen = workshop::actions_command ( bench.registry, bench.at, "game_color_vision kind=red show=seen" );
	const graphics::vision_filter& shown = made.play.stage.vision;

	report.expect ( seen.fine && seen.message == "the game is shown: Seen with weak red" && shown.kind == graphics::vision_kind::RED_WEAK && shown.seen, seen.message.get ( ) );
	seen = workshop::actions_command ( bench.registry, bench.at, "game_color_vision kind=blue strength=0.5" );
	report.expect ( seen.fine && shown.kind == graphics::vision_kind::BLUE_WEAK && !shown.seen && shown.strength == 0.5f, "without show it is the filter that helps" );

	gui::stage preview;

	workshop::previewing_match ( preview, made.play.stage );
	report.expect ( preview.vision.kind == graphics::vision_kind::BLUE_WEAK && preview.vision.strength == 0.5f, "the Interface view shows the same filter" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "game_color_vision kind=purple" ).fine, "a kind that is not offered is refused" );
	workshop::actions_command ( bench.registry, bench.at, "game_color_vision kind=full" );
	report.expect ( !graphics::vision_wanted ( shown ), "full shows the game as it is" );

}

void tests::vision_tests ( suite& into ) {

	into.add ( "vision_filters_keep_grays_and_part_confused_colors", vision_filters_keep_grays_and_part_confused_colors );
	into.add ( "vision_filters_one_part_of_the_picture", vision_filters_one_part_of_the_picture );
	into.add ( "vision_filters_match_on_the_graphics_card", vision_filters_match_on_the_graphics_card );
	into.add ( "vision_is_picked_by_games_and_in_the_game_view", vision_is_picked_by_games_and_in_the_game_view );

}