#include "tests/pacing_tests/pacing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/pacing/pacing.h"
#include "workshop/views/game/game.h"
#include "workshop/overlaying/overlaying.h"

void tests::pacing_counts_frames_and_keeps_time ( check& report ) {

	int64_t second = 1000000000ll;

	report.expect ( workshop::pacing_next ( 0, 0, 60 ) == second / 60 && workshop::pacing_next ( second / 60, second / 60 + 1000, 60 ) == 2 * ( second / 60 ), "a cap sets each deadline one period after the last, so frames do not drift" );
	report.expect ( workshop::pacing_next ( 0, second, 60 ) == second, "a deadline long passed starts over from now instead of racing to catch up" );
	report.expect ( workshop::pacing_next ( 5, 99, 0 ) == 99, "unlimited never waits" );
	report.expect ( workshop::pacing_rate_name ( 0 ) == "unlimited" && workshop::pacing_rate_name ( 144 ) == "144" && workshop::pacing_rate_value ( workshop::pacing_rate_index ( 240 ) ) == 240 && workshop::pacing_rate_index ( 77 ) == 0, "rates have names, and one not offered falls back to unlimited" );
	report.expect ( workshop::pacing_rate_label ( 0 ) == "Unlimited" && workshop::pacing_rate_label ( 144 ) == "144 fps", "the views show them with their unit" );

}

void tests::pacing_game_view_sets_stats_and_rate ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	report.expect ( !workshop::actions_command ( registry, at, "game_frame_rate fps=75" ).fine && made.frame_cap == 0, "a rate that is not offered is refused" );
	report.expect ( workshop::actions_command ( registry, at, "game_frame_rate fps=144" ).fine && made.frame_cap == 144, "game_frame_rate caps the frames a second" );
	report.expect ( workshop::actions_command ( registry, at, "game_stats" ).fine && made.stats_shown && workshop::actions_command ( registry, at, "game_stats shown=off" ).fine && !made.stats_shown, "game_stats switches the stats over, or sets them" );

	workshop::shell_show ( made, workshop::dock_view::GAME );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "144 fps" ) != nullptr && shell_node ( made, gui::node_kind::SELECTABLE, "Stats" ) != nullptr, "the Game view's bar shows the frame rate and the stats switch" );

	shell_click ( made, gui::node_kind::SELECTABLE, "Stats" );
	report.expect ( made.stats_shown && made.log.back ( ).starts ( "game_stats shown=on" ), "clicking Stats shows them, through game_stats" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Stats" );
	report.expect ( !made.stats_shown, "and clicking again hides them" );

	stock::list < stock::text > lines;
	tools::profile_capture& capture = made.profiling.capture;

	tools::capture_reset ( capture, 60 );

	for ( int32_t i = 0; i < 30; i++ ) {

		tools::profile_frame& frame = tools::capture_push ( capture );

		frame.number = static_cast < uint64_t > ( i + 1 );
		frame.length = i == 20 ? 21300000 : 16483000;
		frame.counts.entities = 12;

	}

	workshop::overlaying_lines ( made, 1.0f, lines );
	report.expect ( lines.count ( ) >= 5 && lines [ 0 ] == "60 fps  (cap 144)  (stopped)" && lines [ 1 ] == "16.6 ms a frame, slowest 21.3 ms" && lines [ 4 ].starts ( "12 entities" ), "the stats read the rate, the frame times and the entities from the profiler's frames" );

}

void tests::pacing_game_view_takes_aspect_presets ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	workshop::project game;
	float fit [ 4 ] = { };

	shell_bench_start ( bench );
	game.width = 1280;
	game.height = 720;
	at.game = &game;
	shell_bench_open ( bench );

	workshop::views_game_fit ( made, 0.0f, 0.0f, 1600.0f, 1000.0f, fit );
	report.expect ( fit [ 2 ] == 1600.0f && fit [ 3 ] == 900.0f && fit [ 1 ] == 50.0f, "by default the Game view keeps the project's window shape, centered" );

	report.expect ( workshop::actions_command ( registry, at, "game_aspect aspect=4:3" ).fine && made.game_shape == 4, "game_aspect picks a preset" );
	workshop::views_game_fit ( made, 0.0f, 0.0f, 1600.0f, 1000.0f, fit );
	report.expect ( fit [ 2 ] == 1333.0f && fit [ 3 ] == 1000.0f, "4:3 fits the height" );

	workshop::actions_command ( registry, at, "game_aspect aspect=9:16" );
	workshop::views_game_fit ( made, 0.0f, 0.0f, 1600.0f, 1000.0f, fit );
	report.expect ( fit [ 2 ] == 563.0f && fit [ 3 ] == 1000.0f && fit [ 0 ] == 519.0f, "a phone held upright is tall and narrow" );

	workshop::actions_command ( registry, at, "game_aspect aspect=free" );
	workshop::views_game_fit ( made, 10.0f, 20.0f, 1600.0f, 1000.0f, fit );
	report.expect ( fit [ 0 ] == 10.0f && fit [ 1 ] == 20.0f && fit [ 2 ] == 1600.0f && fit [ 3 ] == 1000.0f, "free fills the whole view" );
	report.expect ( !workshop::actions_command ( registry, at, "game_aspect aspect=5:4" ).fine && made.game_shape == 1, "an aspect not offered is refused" );

	workshop::shell_show ( made, workshop::dock_view::GAME );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Free" ) != nullptr, "the Game view's bar shows the aspect" );

}

void tests::pacing_tests ( suite& into ) {

	into.add ( "pacing_counts_frames_and_keeps_time", pacing_counts_frames_and_keeps_time );
	into.add ( "pacing_game_view_sets_stats_and_rate", pacing_game_view_sets_stats_and_rate );
	into.add ( "pacing_game_view_takes_aspect_presets", pacing_game_view_takes_aspect_presets );

}