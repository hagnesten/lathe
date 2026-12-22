#include "workshop/pacing/pacing.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void workshop::pacing_register ( action_registry& registry ) {

	const stock::text rates = actions_choices ( PACING_RATES, [ ] ( int32_t i ) { return pacing_rate_name ( pacing_rate_value ( i ) ); } );
	const stock::text shapes = actions_choices ( PACING_SHAPES, pacing_shape_name );
	const action_row rows [ ] = {
		{
			.name = "game_stats",
			.title = "Show stats",
			.description = "Shows the profiler's frames a second, frame and tick times, draw calls, triangles, entities and costliest systems over the Game view.",
			.menu = "Play/Show stats",
			.keywords = "fps frames per second frame time performance counter stats overlay",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = pacing_stats,
			.arguments = { { .name = "shown", .kind = argument_kind::CHOICE, .tip = "on or off; switches them over when left out", .choices = "on off" } }
		},
		{
			.name = "game_frame_rate",
			.title = "Frame rate",
			.description = "Caps how many frames a second the editor draws, which also spares the processor and the graphics card; the game's own ticks stay at the project's tick rate.",
			.menu = "Play/Frame rate",
			.keywords = "fps cap limit frame rate vsync smooth power",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = pacing_rate,
			.arguments = { { .name = "fps", .kind = argument_kind::CHOICE, .tip = "unlimited draws as fast as the screen takes frames", .required = true, .choices = rates.get ( ) } }
		},
		{
			.name = "game_aspect",
			.title = "Game view aspect",
			.description = "Shapes the Game view like a screen the game may run on: the project's window, the whole view, or a common aspect such as 16:9, 4:3, 21:9 or a 9:16 phone held upright.",
			.menu = "Play/Aspect",
			.keywords = "aspect ratio resolution screen size phone portrait widescreen preview",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = pacing_shape,
			.arguments = { { .name = "aspect", .kind = argument_kind::CHOICE, .tip = "project keeps the project's window shape; free fills the view", .required = true, .choices = shapes.get ( ) } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::pacing_shape ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "aspect" );
	int32_t found = -1;

	for ( int32_t i = 0; wanted && i < PACING_SHAPES; i++ )
		if ( stock::text ( pacing_shape_name ( i ) ) == wanted )
			found = i;

	if ( !at.game_shape || found < 0 ) {

		out.message = stock::text ( at.game_shape ? "the aspect is project, free, 16:9, 16:10, 4:3, 21:9, 9:16 or 1:1" : "there is no Game view here" );

		return false;

	}

	*at.game_shape = found;
	out.message = stock::text ( stock::writer ( ).add ( "the Game view is shaped " ).add ( pacing_shape_title ( found ) ).get ( ) );

	return true;

}

const char* workshop::pacing_shape_name ( int32_t index ) {

	const char* names [ PACING_SHAPES ] = { "project", "free", "16:9", "16:10", "4:3", "21:9", "9:16", "1:1" };

	return index >= 0 && index < PACING_SHAPES ? names [ index ] : names [ 0 ];

}

const char* workshop::pacing_shape_title ( int32_t index ) {

	const char* titles [ PACING_SHAPES ] = { "Project window", "Free", "16:9", "16:10", "4:3", "21:9", "9:16 phone", "1:1" };

	return index >= 0 && index < PACING_SHAPES ? titles [ index ] : titles [ 0 ];

}

float workshop::pacing_shape_aspect ( int32_t index, const project* game, float width, float height ) {

	const float ratios [ PACING_SHAPES ] = { 0.0f, 0.0f, 16.0f / 9.0f, 16.0f / 10.0f, 4.0f / 3.0f, 21.0f / 9.0f, 9.0f / 16.0f, 1.0f };

	if ( index == 1 && width > 0.0f && height > 0.0f )
		return width / height;

	if ( index > 1 && index < PACING_SHAPES )
		return ratios [ index ];

	return game && game->width > 0 && game->height > 0 ? static_cast < float > ( game->width ) / static_cast < float > ( game->height ) : 16.0f / 9.0f;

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

int64_t workshop::pacing_next ( int64_t paced, int64_t now, int32_t fps ) {

	if ( fps <= 0 )
		return now;

	int64_t period = 1000000000ll / fps;
	int64_t next = paced + period;

	return next < now - period ? now : next;

}