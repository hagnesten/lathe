#include "workshop/pacing/pacing.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void workshop::pacing_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument shown = actions_argument ( "shown", argument_kind::CHOICE, "on or off; switches them over when left out", false, "" );
	action_argument rate = actions_argument ( "fps", argument_kind::CHOICE, "unlimited draws as fast as the screen takes frames", true, nullptr );

	shown.choices.push ( stock::text ( "on" ) );
	shown.choices.push ( stock::text ( "off" ) );

	for ( int32_t i = 0; i < PACING_RATES; i++ )
		rate.choices.push ( pacing_rate_name ( pacing_rate_value ( i ) ) );

	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;
	made.arguments.push ( shown );
	made.name = stock::text ( "game_stats" );
	made.title = stock::text ( "Show stats" );
	made.description = stock::text ( "Shows frames a second, the time a frame takes, the slowest frame lately and the entities in the world over the Game view." );
	made.menu = stock::text ( "Play/Show stats" );
	made.keywords = stock::text ( "fps frames per second frame time performance counter stats overlay" );
	made.run = pacing_stats;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( rate );
	made.name = stock::text ( "game_frame_rate" );
	made.title = stock::text ( "Frame rate" );
	made.description = stock::text ( "Caps how many frames a second the editor draws, which also spares the processor and the graphics card; the game's own ticks stay at 60 a second." );
	made.menu = stock::text ( "Play/Frame rate" );
	made.keywords = stock::text ( "fps cap limit frame rate vsync smooth power" );
	made.run = pacing_rate;
	actions_register ( registry, made, why );

}

bool workshop::pacing_stats ( action_context& at, const action_values& given, action_result& out ) {

	const char* shown = given.get ( "shown" );

	if ( !at.stats_shown ) {

		out.message = stock::text ( "there is no Game view here" );

		return false;

	}

	if ( shown && shown [ 0 ] && !( stock::text ( shown ) == "on" ) && !( stock::text ( shown ) == "off" ) ) {

		out.message = stock::text ( "stats are on or off" );

		return false;

	}

	*at.stats_shown = shown && shown [ 0 ] ? stock::text ( shown ) == "on" : !*at.stats_shown;
	out.message = stock::text ( *at.stats_shown ? "showing stats over the Game view" : "stats hidden" );

	return true;

}

bool workshop::pacing_rate ( action_context& at, const action_values& given, action_result& out ) {

	const char* fps = given.get ( "fps" );
	int32_t found = -1;

	for ( int32_t i = 0; fps && i < PACING_RATES; i++ )
		if ( pacing_rate_name ( pacing_rate_value ( i ) ) == fps )
			found = i;

	if ( !at.frame_cap || found < 0 ) {

		out.message = stock::text ( at.frame_cap ? "the frame rate is unlimited, 30, 60, 120, 144 or 240" : "there is no editor window here" );

		return false;

	}

	*at.frame_cap = pacing_rate_value ( found );
	out.message = stock::text ( stock::writer ( ).add ( "drawing at " ).add ( pacing_rate_name ( *at.frame_cap ) ).add ( *at.frame_cap > 0 ? " frames a second at most" : " frames a second" ).get ( ) );

	return true;

}

int32_t workshop::pacing_rate_value ( int32_t index ) {

	const int32_t rates [ PACING_RATES ] = { 0, 30, 60, 120, 144, 240 };

	return index >= 0 && index < PACING_RATES ? rates [ index ] : 0;

}

int32_t workshop::pacing_rate_index ( int32_t fps ) {

	for ( int32_t i = 0; i < PACING_RATES; i++ )
		if ( pacing_rate_value ( i ) == fps )
			return i;

	return 0;

}

stock::text workshop::pacing_rate_name ( int32_t fps ) {

	if ( fps <= 0 )
		return stock::text ( "unlimited" );

	return stock::text ( stock::writer ( ).number ( fps ).get ( ) );

}

void workshop::pacing_count ( frame_stats& stats, double now, double frame_seconds ) {

	if ( stats.window_start < 0.0 ) {

		stats.window_start = now;

		return;

	}

	stats.frames++;
	stats.spent += frame_seconds;
	stats.longest = stock::max ( stats.longest, frame_seconds );

	double passed = now - stats.window_start;

	if ( passed < PACING_WINDOW )
		return;

	stats.fps = static_cast < float > ( static_cast < double > ( stats.frames ) / passed );
	stats.ms = static_cast < float > ( stats.spent / static_cast < double > ( stats.frames ) * 1000.0 );
	stats.worst_ms = static_cast < float > ( stats.longest * 1000.0 );
	stats.window_start = now;
	stats.frames = 0;
	stats.spent = 0.0;
	stats.longest = 0.0;

}

int64_t workshop::pacing_next ( int64_t paced, int64_t now, int32_t fps ) {

	if ( fps <= 0 )
		return now;

	int64_t period = 1000000000ll / fps;
	int64_t next = paced + period;

	return next < now - period ? now : next;

}