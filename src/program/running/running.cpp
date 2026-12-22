#include "program/running/running.h"
#include "program/commands/commands.h"
#include "program/capture/capture.h"
#include "program/dedicated/dedicated.h"
#include "graphics/offscreen/offscreen.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/devices/pads/pad_hub/pad_hub.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "input/devices/devices.h"
#include "play/interface/interface.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text program::running_beside ( ) {

	stock::text self;

	if ( os::program_path ( self ) != os::file_error::NONE )
		return stock::text ( );

	stock::writer name;

	name.add ( stock::path_stem ( self ) ).add ( MANIFEST_EXTENSION );

	stock::text game = stock::path_join ( stock::path_parent ( self ), stock::text ( name.get ( ), name.size ( ) ) );

	return os::file_exists ( game ) ? game : stock::text ( );

}

int32_t program::running_run ( const stock::text& game, const stock::list < stock::text >& arguments ) {

	ship::player_state* state = stock::create < ship::player_state > ( stock::memory_tag::WORLD );
	stock::text why;
	stock::writer out;
	int32_t check = option_number ( arguments, "--check", 0 );
	const char* shot = option_value ( arguments, "--shot" );
	int32_t result = 1;

	if ( !ship::player_open ( *state, game, why ) ) {

		out.add ( "the game cannot start: " ).add ( why ).letter ( '\n' );

	} else if ( check > 0 || shot ) {

		bool fine = ship::player_ticks ( *state, check, nullptr );

		if ( fine )
			out.add ( state->game.name ).add ( ": tick " ).number ( state->play.ticks ).add ( ", world hash " ).hex ( ship::player_hash ( *state ), 16 ).letter ( '\n' );
		else
			out.add ( "the game stopped at tick " ).number ( state->play.ticks ).add ( ": " ).add ( state->play.problem ).letter ( '\n' );

		if ( fine && shot )
			fine = running_shot ( *state, shot, option_given ( arguments, "--reference" ), out );

		result = fine ? 0 : 1;

	} else if ( state->game.server || option_given ( arguments, "--serve" ) ) {

		net::level_pack level;
		const char* named = option_value ( arguments, "--level" );

		if ( ( named && !match::level_make ( state->folder, stock::text ( named ), level, why ) ) || !match::online_level ( state->online, level ) )
			dedicated_fail ( "the level cannot be served", why.empty ( ) ? state->online.problem : why );
		else
			result = dedicated_serve ( arguments, state->game.name, state->online.going );

	} else if ( running_online ( *state, arguments, why ) ) {

		result = running_window ( *state, option_number ( arguments, "--frames", 0 ) );

	} else {

		out.add ( why ).letter ( '\n' );

	}

	os::console_write ( out.get ( ), out.size ( ) );
	stock::destroy ( state );

	return result;

}

bool program::running_online ( ship::player_state& state, const stock::list < stock::text >& arguments, stock::text& why ) {

	match::online_wish& wish = state.online.wish;
	const char* watched = option_value ( arguments, "--watch" );
	const char* server = watched ? watched : option_value ( arguments, "--join" );
	os::net_address at;

	if ( !dedicated_address ( arguments, at, why ) )
		return false;

	wish.asked = server != nullptr || option_given ( arguments, "--host" );
	wish.act = watched ? lathe::online_act::WATCH : server ? lathe::online_act::JOIN : lathe::online_act::HOST;
	wish.address = stock::text ( server ? server : "" );
	wish.password = stock::text ( option_value ( arguments, "--password" ) );
	wish.port = at.port;
	wish.only_here = !os::address_is_every ( at );
	wish.level = stock::text ( option_value ( arguments, "--level" ) );
	state.online.metered = option_given ( arguments, "--meter" );
	state.online.listed = stock::text ( option_value ( arguments, "--list" ) );
	state.online.details = stock::text ( option_value ( arguments, "--details" ) );
	state.online.shared = !state.online.listed.empty ( ) || option_given ( arguments, "--share" );
	dedicated_relay ( arguments, state.online.game.rules );

	const char* port = option_value ( arguments, "--feed" );

	return !port || match::feeding_open ( state.feed, state.game.rules.feed, port, why );

}

bool program::running_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	ship::player_state& state = *static_cast < ship::player_state* > ( given );

	ship::player_draw ( state, paint, static_cast < float > ( state.game.width ), static_cast < float > ( state.game.height ), static_cast < double > ( state.play.ticks ) / 60.0 );

	return true;

}

bool program::running_shot ( ship::player_state& state, const char* path, bool reference, stock::writer& out ) {

	gpu::device_options options;
	stock::text why;
	stock::list < uint8_t > pixels;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	options.overlays_off = true;
	options.backend = reference ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;

	gpu::device on = gpu::device_open ( options, why );
	bool drawn = gpu::device_valid ( on ) && graphics::offscreen_draw ( on, state.game.width, state.game.height, clear, running_fill, &state, pixels, why );

	if ( gpu::device_valid ( on ) )
		gpu::device_close ( on );

	if ( !drawn || !capture_save ( path, state.game.width, state.game.height, pixels ) ) {

		out.add ( "the shot failed: " ).add ( why ).letter ( '\n' );

		return false;

	}

	out.add ( "wrote " ).add ( path ).add ( ", " ).number ( state.game.width ).letter ( 'x' ).number ( state.game.height ).letter ( '\n' );

	return true;

}

int32_t program::running_window ( ship::player_state& state, int32_t frames ) {

	stock::text why;
	gpu::device_options wanted;
	gpu::device on = gpu::device_open ( wanted, why );

	if ( !gpu::device_valid ( on ) ) {

		stock::writer out;

		out.add ( "no GPU device: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	os::window_options shape;

	shape.title = state.game.name.empty ( ) ? "Lathe" : state.game.name.get ( );
	shape.width = state.game.width;
	shape.height = state.game.height;
	shape.activate = frames <= 0;
	shape.focusable = frames <= 0;
	shape.behind = frames > 0;

	if ( frames <= 0 ) {

		state.play.aloud = true;
		play::hearing_aloud ( state.play.hearing );

	}

	os::window* shown = os::window_open ( shape );
	os::window_native native = os::window_native_handle ( shown );
	gpu::surface_desc surface_wanted;

	surface_wanted.module = native.module;
	surface_wanted.window = native.handle;
	surface_wanted.mode = gpu::present_mode::MAILBOX;

	gpu::surface screen = gpu::surface_make ( on, surface_wanted );
	graphics::canvas paint;
	bool quit = screen.value == 0 || !graphics::canvas_start ( paint, on, gpu::surface_format ( on, screen ) );
	bool fullscreen = false;
	bool sent = state.online.wish.asked;
	os::pad_hub pads;
	bool pads_on = frames <= 0 && os::pads_start ( pads );
	input::device_frame held;
	play::delay_watch& presses = state.presses;
	int64_t began = os::clock_now ( );
	int64_t previous = began;
	net::route_state shared = net::route_state::OFF;
	int64_t waiting = 0;
	int64_t drawn = 0;

	while ( !quit ) {

		os::window_pump ( );

		os::event got;

		while ( os::event_next ( got ) ) {

			input::stamps_note ( held.changes, got );
			play::interface_event ( match::online_shown ( state.online ).stage, got );

			if ( got.kind == os::event_kind::CLOSE_REQUESTED ) {

				quit = true;

			} else if ( got.kind == os::event_kind::KEY_DOWN && !got.repeat && got.pressed == os::key::F11 ) {

				if ( fullscreen )
					os::window_leave_fullscreen ( shown );
				else
					os::window_fullscreen ( shown, os::window_monitor ( shown ).id );

				fullscreen = !fullscreen;

			}

		}

		if ( quit )
			break;

		int64_t now = os::clock_now ( );
		int32_t steps = 0;

		if ( pads_on )
			os::pads_poll ( pads, now );

		int64_t interval = play::timing_interval ( state.play.time );

		play::play_state& steered = match::online_shown ( state.online );

		input::devices_sample ( shown, pads_on ? &pads : nullptr, now, held );
		play::delays_read ( presses, held.changes, now );

		if ( steered.controlled )
			play::interface_steer ( steered.stage, steered.controls, steered.steering, held, static_cast < double > ( now - began ) / 1e9 );

		waiting = state.online.playing ? 0 : waiting + now - previous;
		previous = now;

		if ( frames > 0 && !state.online.playing )
			waiting = interval;

		while ( waiting >= interval && steps < state.play.time.catch_up ) {

			int64_t start = os::clock_now ( );

			input::stamps_window ( held.changes, now - waiting, interval );

			if ( !ship::player_ticks ( state, 1, &held ) ) {

				stock::writer out;

				out.add ( "the game stopped: " ).add ( state.play.problem ).letter ( '\n' );
				os::console_write ( out.get ( ), out.size ( ) );
				quit = true;

				break;

			}

			waiting -= interval;
			play::delays_tick ( presses, now - waiting, start, os::clock_now ( ), -1 );
			input::stamps_prune ( held.changes, now - waiting );
			steps++;

		}

		if ( waiting >= interval )
			waiting = 0;

		input::stamps_window ( held.changes, now - waiting, frames > 0 ? 0 : waiting );

		int64_t start = os::clock_now ( );

		match::online_update ( state.online, now, &held );
		match::online_presses ( state.online, presses, start, os::clock_now ( ) );

		if ( state.online.playing )
			input::stamps_prune ( held.changes, match::online_unread ( state.online, now ) );
		else
			play::play_blend ( state.play, frames > 0 ? interval : waiting, interval );

		if ( world::world* shown_world = match::online_shown ( state.online ).in )
			match::feeding_update ( state.feed, *shown_world, now );

		if ( state.online.served )
			dedicated_code ( state.online.served->server.link.wire.through, shared );
		else
			shared = net::route_state::OFF;

		if ( !state.online.problem.empty ( ) ) {

			dedicated_fail ( "the online game", state.online.problem );
			state.trouble = state.online.problem;
			state.online.problem = stock::text ( );
			state.online.metered = state.online.metered || sent;

		} else if ( state.online.playing ) {

			state.trouble = stock::text ( );

		}

		int64_t drawing_from = os::clock_now ( );

		gpu::frame_begin ( on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 ) {

			int32_t width = gpu::surface_width ( on, screen );
			int32_t height = gpu::surface_height ( on, screen );
			gpu::commands list = gpu::commands_begin ( on );
			gpu::pass_desc pass;

			graphics::canvas_begin ( paint, width, height );

			play::play_state& drawing = match::online_shown ( state.online );

			drawing.stage.traced = false;
			drawing.stage.pointer.time = static_cast < double > ( now - began ) / 1e9;

			bool ahead = match::online_view_begin ( state.online, held, now );

			presses.ahead = ahead;

			ship::player_draw ( state, paint, static_cast < float > ( width ), static_cast < float > ( height ), static_cast < double > ( now - began ) / 1e9 );
			match::online_view_end ( state.online, ahead );
			play::interface_settle ( drawing.stage );

			graphics::canvas_upload ( paint, list );
			pass.colors [ 0 ].target = gpu::texture_view ( on, image );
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
		play::delays_picture ( presses, drawing_from, os::clock_now ( ) );
		drawn++;

		if ( frames > 0 && drawn >= frames )
			quit = true;

	}

	os::pads_stop ( pads );
	gpu::wait_idle ( on );
	graphics::canvas_stop ( paint );

	if ( screen.value )
		gpu::surface_destroy ( on, screen );

	os::window_close ( shown );
	gpu::device_close ( on );

	return 0;

}