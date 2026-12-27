#include "workshop/overlaying/overlaying.h"
#include "workshop/profiling/profiling.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"

void workshop::overlaying_count ( stock::writer& out, double value ) {

	if ( value >= 1.0e6 )
		out.fixed ( value / 1.0e6, 2 ).add ( " M" );
	else if ( value >= 1.0e4 )
		out.fixed ( value / 1.0e3, 1 ).add ( " k" );
	else
		out.number ( static_cast < int64_t > ( stock::round ( value ) ) );

}

void workshop::overlaying_left ( const tools::summary_frames& seen, stock::list < stock::text >& out ) {

	const char* const whys [ 3 ] = { " out of view, ", " too small, ", " behind" };
	const char* const kinds [ 2 ] = { " casters", " lamps" };
	stock::writer line;

	for ( int32_t i = 0; i < 2; i++ ) {

		double whole = seen.left [ static_cast < int32_t > ( tools::profile_left::CASTERS ) + i * 2 ];

		if ( whole <= 0.0 )
			continue;

		line.add ( line.empty ( ) ? "left out " : ", " );
		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::CASTERS_LEFT ) + i * 2 ] );
		line.add ( " of " );
		overlaying_count ( line, whole );
		line.add ( kinds [ i ] );

	}

	if ( !line.empty ( ) )
		out.push ( line.take ( ) );

	line.clear ( );

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::SHADOWS ) ] > 0.0 ) {

		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::SHADOWS ) ] );
		line.add ( " shadow pictures drawn, " );
		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::SHADOWS_KEPT ) ] );
		line.add ( " only where things move" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::CROWDED ) ] > 0.0 ) {

		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::CROWDED ) ] );
		line.add ( " lamps share three rays a pixel" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::FLAKES ) ] > 0.0 ) {

		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::FLAKES_LEFT ) ] );
		line.add ( " of " );
		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::FLAKES ) ] );
		line.add ( " flakes left out" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::FAR ) ] > 0.0 ) {

		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::FAR ) ] );
		line.add ( " far pictures for " );
		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::FAR_SPARED ) ] );
		line.add ( " triangles" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::TILES ) ] > 0.0 ) {

		line.add ( "lit by triangle in " );
		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::TILES ) ] );
		line.add ( " tiles" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::PICTURES ) ] > 0.0 ) {

		line.add ( "left out " ).number ( static_cast < int64_t > ( seen.left [ static_cast < int32_t > ( tools::profile_left::PICTURES_LEFT ) ] / 1048576.0 ) ).add ( " of " ).number ( static_cast < int64_t > ( seen.left [ static_cast < int32_t > ( tools::profile_left::PICTURES ) ] / 1048576.0 ) ).add ( " MB of pictures" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::MODELS ) ] > 0.0 ) {

		line.add ( "left out " ).number ( static_cast < int64_t > ( seen.left [ static_cast < int32_t > ( tools::profile_left::MODELS_LEFT ) ] / 1048576.0 ) ).add ( " of " ).number ( static_cast < int64_t > ( seen.left [ static_cast < int32_t > ( tools::profile_left::MODELS ) ] / 1048576.0 ) ).add ( " MB of models" );
		out.push ( line.take ( ) );
		line.clear ( );

	}

	if ( seen.left [ static_cast < int32_t > ( tools::profile_left::WEIGHED ) ] <= 0.0 )
		return;

	line.add ( "left out " );

	for ( int32_t i = 0; i < 3; i++ ) {

		overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::VIEW ) + i ] );
		line.add ( whys [ i ] );

	}

	line.add ( " of " );
	overlaying_count ( line, seen.left [ static_cast < int32_t > ( tools::profile_left::WEIGHED ) ] );
	out.push ( line.take ( ) );

}

int32_t workshop::overlaying_lines ( const shell& made, float share, stock::list < stock::text >& out ) {

	const profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	int32_t last = tools::capture_count ( capture ) - 1;
	tools::summary_frames seen;
	stock::writer rate;
	stock::writer times;
	stock::writer ticking;
	stock::writer drawing;
	stock::writer holding;

	out.clear ( );

	if ( last < 0 ) {

		out.push ( stock::text ( capture.recording ? "measuring frames" : state.paused ? "the profiler is paused" : "the profiler is off" ) );

		return 1;

	}

	tools::summary_recent ( capture, last, PROFILING_OVERLAY_FRAMES, seen );
	rate.number ( static_cast < int64_t > ( stock::round ( seen.fps ) ) ).add ( " fps" );

	if ( made.frame_cap > 0 )
		rate.add ( "  (cap " ).number ( made.frame_cap ).letter ( ')' );

	if ( !capture.recording )
		rate.add ( state.paused ? "  (paused)" : "  (stopped)" );

	times.fixed ( seen.frame_ms, 1 ).add ( " ms a frame, slowest " ).fixed ( seen.slowest_ms, 1 ).add ( " ms" );

	if ( seen.ticks > 0.0 ) {

		ticking.add ( "tick " );
		profiling_time ( ticking, static_cast < int64_t > ( seen.tick_ms * 1.0e6 ) );
		ticking.add ( ", " ).fixed ( seen.ticks, seen.ticks == stock::round ( seen.ticks ) ? 0 : 1 ).add ( " a frame" );

	} else {

		ticking.add ( made.play.playing ? made.play.paused ? "no ticks: the game is paused" : "no ticks this frame" : "no ticks: the game is stopped" );

	}

	overlaying_count ( drawing, seen.draws );
	drawing.add ( seen.draws == 1.0 ? " draw, " : " draws, " );
	overlaying_count ( drawing, seen.triangles );
	drawing.add ( " triangles" );

	if ( seen.gpu_seen ) {

		drawing.add ( ", graphics card " );
		profiling_time ( drawing, static_cast < int64_t > ( seen.gpu_ms * 1.0e6 ) );

	}

	if ( share < 1.0f )
		drawing.add ( ", 3D at " ).number ( static_cast < int64_t > ( stock::round ( share * 100.0f ) ) ).letter ( '%' );

	holding.number ( seen.entities ).add ( seen.entities == 1 ? " entity, " : " entities, " );
	profiling_bytes ( holding, seen.memory );
	out.push ( rate.take ( ) );
	out.push ( times.take ( ) );
	out.push ( ticking.take ( ) );
	out.push ( drawing.take ( ) );
	overlaying_left ( seen, out );
	out.push ( holding.take ( ) );

	int32_t common = out.count ( );

	for ( int32_t i = 0; i < seen.systems.count ( ) && i < OVERLAYING_SYSTEMS; i++ ) {

		stock::writer system;

		system.add ( tools::capture_name_text ( capture, seen.systems [ i ].name ) ).add ( "  " );
		profiling_time ( system, seen.systems [ i ].total );
		out.push ( system.take ( ) );

	}

	return common;

}

void workshop::overlaying_draw ( const shell& made, graphics::canvas& paint, float right, float y ) {

	if ( !made.font )
		return;

	stock::list < stock::text > lines;
	stock::list < fonts::text_layout > laid;
	fonts::text_style style;
	float widest = 0.0f;
	float line = 0.0f;
	const float shade [ 4 ] = { 0.09f, 0.1f, 0.13f, 0.88f };
	const float edge [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.14f };
	const float bright [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float soft [ 4 ] = { 0.78f, 0.8f, 0.84f, 1.0f };
	const float system [ 4 ] = { 0.62f, 0.8f, 1.0f, 1.0f };

	style.size = made.look.text;

	int32_t common = overlaying_lines ( made, paint.smallest, lines );

	for ( const stock::text& one : lines ) {

		fonts::text_layout made_line;

		fonts::layout_text ( *made.font, one.get ( ), one.size ( ), style, made_line );
		widest = stock::max ( widest, made_line.width );
		line = stock::max ( line, made_line.line_height );
		laid.push ( made_line );

	}

	float pad = made.look.space;
	float box_w = stock::ceil ( widest ) + pad * 2.0f;
	float box_h = line * static_cast < float > ( laid.count ( ) ) + pad * 2.0f;
	float x = stock::round ( right - box_w );

	graphics::canvas_rounded ( paint, x, y, box_w, box_h, made.look.radius, shade );
	graphics::canvas_frame ( paint, x, y, box_w, box_h, made.look.radius, 1.0f, edge );

	for ( int32_t i = 0; i < laid.count ( ); i++ )
		graphics::canvas_text ( paint, *made.font, made.ui.face, made.look.text, laid [ i ], x + pad, y + pad + line * static_cast < float > ( i ), i == 0 ? bright : i >= common ? system : soft );

}