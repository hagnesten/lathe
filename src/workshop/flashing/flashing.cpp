#include "workshop/flashing/flashing.h"
#include "workshop/playing/playing.h"
#include "workshop/networking/networking.h"
#include "gpu/device/device.h"
#include "play/picture/picture.h"
#include "play/session/session.h"
#include "stock/math/scalar/scalar.h"

void workshop::flashing_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "play_flashes",
		.title = "Check for flashes",
		.description = "Plays the game on for some ticks without a window and looks at each frame for what can harm players with photosensitive epilepsy: more than three flashes of light or of red within a second, and strong even stripes, over a large part of the screen. Lists each with its time and place. It finds the usual causes; it does not replace a certified test.",
		.menu = "Play/Preview/Check for flashes",
		.keywords = "photosensitive epilepsy seizure strobe flicker stripes pattern accessibility",
		.needs = ACTION_NEEDS_PLAYING,
		.journaled = false,
		.run = flashing_check,
		.arguments = {
			{ .name = "ticks", .kind = argument_kind::WHOLE, .tip = "How many ticks to play", .fallback = "600", .least = 1.0, .most = FLASHING_TICKS_MOST },
			{ .name = "every", .kind = argument_kind::WHOLE, .tip = "Look at every so many ticks; more is faster and can miss short flashes", .fallback = "1", .least = 1.0, .most = FLASHING_EVERY_MOST },
			{ .name = "draw", .kind = argument_kind::CHOICE, .tip = "What draws the frames when no window is open; the processor is much slower and needs no graphics card", .fallback = "card", .choices = "card processor" }
		}
	} );

}

bool workshop::flashing_look ( flashing_run& run, const uint8_t* rgba, int32_t width, int32_t height, double time ) {

	image::stripe_look look;

	if ( !image::flashes_add ( run.watch, rgba, width, height, time ) || !image::stripes_find ( rgba, width, height, look ) )
		return false;

	if ( !image::stripes_harmful ( look ) ) {

		run.stripes_open = false;

		return true;

	}

	if ( !run.stripes_open )
		run.striped.push ( striped_time { time, time, look.share } );

	striped_time& known = run.striped.back ( );

	run.stripes_open = true;
	known.to = time;
	known.share = stock::max ( known.share, look.share );

	return true;

}

const char* workshop::flashing_place ( const image::flash_found& one ) {

	const char* const names [ 9 ] = { "top left", "top", "top right", "left", "middle", "right", "bottom left", "bottom", "bottom right" };
	int32_t column = ( one.column + FLASHES_FIELD_ACROSS / 2 ) * 3 / FLASHES_ACROSS;
	int32_t row = ( one.row + FLASHES_FIELD_DOWN / 2 ) * 3 / FLASHES_DOWN;

	return names [ row * 3 + column ];

}

stock::text workshop::flashing_lines ( const flashing_run& run ) {

	stock::writer out;

	for ( const image::flash_found& one : run.watch.found ) {

		out.fixed ( one.from, 1 ).add ( " to " ).fixed ( one.to, 1 ).add ( " s: " );
		out.add ( one.kind == image::flash_kind::RED ? "red" : "light" ).add ( " flashes more than three times a second at the " ).add ( flashing_place ( one ) ).letter ( '\n' );

	}

	for ( const striped_time& one : run.striped )
		out.fixed ( one.from, 1 ).add ( " to " ).fixed ( one.to, 1 ).add ( " s: strong even stripes over " ).fixed ( static_cast < double > ( one.share ) * 100.0, 0 ).add ( " percent of the screen\n" );

	return out.take ( );

}

bool workshop::flashing_check ( action_context& at, const action_values& given, action_result& out ) {

	if ( playing_waits ( at, "play_flashes", given, out ) )
		return true;

	if ( at.network && at.network->running ) {

		out.message = stock::text ( "check for flashes with one player" );

		return false;

	}

	int64_t ticks = playing_whole ( given.get ( "ticks" ) );
	int64_t every = playing_whole ( given.get ( "every" ) );
	play::play_state& play = *at.play;
	flashing_run run;
	stock::list < uint8_t > pixels;
	gpu::device_options options;
	gpu::device own;
	int64_t began = play.ticks;
	double step = play::timing_step ( play.time );
	bool fine = true;

	options.overlays_off = true;
	options.backend = stock::equal ( given.get ( "draw" ), "processor" ) ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;
	playing_dress ( play.stage, at.game );

	if ( !gpu::device_valid ( gpu::device_now ( ) ) ) {

		own = gpu::device_open ( options, out.message );

		if ( !gpu::device_valid ( own ) ) {

			options.backend = gpu::backend_kind::REFERENCE;
			own = gpu::device_open ( options, out.message );

		}

	}

	for ( int64_t i = 0; i <= ticks && fine; i++ ) {

		if ( i > 0 && !play::play_tick ( play, nullptr ) ) {

			play.paused = true;
			out.message = stock::writer ( ).add ( "the game stopped at tick " ).number ( play.ticks ).add ( ": " ).add ( play.problem ).take ( );
			fine = false;

		}

		if ( fine && i % every == 0 )
			fine = play::play_picture ( play, FLASHING_WIDTH, FLASHING_HEIGHT, pixels, out.message ) && flashing_look ( run, pixels.data ( ), FLASHING_WIDTH, FLASHING_HEIGHT, static_cast < double > ( play.ticks - began ) * step );

	}

	if ( gpu::device_valid ( own ) )
		gpu::device_close ( own );

	out.value = flashing_lines ( run );

	if ( !fine )
		return false;

	int32_t found = run.watch.found.count ( ) + run.striped.count ( );
	stock::writer said;

	said.add ( "looked at " ).number ( run.watch.frames ).add ( " frames of " ).fixed ( static_cast < double > ( ticks ) * step, 1 ).add ( " s: " );

	if ( found == 0 )
		said.add ( "no harmful flashes or stripes" );
	else
		said.number ( found ).add ( found == 1 ? " thing that can harm" : " things that can harm" );

	out.message = said.take ( );

	return true;

}