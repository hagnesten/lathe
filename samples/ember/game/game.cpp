#include "samples/ember/game/game.h"
#include "stock/memory/allocator/allocator.h"
#include "samples/ember/pilot/pilot.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "graphics/offscreen/offscreen.h"
#include "fonts/builtin/pixel/pixel.h"
#include "image/png/png.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool ember::game_prepare ( game& state, const game_options& options, stock::text& why ) {

	state.options = options;
	state.play = stock::create < arena > ( );
	state.attract = stock::create < arena > ( );

	if ( !fonts::pixel_font_open ( state.font_bytes, state.font ) ) {

		why = stock::text ( "the pixel font could not be built" );

		return false;

	}

	uint64_t clock_seed = static_cast < uint64_t > ( os::clock_now ( ) );

	state.seed_next = options.seeded ? options.seed : clock_seed;
	state.attract_seed = clock_seed ^ 0x5A5A5A5Aull;
	arena_start ( *state.attract, state.attract_seed );

	if ( options.watch ) {

		stock::list < uint8_t > bytes;

		if ( os::file_load ( stock::text ( options.watch ), bytes ) != os::file_error::NONE || !replay_read ( bytes.data ( ), bytes.count ( ), state.watched ) ) {

			stock::writer problem;

			problem.add ( "cannot read the replay " ).add ( options.watch );
			why = stock::text ( problem.get ( ) );

			return false;

		}

		state.watching = true;

	}

	if ( !options.quiet && options.frames <= 0 && sounds_make ( state.bank ) )
		speaker_open ( state.voice );

	if ( options.frames <= 0 )
		state.pads_on = os::pads_start ( state.pads );

	if ( state.watching || options.pilot || options.frames > 0 )
		game_begin_play ( state );

	return true;

}

void ember::game_release ( game& state ) {

	os::pads_stop ( state.pads );
	state.pads_on = false;
	speaker_close ( state.voice );
	stock::destroy ( state.play );
	stock::destroy ( state.attract );
	state.play = nullptr;
	state.attract = nullptr;

}

ember::arena_input ember::game_keys ( const os::window* shown ) {

	arena_input keys;

	if ( !shown )
		return keys;

	auto held = [ shown ] ( os::key a, os::key b ) {

		return os::key_down ( shown, a ) || os::key_down ( shown, b );

	};

	int32_t across = ( held ( os::key::D, os::key::RIGHT ) ? 1 : 0 ) - ( held ( os::key::A, os::key::LEFT ) ? 1 : 0 );
	int32_t down = ( held ( os::key::S, os::key::DOWN ) ? 1 : 0 ) - ( held ( os::key::W, os::key::UP ) ? 1 : 0 );

	keys.move_x = static_cast < int8_t > ( across * 127 );
	keys.move_y = static_cast < int8_t > ( down * 127 );

	if ( held ( os::key::SPACE, os::key::SHIFT_LEFT ) || held ( os::key::SHIFT_RIGHT, os::key::J ) )
		keys.buttons |= ARENA_BUTTON_DASH;

	return keys;

}

ember::arena_input ember::game_input ( const game& state, const os::window* shown ) {

	arena_input given = game_keys ( shown );

	if ( !state.pads_on )
		return given;

	float x = static_cast < float > ( given.move_x ) / 127.0f;
	float y = static_cast < float > ( given.move_y ) / 127.0f;

	for ( const os::pad_seat& seat : state.pads.seats ) {

		if ( !seat.connected )
			continue;

		const os::pad_state& pad = seat.now;
		float stick_x = os::pad_value ( pad, os::pad_axis::LEFT_X );
		float stick_y = -os::pad_value ( pad, os::pad_axis::LEFT_Y );
		float length = stock::sqrt ( stick_x * stick_x + stick_y * stick_y );

		if ( length < GAME_DEAD_ZONE ) {

			stick_x = 0.0f;
			stick_y = 0.0f;

		} else {

			float scale = stock::min ( 1.0f, ( length - GAME_DEAD_ZONE ) / ( 1.0f - GAME_DEAD_ZONE ) ) / length;

			stick_x *= scale;
			stick_y *= scale;

		}

		if ( os::pad_held ( pad, os::pad_button::DPAD_LEFT ) || os::pad_held ( pad, os::pad_button::DPAD_RIGHT ) )
			stick_x = os::pad_held ( pad, os::pad_button::DPAD_LEFT ) ? -1.0f : 1.0f;

		if ( os::pad_held ( pad, os::pad_button::DPAD_UP ) || os::pad_held ( pad, os::pad_button::DPAD_DOWN ) )
			stick_y = os::pad_held ( pad, os::pad_button::DPAD_UP ) ? -1.0f : 1.0f;

		if ( stock::abs ( stick_x ) + stock::abs ( stick_y ) > stock::abs ( x ) + stock::abs ( y ) ) {

			x = stick_x;
			y = stick_y;

		}

		if ( os::pad_held ( pad, os::pad_button::SOUTH ) || os::pad_held ( pad, os::pad_button::RIGHT_SHOULDER ) || os::pad_held ( pad, os::pad_button::LEFT_SHOULDER ) || os::pad_held ( pad, os::pad_button::RIGHT_TRIGGER ) )
			given.buttons |= ARENA_BUTTON_DASH;

	}

	given.move_x = pilot_axis ( x );
	given.move_y = pilot_axis ( y );

	return given;

}

void ember::game_begin_play ( game& state ) {

	uint64_t seed = state.watching ? state.watched.seed : state.seed_next++;

	arena_start ( *state.play, seed );
	state.taped = replay ( );
	state.taped.seed = seed;
	state.tape_saved = false;
	state.dash_armed = false;
	state.watch_at = 0;
	state.new_best = false;
	state.screen = game_screen::PLAYING;

}

void ember::game_key ( game& state, os::window* shown, os::key pressed ) {

	if ( pressed == os::key::F11 ) {

		if ( state.fullscreen )
			os::window_leave_fullscreen ( shown );
		else
			os::window_fullscreen ( shown, os::window_monitor ( shown ).id );

		state.fullscreen = !state.fullscreen;

		return;

	}

	bool confirm = pressed == os::key::ENTER || pressed == os::key::NUMPAD_ENTER || pressed == os::key::SPACE;
	bool pause = pressed == os::key::ESCAPE || pressed == os::key::P || pressed == os::key::PAUSE;

	switch ( state.screen ) {

		case game_screen::TITLE:

			if ( confirm )
				game_begin_play ( state );
			else if ( pressed == os::key::ESCAPE )
				state.quit = true;

			break;

		case game_screen::PLAYING:

			if ( pause )
				state.screen = game_screen::PAUSED;

			break;

		case game_screen::PAUSED:

			if ( pause || confirm )
				state.screen = game_screen::PLAYING;
			else if ( pressed == os::key::Q ) {

				game_save_tape ( state );
				state.screen = game_screen::TITLE;

			}

			break;

		case game_screen::OVER:

			if ( confirm )
				game_begin_play ( state );
			else if ( pressed == os::key::ESCAPE )
				state.screen = game_screen::TITLE;

			break;

	}

}

void ember::game_button ( game& state, os::pad_button pressed ) {

	bool start = pressed == os::pad_button::START;
	bool confirm = start || pressed == os::pad_button::SOUTH;
	bool back = pressed == os::pad_button::EAST;

	switch ( state.screen ) {

		case game_screen::TITLE:

			if ( confirm )
				game_begin_play ( state );

			break;

		case game_screen::PLAYING:

			if ( start )
				state.screen = game_screen::PAUSED;

			break;

		case game_screen::PAUSED:

			if ( confirm )
				state.screen = game_screen::PLAYING;
			else if ( back ) {

				game_save_tape ( state );
				state.screen = game_screen::TITLE;

			}

			break;

		case game_screen::OVER:

			if ( confirm )
				game_begin_play ( state );
			else if ( back )
				state.screen = game_screen::TITLE;

			break;

	}

}

void ember::game_pads ( game& state, int64_t now ) {

	os::pads_poll ( state.pads, now );

	const os::pad_button watched [ 3 ] = { os::pad_button::START, os::pad_button::SOUTH, os::pad_button::EAST };

	for ( const os::pad_seat& seat : state.pads.seats )
		for ( os::pad_button one : watched )
			if ( os::pad_went_down ( seat, one ) )
				game_button ( state, one );

}

void ember::game_rumble ( game& state, uint32_t events ) {

	if ( !state.pads_on || events == 0 )
		return;

	int64_t now = os::clock_now ( );

	if ( events & ARENA_EVENT_OVER )
		os::pads_rumble_all ( state.pads, 1.0f, 0.7f, 450000000ll, now );
	else if ( events & ARENA_EVENT_HIT )
		os::pads_rumble_all ( state.pads, 0.75f, 0.35f, 180000000ll, now );
	else if ( events & ARENA_EVENT_LEVEL )
		os::pads_rumble_all ( state.pads, 0.0f, 0.3f, 120000000ll, now );

}

void ember::game_tick ( game& state, const arena_input& keys ) {

	state.ticks++;

	if ( state.screen == game_screen::TITLE ) {

		arena& show = *state.attract;

		arena_step ( show, pilot_choose ( show ) );

		if ( show.over && show.tick - show.over_tick >= GAME_TITLE_RESTART )
			arena_start ( show, ++state.attract_seed );

		speaker_hum ( state.voice, state.bank, 0.18f );

		return;

	}

	arena& play = *state.play;

	if ( state.screen == game_screen::PAUSED ) {

		speaker_hum ( state.voice, state.bank, 0.06f );

		return;

	}

	if ( state.screen == game_screen::OVER ) {

		arena_step ( play, arena_input ( ) );
		speaker_hum ( state.voice, state.bank, 0.1f );

		return;

	}

	arena_input given = keys;

	if ( state.watching ) {

		if ( state.watch_at >= state.watched.inputs.count ( ) ) {

			game_finish_play ( state );

			return;

		}

		given = state.watched.inputs [ state.watch_at++ ];

	} else if ( state.options.pilot || state.options.frames > 0 ) {

		given = pilot_choose ( play );

	} else if ( !state.dash_armed ) {

		if ( ( given.buttons & ARENA_BUTTON_DASH ) == 0 )
			state.dash_armed = true;
		else
			given.buttons &= static_cast < uint8_t > ( ~ARENA_BUTTON_DASH );

	}

	if ( !state.watching )
		state.taped.inputs.push ( given );

	arena_step ( play, given );
	speaker_events ( state.voice, state.bank, play );
	game_rumble ( state, play.events );
	speaker_hum ( state.voice, state.bank, 0.22f );

	if ( !state.watching && play.over && play.tick - play.over_tick >= GAME_OVER_DELAY )
		game_finish_play ( state );

}

void ember::game_finish_play ( game& state ) {

	arena& play = *state.play;

	state.screen = game_screen::OVER;
	state.new_best = play.score > state.best;
	state.best = stock::max ( state.best, play.score );

	if ( state.watching ) {

		stock::writer line;

		line.add ( arena_hash ( play ) == state.watched.hash ? "the replay matches its recording" : "the replay differs from its recording" ).add ( ", score " ).number ( play.score ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );

		return;

	}

	game_save_tape ( state );

}

void ember::game_save_tape ( game& state ) {

	if ( !state.options.record || state.watching || state.tape_saved || state.taped.inputs.empty ( ) )
		return;

	stock::list < uint8_t > bytes;
	stock::writer line;

	state.taped.hash = arena_hash ( *state.play );
	replay_write ( state.taped, bytes );

	if ( os::file_save ( stock::text ( state.options.record ), bytes ) == os::file_error::NONE )
		line.add ( "saved the replay to " ).add ( state.options.record ).add ( ", " ).number ( state.taped.inputs.count ( ) ).add ( " ticks\n" );
	else
		line.add ( "cannot write " ).add ( state.options.record ).letter ( '\n' );

	os::console_write ( line.get ( ), line.size ( ) );
	state.tape_saved = true;

}

void ember::game_draw ( game& state, graphics::canvas& paint, float blend, const paint_view& view ) {

	switch ( state.screen ) {

		case game_screen::TITLE:

			paint_arena ( paint, *state.attract, blend, view );
			paint_shade ( paint, view, 0.55f );
			game_draw_title ( paint, state.font, view, state.ticks, state.best );

			break;

		case game_screen::PLAYING:

			paint_arena ( paint, *state.play, blend, view );
			paint_hud ( paint, state.font, *state.play, view );

			if ( state.watching )
				game_draw_badge ( paint, state.font, view, "REPLAY" );
			else if ( state.options.pilot || state.options.frames > 0 )
				game_draw_badge ( paint, state.font, view, "AUTOPILOT" );

			break;

		case game_screen::PAUSED:

			paint_arena ( paint, *state.play, 1.0f, view );
			paint_hud ( paint, state.font, *state.play, view );
			paint_shade ( paint, view, 0.6f );
			game_draw_paused ( paint, state.font, view );

			break;

		case game_screen::OVER:

			paint_arena ( paint, *state.play, blend, view );
			paint_shade ( paint, view, 0.55f );
			game_draw_over ( paint, state.font, view, *state.play, state.best, state.new_best );

			break;

	}

}

void ember::game_draw_title ( graphics::canvas& paint, const fonts::face& font, const paint_view& view, int64_t ticks, int32_t best ) {

	const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	const float amber [ 4 ] = { 1.0f, 0.74f, 0.3f, 1.0f };
	float s = view.scale;
	float x = static_cast < float > ( view.width ) * 0.5f;
	float middle = view.top + ARENA_HEIGHT * 0.5f * s;
	float body = view.text;
	float pulse = 0.65f + 0.35f * stock::sin ( static_cast < float > ( ticks % 600 ) * 0.0628f );
	const float call [ 4 ] = { 1.0f, 0.74f, 0.3f, pulse };

	paint_words ( paint, font, "EMBER", paint_text_size ( view, 96.0f ), x, middle - 210.0f * s, paint_align::CENTER, amber );
	paint_words ( paint, font, "Gather sparks to stay warm. Keep clear of the cold drifters.", body, x, middle - 40.0f * s, paint_align::CENTER, pale );
	paint_words ( paint, font, "Press Enter or Space to start", body, x, middle + 20.0f * s, paint_align::CENTER, call );
	paint_words ( paint, font, "Move  WASD, arrows or stick     Dash  Space, Shift or A     Pause  Esc or Start", body, x, middle + 110.0f * s, paint_align::CENTER, dim );

	if ( best > 0 ) {

		stock::writer line;

		line.add ( "Best " ).number ( best );
		paint_words ( paint, font, line.get ( ), body, x, middle + 150.0f * s, paint_align::CENTER, dim );

	}

	paint_words ( paint, font, "Made with Lathe", body, x, view.top + ( ARENA_HEIGHT - 44.0f ) * s, paint_align::CENTER, dim );

}

void ember::game_draw_paused ( graphics::canvas& paint, const fonts::face& font, const paint_view& view ) {

	const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	float s = view.scale;
	float x = static_cast < float > ( view.width ) * 0.5f;
	float middle = view.top + ARENA_HEIGHT * 0.5f * s;

	paint_words ( paint, font, "PAUSED", paint_text_size ( view, 64.0f ), x, middle - 60.0f * s, paint_align::CENTER, pale );
	paint_words ( paint, font, "Enter or A to go on     Q or B to leave", view.text, x, middle + 30.0f * s, paint_align::CENTER, dim );

}

void ember::game_draw_over ( graphics::canvas& paint, const fonts::face& font, const paint_view& view, const arena& state, int32_t best, bool new_best ) {

	const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	const float amber [ 4 ] = { 1.0f, 0.74f, 0.3f, 1.0f };
	float s = view.scale;
	float x = static_cast < float > ( view.width ) * 0.5f;
	float middle = view.top + ARENA_HEIGHT * 0.5f * s;
	stock::writer score;
	stock::writer record;
	stock::writer facts;

	score.add ( "SCORE " ).number ( state.score );

	if ( new_best )
		record.add ( "NEW BEST" );
	else
		record.add ( "BEST " ).number ( best );

	facts.add ( "Level " ).number ( state.level ).add ( "     Sparks " ).number ( state.taken ).add ( "     " ).fixed ( static_cast < double > ( state.over_tick ) / ARENA_RATE, 1 ).add ( " s" );
	paint_words ( paint, font, "THE EMBER WENT OUT", paint_text_size ( view, 48.0f ), x, middle - 150.0f * s, paint_align::CENTER, amber );
	paint_words ( paint, font, score.get ( ), paint_text_size ( view, 32.0f ), x, middle - 60.0f * s, paint_align::CENTER, pale );
	paint_words ( paint, font, record.get ( ), view.text, x, middle - 10.0f * s, paint_align::CENTER, new_best ? amber : dim );
	paint_words ( paint, font, facts.get ( ), view.text, x, middle + 30.0f * s, paint_align::CENTER, dim );
	paint_words ( paint, font, "Enter or A to play again     Esc or B for the title", view.text, x, middle + 110.0f * s, paint_align::CENTER, pale );

}

void ember::game_draw_badge ( graphics::canvas& paint, const fonts::face& font, const paint_view& view, const char* words ) {

	const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
	float margin = stock::round ( 20.0f * view.scale );

	paint_words ( paint, font, words, view.text, view.left + margin, view.top + ARENA_HEIGHT * view.scale - margin - view.text, paint_align::LEFT, dim );

}

int32_t ember::game_run ( const game_options& options ) {

	stock::text why;
	game* state = stock::create < game > ( );

	auto fail = [ & ] ( const char* what ) {

		stock::writer line;

		line.add ( what ).add ( why ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );
		game_release ( *state );
		stock::destroy ( state );

		return 1;

	};

	if ( !game_prepare ( *state, options, why ) )
		return fail ( "Ember cannot start: " );

	gpu::device_options wanted;
	gpu::device on = gpu::device_open ( wanted, why );

	if ( !gpu::device_valid ( on ) )
		return fail ( "no GPU device: " );

	os::window_options shape;

	shape.title = "Ember";
	shape.width = 1280;
	shape.height = 720;
	shape.activate = options.frames <= 0;
	shape.focusable = options.frames <= 0;
	shape.behind = options.frames > 0;

	os::window* shown = os::window_open ( shape );
	os::window_native native = os::window_native_handle ( shown );
	gpu::surface_desc surface_wanted;

	surface_wanted.module = native.module;
	surface_wanted.window = native.handle;
	surface_wanted.mode = gpu::present_mode::MAILBOX;

	gpu::surface screen = gpu::surface_make ( on, surface_wanted );
	graphics::canvas paint;

	if ( screen.value == 0 || !graphics::canvas_start ( paint, on, gpu::surface_format ( on, screen ) ) ) {

		why = paint.problem.empty ( ) ? stock::text ( "the window surface could not be made" ) : paint.problem;
		graphics::canvas_stop ( paint );

		if ( screen.value )
			gpu::surface_destroy ( on, screen );

		os::window_close ( shown );
		gpu::device_close ( on );

		return fail ( "Ember cannot draw: " );

	}

	int64_t began = os::clock_now ( );
	int64_t previous = began;
	int64_t waiting = 0;
	int64_t frames = 0;

	while ( !state->quit ) {

		os::window_pump ( );

		os::event got;

		while ( os::event_next ( got ) ) {

			if ( got.kind == os::event_kind::CLOSE_REQUESTED )
				state->quit = true;
			else if ( got.kind == os::event_kind::KEY_DOWN && !got.repeat )
				game_key ( *state, shown, got.pressed );

		}

		if ( state->quit )
			break;

		int64_t now = os::clock_now ( );
		int32_t steps = 0;

		if ( state->pads_on )
			game_pads ( *state, now );

		waiting += now - previous;
		previous = now;

		if ( options.frames > 0 )
			waiting = GAME_TICK_NANOSECONDS;

		while ( waiting >= GAME_TICK_NANOSECONDS && steps < GAME_CATCH_UP ) {

			game_tick ( *state, game_input ( *state, shown ) );
			waiting -= GAME_TICK_NANOSECONDS;
			steps++;

		}

		if ( waiting >= GAME_TICK_NANOSECONDS )
			waiting = 0;

		float blend = static_cast < float > ( waiting ) / static_cast < float > ( GAME_TICK_NANOSECONDS );

		gpu::frame_begin ( on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 ) {

			int32_t width = gpu::surface_width ( on, screen );
			int32_t height = gpu::surface_height ( on, screen );
			paint_view view = paint_fit ( width, height );
			gpu::commands list = gpu::commands_begin ( on );
			gpu::pass_desc pass;

			graphics::canvas_begin ( paint, width, height );
			game_draw ( *state, paint, blend, view );
			graphics::canvas_upload ( paint, list );
			pass.colors [ 0 ].target = gpu::texture_view ( on, image );
			pass.colors [ 0 ].clear.real [ 0 ] = 0.03f;
			pass.colors [ 0 ].clear.real [ 1 ] = 0.032f;
			pass.colors [ 0 ].clear.real [ 2 ] = 0.04f;
			pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
			pass.color_count = 1;
			pass.width = width;
			pass.height = height;

			if ( gpu::pass_begin ( list, pass ) ) {

				graphics::canvas_draw ( paint, list );
				gpu::pass_end ( list );

			}

			gpu::commands_submit ( on, list );

		}

		gpu::frame_end ( on );
		frames++;

		if ( options.frames > 0 && frames >= options.frames )
			state->quit = true;

	}

	game_save_tape ( *state );

	if ( options.frames > 0 ) {

		stock::writer line;
		const arena& play = *state->play;

		line.number ( frames ).add ( " frames, " ).fixed ( static_cast < double > ( os::clock_now ( ) - began ) / 1e6 / static_cast < double > ( frames ), 3 ).add ( " ms average, tick " ).number ( play.tick ).add ( ", score " ).number ( play.score ).add ( ", level " ).number ( play.level ).add ( ", " ).add ( gpu::device_adapter ( on ).name ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );

	}

	gpu::wait_idle ( on );
	graphics::canvas_stop ( paint );
	gpu::surface_destroy ( on, screen );
	os::window_close ( shown );
	gpu::device_close ( on );
	game_release ( *state );
	stock::destroy ( state );

	return 0;

}

bool ember::game_picture_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	game_picture* picture = static_cast < game_picture* > ( given );
	paint_view view = paint_fit ( picture->width, picture->height );

	paint_arena ( paint, *picture->state, 1.0f, view );

	if ( picture->title ) {

		paint_shade ( paint, view, 0.55f );
		game_draw_title ( paint, *picture->font, view, 0, 0 );

	} else {

		paint_hud ( paint, *picture->font, *picture->state, view );

	}

	return true;

}

int32_t ember::game_shot ( const char* path, int32_t width, int32_t height, int32_t ticks, bool title, bool reference ) {

	stock::writer out;
	stock::list < uint8_t > font_bytes;
	fonts::face font;

	if ( !path || !fonts::pixel_font_open ( font_bytes, font ) ) {

		out.add ( "nothing to write, or the pixel font could not be built\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	arena* state = stock::create < arena > ( );

	arena_start ( *state, 7 );

	for ( int32_t i = 0; i < ticks && !state->over; i++ )
		arena_step ( *state, pilot_choose ( *state ) );

	gpu::device_options options;
	stock::text why;

	options.overlays_off = true;
	options.backend = reference ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;

	gpu::device on = gpu::device_open ( options, why );
	stock::list < uint8_t > pixels;
	bool drawn = false;

	if ( gpu::device_valid ( on ) ) {

		game_picture picture;
		const float clear [ 4 ] = { 0.03f, 0.032f, 0.04f, 1.0f };

		picture.state = state;
		picture.font = &font;
		picture.width = width;
		picture.height = height;
		picture.title = title;
		drawn = graphics::offscreen_draw ( on, width, height, clear, game_picture_fill, &picture, pixels, why );
		gpu::device_close ( on );

	}

	int32_t score = state->score;

	stock::destroy ( state );

	if ( !drawn ) {

		out.add ( "the shot failed: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	image::picture shot;
	stock::list < uint8_t > encoded;

	shot.create ( width, height, image::layout::RGBA8 );
	stock::bytes_copy ( shot.pixels, pixels.data ( ), shot.bytes ( ) );

	if ( !image::png_write ( shot, encoded ) || os::file_save ( stock::text ( path ), encoded ) != os::file_error::NONE ) {

		out.add ( "cannot write " ).add ( path ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	out.add ( "wrote " ).add ( path ).add ( ", " ).number ( width ).letter ( 'x' ).number ( height ).add ( ", score " ).number ( score ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}