#include "samples/ember/live/live.h"
#include "samples/ember/paint/paint.h"
#include "code/live/checks/checks.h"
#include "world/resources/resources.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool ember::live_request ( code::build_request& asked, stock::text& folder ) {

	stock::text sdk;

	if ( !code::build_sdk_folder ( sdk ) )
		return false;

	stock::text root = stock::path_parent ( stock::path_parent ( sdk ) );

	folder = stock::path_join ( root, "samples/ember/module" );
	asked = code::build_request ( );
	asked.name = stock::text ( "ember" );
	asked.folder = stock::path_join ( root, "build/modules/ember" );
	asked.sdk = sdk;

	return os::file_is_folder ( folder ) && code::build_gather_folder ( folder, asked );

}

bool ember::live_prepare ( live_game& state, const game_options& options, bool window, stock::text& why ) {

	state.options = options;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), state.tools ) ) {

		why = stock::text ( "clang and lld are needed to build Ember's modules; lathe doctor shows where they were looked for" );

		return false;

	}

	if ( !live_request ( state.asked, state.folder ) ) {

		why = stock::text ( "the SDK or samples/ember/module is not beside this program" );

		return false;

	}

	if ( options.modules ) {

		stock::text sdk = state.asked.sdk;

		state.folder = stock::text ( options.modules );
		state.asked = code::build_request ( );
		state.asked.name = stock::text ( "ember" );
		state.asked.sdk = sdk;
		state.asked.folder = stock::path_join ( state.folder, "../out" );
		code::build_gather_folder ( state.folder, state.asked );

	}

	if ( options.modules_out )
		state.asked.folder = stock::text ( options.modules_out );

	if ( !fonts::pixel_font_open ( state.font_bytes, state.font ) ) {

		why = stock::text ( "the pixel font could not be built" );

		return false;

	}

	state.in = stock::create < world::world > ( );
	world::world_start ( *state.in );
	code::live_start ( state.live, *state.in, state.plan );
	state.screen.font = &state.font;
	code::screen_output ( state.screen, state.live.host.output );
	state.live.host.output.listener = &state;
	state.live.host.output.sound = live_sound;

	code::build_result made;

	if ( code::live_add ( state.live, state.tools, state.asked, made ) == LIVE_NONE ) {

		stock::writer said;

		said.add ( state.live.problem ).letter ( '\n' );
		code::problems_write ( made.report, said );
		why = stock::text ( said.get ( ), said.size ( ) );

		return false;

	}

	uint64_t seed = options.seeded ? options.seed : static_cast < uint64_t > ( os::clock_now ( ) );
	bool pilot = options.pilot || options.frames > 0;

	live_set_field ( *state.in, "ember::arena_state", "seed", &seed, 8 );
	live_set_field ( *state.in, "ember::pilot_state", "on", &pilot, 1 );

	if ( window && !options.quiet && options.frames <= 0 && sounds_make ( state.bank ) )
		speaker_open ( state.voice );

	if ( window && options.frames <= 0 )
		state.pads_on = os::pads_start ( state.pads );

	if ( options.record )
		state.taping = world::replay_begin ( state.tape, *state.in, world::types_find ( state.in->types, "input" ) );

	if ( window && options.frames <= 0 )
		code::watch_start ( state.watch, state.tools, state.asked, state.folder );

	return true;

}

void ember::live_release ( live_game& state ) {

	code::watch_stop ( state.watch );
	os::pads_stop ( state.pads );
	state.pads_on = false;
	speaker_close ( state.voice );
	code::live_stop ( state.live );

	if ( state.in )
		stock::destroy ( state.in );

	state.in = nullptr;

}

bool ember::live_set_field ( world::world& in, const char* type, const char* field, const void* value, int32_t size ) {

	int32_t id = world::types_find ( in.types, type );
	const world::type_record* record = world::types_at ( in.types, id );
	uint8_t* bytes = record ? world::resource_add ( in, id ) : nullptr;

	if ( !bytes )
		return false;

	for ( const world::field_record& one : record->fields ) {

		if ( one.name == field && one.offset + size <= record->size ) {

			stock::bytes_copy ( bytes + one.offset, value, size );

			return true;

		}

	}

	return false;

}

bool ember::live_get_field ( const world::world& in, const char* type, const char* field, void* value, int32_t size ) {

	int32_t id = world::types_find ( in.types, type );
	const world::type_record* record = world::types_at ( in.types, id );
	const uint8_t* bytes = record ? world::resource_read ( in, id ) : nullptr;

	if ( !bytes )
		return false;

	for ( const world::field_record& one : record->fields ) {

		if ( one.name == field && one.offset + size <= record->size ) {

			stock::bytes_copy ( value, bytes + one.offset, size );

			return true;

		}

	}

	return false;

}

void ember::live_sound ( void* given, const char* cue, float volume, float pitch ) {

	live_game& state = *static_cast < live_game* > ( given );
	stock::text name ( cue );
	const sound::clip* clip = name == "spark" ? &state.bank.spark : name == "hit" ? &state.bank.hit : name == "dash" ? &state.bank.dash : name == "level" ? &state.bank.level : name == "over" ? &state.bank.over : nullptr;

	if ( !state.voice.open || !clip )
		return;

	sound::voice_settings how;

	how.volume = volume;
	how.pitch = pitch;
	state.voice.mixer.play ( *clip, how );

}

lathe::input ember::live_sample ( live_game& state, const os::window* shown ) {

	lathe::input given;
	uint32_t buttons = 0u;

	auto held = [ shown ] ( os::key a, os::key b ) {

		return shown && ( os::key_down ( shown, a ) || os::key_down ( shown, b ) );

	};

	float x = static_cast < float > ( ( held ( os::key::D, os::key::RIGHT ) ? 1 : 0 ) - ( held ( os::key::A, os::key::LEFT ) ? 1 : 0 ) );
	float y = static_cast < float > ( ( held ( os::key::S, os::key::DOWN ) ? 1 : 0 ) - ( held ( os::key::W, os::key::UP ) ? 1 : 0 ) );

	if ( held ( os::key::SPACE, os::key::SHIFT_LEFT ) || held ( os::key::SHIFT_RIGHT, os::key::J ) )
		buttons |= LIVE_DASH;

	if ( held ( os::key::ENTER, os::key::NUMPAD_ENTER ) )
		buttons |= LIVE_START;

	if ( state.pads_on ) {

		for ( const os::pad_seat& seat : state.pads.seats ) {

			if ( !seat.connected )
				continue;

			const os::pad_state& pad = seat.now;
			float stick_x = os::pad_value ( pad, os::pad_axis::LEFT_X );
			float stick_y = -os::pad_value ( pad, os::pad_axis::LEFT_Y );
			float length = stock::sqrt ( stick_x * stick_x + stick_y * stick_y );

			if ( length < LIVE_DEAD_ZONE ) {

				stick_x = 0.0f;
				stick_y = 0.0f;

			} else {

				float scale = stock::min ( 1.0f, ( length - LIVE_DEAD_ZONE ) / ( 1.0f - LIVE_DEAD_ZONE ) ) / length;

				stick_x *= scale;
				stick_y *= scale;

			}

			if ( stock::abs ( stick_x ) + stock::abs ( stick_y ) > stock::abs ( x ) + stock::abs ( y ) ) {

				x = stick_x;
				y = stick_y;

			}

			if ( os::pad_held ( pad, os::pad_button::SOUTH ) || os::pad_held ( pad, os::pad_button::RIGHT_SHOULDER ) || os::pad_held ( pad, os::pad_button::RIGHT_TRIGGER ) )
				buttons |= LIVE_DASH | LIVE_START;

		}

	}

	given.move.x = x;
	given.move.y = y;
	given.buttons = buttons;
	given.pressed = buttons & ~state.held;
	state.held = buttons;

	return given;

}

void ember::live_tick ( live_game& state, const lathe::input& given ) {

	world::world& in = *state.in;
	int32_t input = world::types_find ( in.types, "input" );
	uint8_t* place = world::resource_add ( in, input );
	lathe::input used = given;

	if ( place )
		stock::bytes_copy ( place, &given, sizeof ( lathe::input ) );

	world::schedule_run_phase ( state.plan, in, world::phase::INPUT, nullptr );

	if ( place )
		stock::bytes_copy ( &used, world::resource_read ( in, input ), sizeof ( lathe::input ) );

	if ( state.taping )
		world::replay_tick ( state.tape, in, state.plan, nullptr, &used );
	else
		world::schedule_tick ( state.plan, in, nullptr );

	if ( state.live.settling != LIVE_NONE ) {

		stock::text where;
		bool fine = code::live_finite ( in, where );

		code::live_settle ( state.live, fine );

		if ( !fine ) {

			stock::writer line;

			line.add ( "the new code's first tick went wrong (" ).add ( where ).add ( "); the world and the old code are back" );
			live_say ( state, line.get ( ) );

		}

	}

	speaker_hum ( state.voice, state.bank, state.paused ? 0.06f : 0.22f );
	state.ticks++;

}

void ember::live_check_swap ( live_game& state ) {

	bool fine = false;
	stock::text library;
	code::problems report;
	int64_t took = 0;

	if ( !code::watch_take ( state.watch, fine, library, report, took ) )
		return;

	stock::writer line;

	if ( !fine ) {

		line.add ( "the change did not build; the old code keeps running\n" );
		code::problems_write ( report, line );
		live_say ( state, line.get ( ) );
		code::watch_done ( state.watch );

		return;

	}

	if ( state.taping ) {

		state.taping = false;
		live_say ( state, "the code changed, so the recording stops here" );

	}

	if ( code::live_swap ( state.live, 0, library ) )
		line.add ( "built in " ).number ( took / 1000000 ).add ( " ms and swapped in at tick " ).number ( state.ticks );
	else
		line.add ( state.live.problem );

	live_say ( state, line.get ( ) );
	code::watch_done ( state.watch );

}

void ember::live_key ( live_game& state, os::window* shown, os::key pressed ) {

	if ( pressed == os::key::F11 ) {

		if ( state.fullscreen )
			os::window_leave_fullscreen ( shown );
		else
			os::window_fullscreen ( shown, os::window_monitor ( shown ).id );

		state.fullscreen = !state.fullscreen;

		return;

	}

	if ( pressed == os::key::ESCAPE || pressed == os::key::P || pressed == os::key::PAUSE )
		state.paused = !state.paused;
	else if ( state.paused && pressed == os::key::Q )
		state.quit = true;

}

void ember::live_say ( live_game& state, const char* line ) {

	stock::writer out;

	out.add ( "ember: " ).add ( line );

	if ( out.size ( ) > 0 && out.get ( ) [ out.size ( ) - 1 ] != '\n' )
		out.letter ( '\n' );

	state.said = stock::text ( line );
	os::console_write ( out.get ( ), out.size ( ) );

}

int32_t ember::live_run ( const game_options& options ) {

	if ( options.watch )
		return live_replay ( options );

	stock::text why;
	live_game* state = stock::create < live_game > ( );

	auto fail = [ & ] ( const char* what ) {

		stock::writer line;

		line.add ( what ).add ( why ).letter ( '\n' );
		os::console_write ( line.get ( ), line.size ( ) );
		live_release ( *state );
		stock::destroy ( state );

		return 1;

	};

	if ( !live_prepare ( *state, options, true, why ) )
		return fail ( "Ember's modules cannot start: " );

	gpu::device_options wanted;
	gpu::device on = gpu::device_open ( wanted, why );

	if ( !gpu::device_valid ( on ) )
		return fail ( "no GPU device: " );

	os::window_options shape;

	shape.title = "Ember (modules)";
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

	state->screen.paint = &paint;

	int64_t began = os::clock_now ( );
	int64_t previous = began;
	int64_t waiting = 0;
	int64_t frames = 0;
	int32_t view = world::types_find ( state->in->types, "view" );

	while ( !state->quit ) {

		os::window_pump ( );

		os::event got;

		while ( os::event_next ( got ) ) {

			if ( got.kind == os::event_kind::CLOSE_REQUESTED )
				state->quit = true;
			else if ( got.kind == os::event_kind::KEY_DOWN && !got.repeat )
				live_key ( *state, shown, got.pressed );

		}

		if ( state->quit )
			break;

		int64_t now = os::clock_now ( );
		int32_t steps = 0;

		if ( state->pads_on )
			os::pads_poll ( state->pads, now );

		waiting += now - previous;
		previous = now;

		if ( options.frames > 0 )
			waiting = LIVE_TICK_NANOSECONDS;

		while ( waiting >= LIVE_TICK_NANOSECONDS && steps < LIVE_CATCH_UP ) {

			live_check_swap ( *state );

			if ( !state->paused )
				live_tick ( *state, live_sample ( *state, shown ) );

			waiting -= LIVE_TICK_NANOSECONDS;
			steps++;

		}

		if ( waiting >= LIVE_TICK_NANOSECONDS )
			waiting = 0;

		float blend = state->paused ? 1.0f : static_cast < float > ( waiting ) / static_cast < float > ( LIVE_TICK_NANOSECONDS );

		gpu::frame_begin ( on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 ) {

			int32_t width = gpu::surface_width ( on, screen );
			int32_t height = gpu::surface_height ( on, screen );
			uint8_t* seen = world::resource_add ( *state->in, view );
			lathe::view facts;
			gpu::commands list = gpu::commands_begin ( on );
			gpu::pass_desc pass;

			facts.width = width;
			facts.height = height;
			facts.blend = blend;
			facts.time = static_cast < double > ( now - began ) / 1e9;

			if ( seen )
				stock::bytes_copy ( seen, &facts, sizeof ( lathe::view ) );

			graphics::canvas_begin ( paint, width, height );
			world::schedule_run_phase ( state->plan, *state->in, world::phase::FRAME, nullptr );
			world::schedule_run_phase ( state->plan, *state->in, world::phase::DRAW, nullptr );

			if ( state->paused ) {

				paint_view place = paint_fit ( width, height );
				const float pale [ 4 ] = { 0.86f, 0.88f, 0.92f, 1.0f };
				const float dim [ 4 ] = { 0.52f, 0.56f, 0.63f, 1.0f };
				float middle = place.top + ARENA_HEIGHT * 0.5f * place.scale;

				paint_shade ( paint, place, 0.6f );
				paint_words ( paint, state->font, "PAUSED", paint_text_size ( place, 64.0f ), static_cast < float > ( width ) * 0.5f, middle - 60.0f * place.scale, paint_align::CENTER, pale );
				paint_words ( paint, state->font, "Esc to go on     Q to leave     Edit samples/ember/module and save to change the game", place.text, static_cast < float > ( width ) * 0.5f, middle + 30.0f * place.scale, paint_align::CENTER, dim );

			}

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

	if ( state->taping && options.record ) {

		stock::list < uint8_t > bytes;
		stock::writer line;

		world::replay_save ( state->tape, bytes );

		if ( os::file_save ( stock::text ( options.record ), bytes ) == os::file_error::NONE )
			line.add ( "saved the replay to " ).add ( options.record ).add ( ", " ).number ( world::replay_ticks ( state->tape ) ).add ( " ticks" );
		else
			line.add ( "cannot write " ).add ( options.record );

		live_say ( *state, line.get ( ) );

	}

	if ( options.frames > 0 ) {

		stock::writer line;
		int32_t tick = 0;
		int32_t score = 0;
		int32_t level = 0;

		live_get_field ( *state->in, "ember::arena_state", "tick", &tick, 4 );
		live_get_field ( *state->in, "ember::arena_state", "score", &score, 4 );
		live_get_field ( *state->in, "ember::arena_state", "level", &level, 4 );
		line.number ( frames ).add ( " frames, " ).fixed ( static_cast < double > ( os::clock_now ( ) - began ) / 1e6 / static_cast < double > ( frames ), 3 ).add ( " ms average, tick " ).number ( tick ).add ( ", score " ).number ( score ).add ( ", level " ).number ( level ).add ( ", " ).number ( world::world_count ( *state->in ) ).add ( " entities" );
		live_say ( *state, line.get ( ) );

	}

	gpu::wait_idle ( on );
	graphics::canvas_stop ( paint );
	gpu::surface_destroy ( on, screen );
	os::window_close ( shown );
	gpu::device_close ( on );
	live_release ( *state );
	stock::destroy ( state );

	return 0;

}

int32_t ember::live_replay ( const game_options& options ) {

	stock::text why;
	live_game* state = stock::create < live_game > ( );
	stock::list < uint8_t > bytes;
	stock::writer line;
	int32_t result = 1;

	if ( !live_prepare ( *state, options, false, why ) )
		line.add ( "Ember's modules cannot start: " ).add ( why );
	else if ( os::file_load ( stock::text ( options.watch ), bytes ) != os::file_error::NONE || !world::replay_load ( bytes.data ( ), bytes.count ( ), state->tape ) )
		line.add ( "cannot read the replay " ).add ( options.watch );
	else {

		world::replay_check check = world::replay_play ( state->tape, *state->in, state->plan, nullptr );

		if ( check.fine ) {

			line.add ( "the replay matches its recording, " ).number ( check.ticks ).add ( " ticks" );
			result = 0;

		} else if ( !check.problem.empty ( ) ) {

			line.add ( "the replay could not be played: " ).add ( check.problem );

		} else {

			line.add ( "the replay differs from its recording at tick " ).number ( check.first_bad );

		}

	}

	live_say ( *state, line.get ( ) );
	live_release ( *state );
	stock::destroy ( state );

	return result;

}