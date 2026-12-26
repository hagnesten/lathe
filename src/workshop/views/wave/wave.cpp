#include "workshop/views/wave/wave.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/profiler/profiler.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/tone/tone.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/viewport/viewport.h"
#include "sound/mixing/levels/levels.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_wave ( shell& made ) {

	gui::context& ui = made.ui;
	cutting_sheet& sheet = made.cutting;
	int32_t box = gui::panel ( ui, "wave", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	cutting_look ( sheet, made.at ? made.at->game : nullptr );
	views_wave_bar ( made, wanted );

	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ box ].id );
	float side = room ? stock::clamp ( stock::round ( room->width * TONE_SIDE_SHARE ), TONE_SIDE_LEAST, TONE_SIDE ) : TONE_SIDE;
	int32_t body = gui::row ( ui, "wave body", made.look.space );

	gui::grow ( ui, body, 1.0f );

	int32_t picture = gui::viewport ( ui, "wave picture", views_wave_draw, &made );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ picture ].id );

	gui::grow ( ui, picture, 1.0f );
	ui.nodes [ picture ].want_width = 1.0f;

	if ( sheet.ready )
		views_wave_side ( made, side, wanted );

	gui::end ( ui );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );
	else if ( before && sheet.ready )
		views_wave_pointer ( made, views_wave_box ( made, before->x, before->y, before->width, before->height ) );

}

stock::text workshop::views_wave_line ( const shell& made, const char* action ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( made.cutting.path ) ).add ( made.cutting.quiet && stock::equal ( action, "sound_cut" ) ? " quiet=true" : "" ).take ( );

}

void workshop::views_wave_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	cutting_sheet& sheet = made.cutting;
	int32_t bar = gui::row ( ui, "wave bar", made.look.space );

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::size ( ui, bar, 0.0f, made.look.control_height );

	if ( sheet.path.empty ( ) ) {

		gui::label ( ui, "No sound is open", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	bool plays = trying_plays ( made.trying, sheet.path );

	if ( views_space_tool_button ( made, plays ? "Stop sound" : "Play sound", plays ? "sound_try_stop" : "sound_try", plays ? gui::glyph::STOP : gui::glyph::PLAY, false ) )
		wanted = plays ? stock::text ( "sound_try_stop" ) : stock::writer ( ).add ( "sound_try path=" ).add ( actions_quoted ( sheet.path ) ).add ( sheet.loops ? " loop=true" : "" ).take ( );

	if ( views_space_mode_button ( made, "Loop", sheet.loops ) )
		sheet.loops = !sheet.loops;

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Play around its loop until it is stopped" );

	if ( views_space_mode_button ( made, "Snap", sheet.quiet ) )
		sheet.quiet = !sheet.quiet;

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Cuts and loop ends move to the nearest place within 10 ms where the sound crosses silence" );

	if ( views_space_mode_button ( made, "Fit", false ) ) {

		sheet.first = 0.0;
		sheet.across = sheet.source.seconds ( );

	}

	gui::tip ( ui, ui.nodes.count ( ) - 1, "Show all of the sound; the wheel zooms" );

	int32_t said = gui::label ( ui, sheet.problem.empty ( ) ? sheet.path.get ( ) : sheet.problem.get ( ), sheet.problem.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::DANGER );

	views_mixer_fill ( ui, said );
	ui.nodes [ said ].cut_end = true;
	gui::end ( ui );

}

void workshop::views_wave_number ( shell& made, const char* words, const char* name, double& value, const char* none, stock::text& wanted ) {

	bool gain = stock::equal ( name, "gain" );
	float shown = static_cast < float > ( value );
	mixer_dial how;

	how.least = gain ? static_cast < float > ( CUTS_GAIN_LEAST ) : 0.0f;
	how.most = gain ? static_cast < float > ( CUTS_GAIN_MOST ) : static_cast < float > ( made.cutting.source.seconds ( ) );
	how.fine = !gain;
	how.none = none;
	how.line = stock::writer ( ).add ( views_wave_line ( made, "sound_cut" ) ).letter ( ' ' ).add ( name ).letter ( '=' ).take ( );
	views_mixer_named ( made, words );
	views_mixer_dial ( made, name, shown, how, wanted );
	gui::end ( made.ui );

	if ( shown != static_cast < float > ( value ) )
		value = static_cast < double > ( shown );

}

void workshop::views_wave_fact ( shell& made, const char* words, const stock::text& value, gui::tone tone ) {

	views_mixer_named ( made, words );
	gui::label ( made.ui, value.get ( ), tone );
	gui::end ( made.ui );

}

void workshop::views_wave_side ( shell& made, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	cutting_sheet& sheet = made.cutting;
	content::sound_cut& cut = sheet.laid;
	double length = sheet.source.seconds ( );
	bool looped = cut.loop_end > cut.loop_start;
	int32_t side = gui::scroller ( ui, "wave side", made.look.space_small );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );
	gui::label ( ui, "Cut" );
	views_wave_number ( made, "Start, s", "start", cut.start, nullptr, wanted );
	views_wave_number ( made, "End, s", "end", cut.end, "File end", wanted );
	views_wave_number ( made, "Fade in, s", "fade_in", cut.fade_in, nullptr, wanted );
	views_wave_number ( made, "Fade out, s", "fade_out", cut.fade_out, nullptr, wanted );
	views_wave_number ( made, "Gain, dB", "gain", cut.gain, nullptr, wanted );
	gui::label ( ui, "Loop" );

	if ( looped ) {

		views_wave_number ( made, "From, s", "loop_start", cut.loop_start, nullptr, wanted );
		views_wave_number ( made, "To, s", "loop_end", cut.loop_end, nullptr, wanted );

	}

	gui::row ( ui, "wave loop buttons", made.look.space );

	if ( shell_button ( made, looped ? "Remove loop" : "Loop what is kept", "sound_cut" ) )
		wanted = stock::writer ( ).add ( views_wave_line ( made, "sound_cut" ) ).add ( " loop_start=" ).real ( looped ? 0.0 : cut.start ).add ( " loop_end=" ).real ( looped ? 0.0 : cutting_end ( cut, length ) ).take ( );

	gui::end ( ui );
	gui::label ( ui, "Sound" );
	views_wave_fact ( made, "Kept", stock::writer ( ).fixed ( cutting_end ( cut, length ) - cut.start, 3 ).add ( " s" ).take ( ) );
	views_wave_fact ( made, "Whole file", stock::writer ( ).fixed ( length, 3 ).add ( " s" ).take ( ) );
	views_wave_fact ( made, "Loudest", sheet.loudest > 0.0f ? stock::writer ( ).fixed ( static_cast < double > ( sound::gain_to_decibels ( sheet.loudest ) ), 1 ).add ( " dB" ).take ( ) : stock::text ( "Silent" ), sheet.loudest > 1.0f ? gui::tone::DANGER : gui::tone::TEXT );
	views_wave_fact ( made, "Rate", stock::writer ( ).number ( sheet.source.sample_rate ).add ( " Hz" ).take ( ) );
	views_wave_fact ( made, "Channels", stock::writer ( ).number ( sheet.source.channels ).take ( ) );

	if ( !content::cuts_words ( sheet.file ).empty ( ) ) {

		gui::row ( ui, "wave clear", made.look.space );

		if ( shell_button ( made, "Play it whole", "sound_cut_clear" ) )
			wanted = views_wave_line ( made, "sound_cut_clear" );

		gui::end ( ui );

	}

	gui::end ( ui );

}

workshop::wave_box workshop::views_wave_box ( const shell& made, float x, float y, float width, float height ) {

	return { x, y, width, height, y + WAVE_RULER, y + height - WAVE_LOOPS, made.cutting.first, stock::max ( made.cutting.across, 1.0e-6 ) };

}

float workshop::views_wave_x ( const wave_box& box, double second ) {

	return box.x + static_cast < float > ( stock::clamp ( ( second - box.first ) / box.across, -1.0, 2.0 ) * static_cast < double > ( box.width ) );

}

double workshop::views_wave_second ( const wave_box& box, float x ) {

	return box.first + static_cast < double > ( x - box.x ) / static_cast < double > ( box.width ) * box.across;

}

void workshop::views_wave_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const cutting_sheet& sheet = made.cutting;

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !sheet.ready ) {

		if ( sheet.path.empty ( ) )
			views_scene_words ( made, paint, "Open a sound with a double click in Content", x + made.look.space_large, y + made.look.space_large, gui::style_color ( made.look, gui::tone::TEXT_DIM ) );

		return;

	}

	wave_box box = views_wave_box ( made, x, y, width, height );
	float lane = stock::floor ( ( box.bottom - box.top ) / static_cast < float > ( sheet.source.channels ) );

	graphics::canvas_clip_push ( paint, x, y, width, height );
	views_wave_draw_ruler ( made, paint, box );

	for ( int32_t c = 0; c < sheet.source.channels; c++ )
		views_wave_draw_lane ( made, paint, box, c, box.top + lane * static_cast < float > ( c ), lane );

	views_wave_draw_marks ( made, paint, box );
	graphics::canvas_clip_pop ( paint );

}

void workshop::views_wave_draw_ruler ( shell& made, graphics::canvas& paint, const wave_box& box ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	double least = box.across * WAVE_TICK_GAP / static_cast < double > ( box.width );
	double step = 1.0e-6;
	int32_t decimals = 6;

	for ( int32_t i = 0; step < least; i++ ) {

		step *= i % 3 == 1 ? 2.5 : 2.0;
		decimals -= i % 3 == 2 ? 1 : 0;

	}

	graphics::canvas_rectangle ( paint, box.x, box.y, box.width, WAVE_RULER, gui::style_color ( made.look, gui::tone::RAISED ) );

	for ( double n = stock::floor ( box.first / step ); n * step <= box.first + box.across; n += 1.0 ) {

		float tick = stock::round ( views_wave_x ( box, n * step ) );

		graphics::canvas_rectangle ( paint, tick, box.y + WAVE_RULER - 6.0f, 1.0f, 5.0f, dim );
		graphics::canvas_rectangle ( paint, tick, box.top, 1.0f, box.bottom - box.top, border );
		views_scene_words ( made, paint, stock::writer ( ).fixed ( n * step, stock::max ( decimals, 0 ) ).take ( ).get ( ), tick + 3.0f, views_words_top ( made, box.y, WAVE_RULER ), dim );

	}

}

void workshop::views_wave_draw_lane ( shell& made, graphics::canvas& paint, const wave_box& box, int32_t channel, float top, float height ) {

	const cutting_sheet& sheet = made.cutting;
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* faint = gui::style_color ( made.look, gui::tone::RAISED );
	double length = sheet.source.seconds ( );
	double rate = sheet.source.sample_rate;
	float gain = sheet.raise * sound::decibels_to_gain ( static_cast < float > ( sheet.laid.gain ) );
	float middle = stock::round ( top + height * 0.5f );
	float half = stock::floor ( height * 0.5f ) - 2.0f;
	double before = 0.0;

	graphics::canvas_rectangle ( paint, box.x, middle, box.width, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	if ( channel > 0 )
		graphics::canvas_rectangle ( paint, box.x, top, box.width, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

	for ( float column = 0.0f; column < box.width; column += 1.0f ) {

		double from = views_wave_second ( box, box.x + column );
		double to = views_wave_second ( box, box.x + column + 1.0f );
		int32_t first = static_cast < int32_t > ( from * rate );
		int32_t last = stock::max ( static_cast < int32_t > ( to * rate ), first + 1 );
		float level = cutting_level ( sheet.laid, length, ( from + to ) * 0.5 ) * gain;
		float low = 0.0f;
		float high = 0.0f;

		if ( first >= sheet.source.frames )
			break;

		cutting_span ( sheet, channel, column > 0.0f ? stock::min ( first, stock::max ( static_cast < int32_t > ( before * rate ), first - 1 ) ) : first, last, low, high );
		before = from;

		for ( int32_t layer = level > 0.0f ? 1 : 0; layer >= 0; layer-- ) {

			float times = level > 0.0f ? layer == 1 ? 1.0f : level : 1.0f;
			float over = stock::round ( stock::clamp ( high * times, -1.0f, 1.0f ) * half );
			float under = stock::round ( stock::clamp ( low * times, -1.0f, 1.0f ) * half );
			bool shaped = level > 0.0f && layer == 0;

			if ( level == 1.0f && layer == 1 )
				continue;

			graphics::canvas_rectangle ( paint, box.x + column, middle - over, 1.0f, over - under + 1.0f, shaped ? accent : faint );

		}

	}

}

void workshop::views_wave_draw_marks ( shell& made, graphics::canvas& paint, const wave_box& box ) {

	const cutting_sheet& sheet = made.cutting;
	const content::sound_cut& cut = sheet.laid;
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	double end = cutting_end ( cut, sheet.source.seconds ( ) );
	float left = stock::round ( views_wave_x ( box, cut.start ) );
	float right = stock::round ( views_wave_x ( box, end ) );
	float rise = stock::round ( views_wave_x ( box, cut.start + cut.fade_in ) );
	float fall = stock::round ( views_wave_x ( box, end - cut.fade_out ) );
	float top = box.top + WAVE_GRIP * 0.5f;

	graphics::canvas_rectangle ( paint, box.x, box.bottom, box.width, WAVE_LOOPS, gui::style_color ( made.look, gui::tone::RAISED ) );

	if ( cut.fade_in > 0.0 )
		graphics::canvas_line ( paint, left, box.bottom, rise, top, 1.5f, text );

	if ( cut.fade_out > 0.0 )
		graphics::canvas_line ( paint, fall, top, right, box.bottom, 1.5f, text );

	graphics::canvas_rectangle ( paint, left, box.top, 1.0f, box.bottom - box.top, text );
	graphics::canvas_rectangle ( paint, right - 1.0f, box.top, 1.0f, box.bottom - box.top, text );
	graphics::canvas_rectangle ( paint, rise - ( cut.fade_in > 0.0 ? WAVE_GRIP * 0.5f : 0.0f ), box.top, WAVE_GRIP, WAVE_GRIP, text );
	graphics::canvas_rectangle ( paint, fall - ( cut.fade_out > 0.0 ? WAVE_GRIP * 0.5f : WAVE_GRIP ), box.top, WAVE_GRIP, WAVE_GRIP, text );

	if ( cut.loop_end > cut.loop_start ) {

		float from = stock::round ( views_wave_x ( box, cut.loop_start ) );
		float to = stock::round ( views_wave_x ( box, cut.loop_end ) );

		graphics::canvas_rectangle ( paint, from, box.bottom, stock::max ( to - from, 1.0f ), WAVE_LOOPS, accent );
		graphics::canvas_rectangle ( paint, from, box.top, 1.0f, box.bottom - box.top, accent );
		graphics::canvas_rectangle ( paint, to - 1.0f, box.top, 1.0f, box.bottom - box.top, accent );

	} else {

		views_profiler_words ( made, paint, "Drag here to mark a loop", box.x + made.look.space, views_words_top ( made, box.bottom, WAVE_LOOPS ), dim, box.width - made.look.space * 2.0f );

	}

	double now = trying_plays ( made.trying, sheet.path ) ? trying_second ( made.trying ) : -1.0;

	if ( now >= 0.0 )
		graphics::canvas_rectangle ( paint, stock::round ( views_wave_x ( box, sheet.file.start + now ) ), box.y, 1.0f, box.height, text );

}

workshop::cutting_grip workshop::views_wave_grip ( const shell& made, const wave_box& box, float px, float py ) {

	const content::sound_cut& cut = made.cutting.laid;
	double end = cutting_end ( cut, made.cutting.source.seconds ( ) );
	bool looped = cut.loop_end > cut.loop_start;
	bool strip = py >= box.bottom;
	bool high = !strip && py < box.top + WAVE_GRIP * 1.5f;
	double places [ 2 ] = { strip ? cut.loop_start : high ? cut.start + cut.fade_in : cut.start, strip ? cut.loop_end : high ? end - cut.fade_out : end };
	cutting_grip grips [ 2 ] = { strip ? cutting_grip::LOOP_START : high ? cutting_grip::FADE_IN : cutting_grip::START, strip ? cutting_grip::LOOP_END : high ? cutting_grip::FADE_OUT : cutting_grip::END };
	float reach = high ? WAVE_GRIP : WAVE_REACH;
	float near = stock::abs ( views_wave_x ( box, places [ 0 ] ) - px );
	float far = stock::abs ( views_wave_x ( box, places [ 1 ] ) - px );

	if ( py < box.top )
		return cutting_grip::PAN;

	if ( ( !strip || looped ) && stock::min ( near, far ) <= reach )
		return grips [ near <= far ? 0 : 1 ];

	return strip ? cutting_grip::LOOP : cutting_grip::PAN;

}

void workshop::views_wave_drag ( shell& made, const wave_box& box ) {

	cutting_sheet& sheet = made.cutting;
	content::sound_cut& cut = sheet.laid;
	double length = sheet.source.seconds ( );
	double end = cutting_end ( sheet.file, length );
	double least = 1.0 / sheet.source.sample_rate;
	double at = stock::clamp ( views_wave_second ( box, made.ui.pointer.x ), 0.0, length );
	double from = views_wave_second ( box, sheet.drag_x );

	if ( sheet.grip == cutting_grip::PAN ) {

		sheet.first = stock::clamp ( sheet.first - static_cast < double > ( made.ui.pointer.x - sheet.drag_x ) / static_cast < double > ( box.width ) * box.across, 0.0, length - sheet.across );
		sheet.drag_x = made.ui.pointer.x;

		return;

	}

	cut = sheet.file;

	if ( stock::abs ( made.ui.pointer.x - sheet.drag_x ) < WAVE_DRAG_START )
		return;

	if ( sheet.grip == cutting_grip::START )
		cut.start = stock::min ( at, end - least );
	else if ( sheet.grip == cutting_grip::END )
		cut.end = stock::max ( at, cut.start + least );
	else if ( sheet.grip == cutting_grip::FADE_IN )
		cut.fade_in = stock::clamp ( at - cut.start, 0.0, end - cut.fade_out - cut.start );
	else if ( sheet.grip == cutting_grip::FADE_OUT )
		cut.fade_out = stock::clamp ( end - at, 0.0, end - cut.start - cut.fade_in );
	else if ( sheet.grip == cutting_grip::LOOP_START )
		cut.loop_start = stock::clamp ( at, cut.start, cut.loop_end - least );
	else if ( sheet.grip == cutting_grip::LOOP_END )
		cut.loop_end = stock::clamp ( at, cut.loop_start + least, end );
	else {

		cut.loop_start = stock::clamp ( stock::min ( from, at ), cut.start, end );
		cut.loop_end = stock::clamp ( stock::max ( from, at ), cut.start, end );

	}

	cutting_fit ( cut, length );

}

void workshop::views_wave_drop ( shell& made ) {

	cutting_sheet& sheet = made.cutting;
	stock::writer line;
	bool moved = false;

	sheet.grip = cutting_grip::NONE;
	line.add ( views_wave_line ( made, "sound_cut" ) );

	for ( int32_t i = 0; i < CUTS_FIELDS; i++ ) {

		double value = content::cuts_field ( sheet.laid, i );

		if ( value == content::cuts_field ( sheet.file, i ) )
			continue;

		moved = true;
		line.letter ( ' ' ).add ( content::cuts_names [ i ] ).letter ( '=' ).real ( stock::round ( value * 1000000.0 ) / 1000000.0 );

	}

	if ( !moved )
		return;

	shell_act ( made, line.take ( ).get ( ) );
	sheet.laid = sheet.file;
	cutting_look ( sheet, made.at->game );

}

void workshop::views_wave_zoom ( shell& made, const wave_box& box, double times, float px ) {

	cutting_sheet& sheet = made.cutting;
	double length = sheet.source.seconds ( );
	double at = views_wave_second ( box, px );
	double across = stock::clamp ( sheet.across * times, stock::min ( length, static_cast < double > ( WAVE_LEAST_FRAMES ) / sheet.source.sample_rate ), length );

	sheet.first = stock::clamp ( at - ( at - sheet.first ) * across / sheet.across, 0.0, length - across );
	sheet.across = across;

}

void workshop::views_wave_pointer ( shell& made, const wave_box& box ) {

	gui::context& ui = made.ui;
	cutting_sheet& sheet = made.cutting;
	bool over = gui::input_hits ( ui.pointer, box.x, box.y, box.width, box.height ) && !gui::nodes_over_block ( ui );

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		views_wave_zoom ( made, box, stock::pow ( WAVE_ZOOM, static_cast < double > ( ui.pointer.wheel ) ), ui.pointer.x );
		ui.wheel_used = true;

	}

	if ( sheet.grip != cutting_grip::NONE ) {

		views_wave_drag ( made, box );

		if ( !ui.pointer.down )
			views_wave_drop ( made );

		return;

	}

	if ( !over || !ui.pointer.down || ui.was_down )
		return;

	sheet.grip = views_wave_grip ( made, box, ui.pointer.x, ui.pointer.y );
	sheet.drag_x = ui.pointer.x;

}