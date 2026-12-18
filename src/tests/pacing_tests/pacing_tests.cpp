#include "tests/pacing_tests/pacing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/pacing/pacing.h"
#include "workshop/views/game/game.h"
#include "fonts/builtin/pixel/pixel.h"

void tests::pacing_counts_frames_and_keeps_time ( check& report ) {

	workshop::frame_stats stats;

	for ( int32_t i = 0; i <= 30; i++ )
		workshop::pacing_count ( stats, static_cast < double > ( i ) / 60.0, i == 20 ? 0.05 : 1.0 / 60.0 );

	report.expect ( stats.fps > 59.0f && stats.fps < 61.0f && stats.ms > 16.0f && stats.worst_ms > 49.0f, "half a second of frames gives the rate, the mean time and the slowest frame" );

	int64_t second = 1000000000ll;

	report.expect ( workshop::pacing_next ( 0, 0, 60 ) == second / 60 && workshop::pacing_next ( second / 60, second / 60 + 1000, 60 ) == 2 * ( second / 60 ), "a cap sets each deadline one period after the last, so frames do not drift" );
	report.expect ( workshop::pacing_next ( 0, second, 60 ) == second, "a deadline long passed starts over from now instead of racing to catch up" );
	report.expect ( workshop::pacing_next ( 5, 99, 0 ) == 99, "unlimited never waits" );
	report.expect ( workshop::pacing_rate_name ( 0 ) == "unlimited" && workshop::pacing_rate_name ( 144 ) == "144" && workshop::pacing_rate_value ( workshop::pacing_rate_index ( 240 ) ) == 240 && workshop::pacing_rate_index ( 77 ) == 0, "rates have names, and one not offered falls back to unlimited" );

}

void tests::pacing_game_view_sets_stats_and_rate ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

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

	made.stats.fps = 59.6f;
	made.stats.ms = 16.7f;
	made.stats.worst_ms = 21.3f;

	stock::list < stock::text > lines;

	workshop::views_game_stats_lines ( made, 12, lines );
	report.expect ( lines.count ( ) == GAME_STATS_LINES && lines [ 0 ] == "60 fps  (cap 144)" && lines [ 1 ] == "16.7 ms a frame, slowest 21.3 ms" && lines [ 2 ] == "12 entities", "the stats read the rate, the frame times and the entities" );

}

void tests::pacing_tests ( suite& into ) {

	into.add ( "pacing_counts_frames_and_keeps_time", pacing_counts_frames_and_keeps_time );
	into.add ( "pacing_game_view_sets_stats_and_rate", pacing_game_view_sets_stats_and_rate );

}