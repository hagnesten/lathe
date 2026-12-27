#include "program/running/running.h"
#include "ship/controls/controls.h"
#include "ship/filling/filling.h"
#include "program/commands/commands.h"
#include "program/capture/capture.h"
#include "program/dedicated/dedicated.h"
#include "program/paging/paging.h"
#include "program/recounting/recounting.h"
#include "program/version/version.h"
#include "program/modding/modding.h"
#include "program/recovering/recovering.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/showing/showing.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/devices/pads/pad_reader/pad_reader.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "gpu/frames/frames.h"
#include "program/calming/calming.h"
#include "workshop/pacing/pacing.h"
#include "gpu/drawing/drawing.h"
#include "gpu/surfaces/surfaces.h"
#include "gpu/keeping/keeping.h"
#include "gpu/pipelines/pipelines.h"
#include "graphics/compiled/compiled.h"
#include "input/devices/devices.h"
#include "play/interface/interface.h"
#include "play/handling/handling.h"
#include "play/looking/looking.h"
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
	int32_t shots = option_number ( arguments, "--shots", 1 );
	const char* follow = option_value ( arguments, "--follow" );
	tailing_state tail;
	const char* presses = option_value ( arguments, "--presses" );
	input::scripted_presses script;
	int32_t result = 1;

	state->modded = !option_given ( arguments, "--no-mods" );

	if ( follow && !tailing_start ( tail, stock::text ( follow ), game, why ) ) {

		out.add ( "cannot follow " ).add ( follow ).add ( ": " ).add ( why ).letter ( '\n' );

	} else if ( modding_asked ( arguments ) ) {

		result = modding_switch ( game, arguments, out );

	} else if ( !ship::player_open ( *state, game, why ) ) {

		out.add ( "the game cannot start: " ).add ( why ).letter ( '\n' );

		for ( const ship::game_mod& one : state->mods )
			if ( one.used )
				out.add ( "it was started with the mod " ).add ( one.name ).add ( "; --no-mods starts it without\n" );

	} else if ( const char* log = option_value ( arguments, "--log" ); log && !state->game.server && !option_given ( arguments, "--serve" ) && !play::logging_open ( state->log, stock::text ( log ), why ) ) {

		out.add ( why ).letter ( '\n' );

	} else if ( presses && !running_script ( presses, script, why ) ) {

		out.add ( presses ).add ( ": " ).add ( why ).letter ( '\n' );

	} else if ( !state->game.server && !option_given ( arguments, "--serve" ) && !running_say ( state->play, arguments, out ) ) {

		result = 1;

	} else if ( shot && shots > 1 && running_reel_name ( shot, 0 ).empty ( ) ) {

		out.add ( "--shots needs a name with a place for the number, such as kite_####.png\n" );

	} else if ( check > 0 || shot ) {

		tailing_dress ( tail, *state );

		running_clock clock;
		bool fine = running_check ( *state, check, script, clock );

		play::logging_put ( state->log, state->play.telling );
		ship::prompting_hear ( state->prompt, state->play.telling );
		running_prompt ( *state, arguments );

		if ( fine )
			out.add ( state->game.name ).add ( ": tick " ).number ( state->play.ticks ).add ( ", world hash " ).hex ( ship::player_hash ( *state ), 16 ).letter ( '\n' );
		else
			out.add ( "the game stopped at tick " ).number ( state->play.ticks ).add ( ": " ).add ( state->play.problem ).letter ( '\n' );

		if ( fine && shot ) {

			running_reel reel = { .state = *state, .script = script, .clock = clock, .path = shot, .wanted = stock::max ( shots, 1 ) };

			fine = running_shot ( reel, option_given ( arguments, "--reference" ), out );

		}

		result = fine ? 0 : 1;

	} else if ( state->game.server || option_given ( arguments, "--serve" ) ) {

		net::level_pack level;
		const char* named = option_value ( arguments, "--level" );

		if ( ( named && !match::level_make ( state->folder, stock::text ( named ), level, why ) ) || !match::online_level ( state->online, level ) ) {

			dedicated_fail ( "the level cannot be served", why.empty ( ) ? state->online.problem : why );

		} else {

			running_mishaps ( *state, arguments );
			running_mods ( *state );
			result = dedicated_serve ( arguments, state->game.name, state->online.going );

		}

	} else if ( running_online ( *state, arguments, why ) ) {

		tailing_dress ( tail, *state );
		running_saves ( *state, arguments );
		running_prompt ( *state, arguments );

		running_mishaps ( *state, arguments );
		running_mods ( *state );

		stock::text self;
		stock::text choice;

		if ( option_number ( arguments, "--frames", 0 ) == 0 && os::program_path ( self ) == os::file_error::NONE )
			ship::filling_path ( stock::text ( stock::path_stem ( self ) ).get ( ), choice );

		result = option_given ( arguments, "--page" ) ? paging_run ( *state, arguments ) : running_window ( *state, option_number ( arguments, "--frames", 0 ), presses ? &script : nullptr, tail, running_fills ( *state, arguments, choice ), choice );

	} else {

		out.add ( why ).letter ( '\n' );

	}

	play::mishaps_end ( state->mishaps );
	os::console_write ( out.get ( ), out.size ( ) );
	stock::destroy ( state );

	return result;

}

void program::running_saves ( ship::player_state& state, const stock::list < stock::text >& arguments ) {

	play::storing_state& saves = state.play.storing;
	const char* named = option_value ( arguments, "--saves" );
	const char* photos = option_value ( arguments, "--photos" );
	stock::text settings;

	saves.game = state.game.name;

	if ( photos )
		state.play.photos.folder = stock::text ( photos );

	if ( named ) {

		saves.folder = stock::text ( named );
		state.play.minding.path = stock::path_join ( saves.folder, MINDING_FILE );

	} else if ( option_number ( arguments, "--frames", 0 ) == 0 && os::folder_settings ( state.game.name.get ( ), settings ) == os::file_error::NONE ) {

		saves.folder = stock::path_join ( settings, STORING_FOLDER );
		state.play.minding.path = stock::path_join ( settings, MINDING_FILE );

		if ( !photos )
			state.play.photos.folder = stock::path_join ( settings, PHOTOS_FOLDER );

	}

}

void program::running_mods ( ship::player_state& state ) {

	if ( !state.play.in )
		return;

	for ( const ship::game_mod& one : state.mods )
		if ( !one.trouble.empty ( ) )
			play::telling_warn ( state.play.telling, *state.play.in, stock::writer ( ).add ( "the mod " ).add ( one.name ).add ( " is left out: " ).add ( one.trouble ).take ( ) );

}

void program::running_mishaps ( ship::player_state& state, const stock::list < stock::text >& arguments ) {

	stock::text settings;

	if ( option_number ( arguments, "--frames", 0 ) != 0 || os::folder_settings ( state.game.name.get ( ), settings ) != os::file_error::NONE || !play::mishaps_begin ( state.mishaps, settings, state.game.name, stock::text ( LATHE_VERSION ) ) || state.mishaps.report.empty ( ) || !state.play.in )
		return;

	play::mishaps_give ( state.mishaps, *state.play.in );
	play::telling_warn ( state.play.telling, *state.play.in, stock::writer ( ).add ( "the game crashed the last time; the report is " ).add ( state.mishaps.found ).take ( ) );

}

bool program::running_say ( play::play_state& game, const stock::list < stock::text >& arguments, stock::writer& out ) {

	for ( int32_t i = 1; i < arguments.count ( ); i++ ) {

		if ( !( arguments [ i ] == "--say" ) )
			continue;

		play::typing_answer answer;

		i++;
		play::typing_run ( game, i < arguments.count ( ) ? arguments [ i ] : stock::text ( ), answer );
		out.add ( answer.words ).letter ( '\n' );

		if ( !answer.fine )
			return false;

	}

	return true;

}

void program::running_prompt ( ship::player_state& state, const stock::list < stock::text >& arguments ) {

	const char* line = option_value ( arguments, "--console" );

	if ( !line || state.prompt.opener == os::key::NONE )
		return;

	state.prompt.open = true;
	ship::prompting_write ( state.prompt, stock::text ( line ) );

}

bool program::running_script ( const char* path, input::scripted_presses& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::text ( path ), bytes ) == os::file_error::NONE )
		return input::scripted_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

	why = stock::text ( "the file cannot be read" );

	return false;

}

bool program::running_check ( ship::player_state& state, int32_t ticks, input::scripted_presses& script, running_clock& clock ) {

	input::device_frame& held = clock.held;
	int64_t& at = clock.at;

	for ( int32_t i = 0; i < ticks; i++ ) {

		int64_t interval = play::timing_interval_now ( state.play.time, state.play.in );

		input::stamps_window ( held.changes, at, interval );
		at += interval;
		input::scripted_play ( script, 0, at, held );

		if ( !ship::player_ticks ( state, 1, &held ) )
			return false;

		if ( !script.changes.empty ( ) ) {

			world::schedule_run_phase ( state.play.plan, *state.play.in, world::phase::FRAME, nullptr );
			play::gripping_shown ( state.play );

		}

		input::stamps_prune ( held.changes, at );

	}

	return true;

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

	paint.pictures.patient = true;
	ship::player_draw ( state, paint, static_cast < float > ( state.game.width ), static_cast < float > ( state.game.height ), static_cast < double > ( state.play.ticks ) / 60.0 );

	return true;

}

bool program::running_shot ( running_reel& reel, bool reference, stock::writer& out ) {

	const ship::player_state& state = reel.state;
	gpu::device_options options;
	stock::text why;
	stock::list < uint8_t > pixels;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	options.overlays_off = true;
	options.backend = reference ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;

	gpu::device on = gpu::device_open ( options, why );
	bool drawn = gpu::device_valid ( on ) && graphics::offscreen_draw ( on, state.game.width, state.game.height, clear, running_reel_fill, &reel, pixels, why, OFFSCREEN_SETTLED, 1, running_reel_next );

	if ( gpu::device_valid ( on ) )
		gpu::device_close ( on );

	if ( !drawn || reel.failed ) {

		out.add ( "the shot failed: " ).add ( why.empty ( ) ? state.play.problem : why ).letter ( '\n' );

		return false;

	}

	out.add ( "wrote " ).add ( reel.path ).add ( ", " ).number ( state.game.width ).letter ( 'x' ).number ( state.game.height );

	if ( reel.wanted > 1 )
		out.add ( ", " ).number ( reel.saved ).add ( " pictures" );

	out.letter ( '\n' );

	return true;

}

bool program::running_reel_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	return running_fill ( paint, list, &static_cast < running_reel* > ( given )->state );

}

bool program::running_reel_next ( const stock::list < uint8_t >& pixels, void* given ) {

	running_reel& reel = *static_cast < running_reel* > ( given );
	stock::text name = reel.wanted > 1 ? running_reel_name ( reel.path, reel.saved ) : stock::text ( reel.path );

	if ( !capture_save ( name.get ( ), reel.state.game.width, reel.state.game.height, pixels ) ) {

		reel.failed = true;

		return false;

	}

	reel.saved++;

	if ( reel.saved >= reel.wanted )
		return false;

	reel.failed = !running_check ( reel.state, 1, reel.script, reel.clock );

	return !reel.failed;

}

stock::text program::running_reel_name ( const char* path, int32_t number ) {

	stock::writer out;
	int32_t marks = 0;
	int32_t first = -1;
	int32_t digits = 1;

	for ( int32_t i = 0; path [ i ]; i++ ) {

		if ( path [ i ] != '#' )
			continue;

		first = first < 0 ? i : first;
		marks++;

	}

	if ( first < 0 )
		return stock::text ( );

	for ( int32_t left = number; left >= 10; left /= 10 )
		digits++;

	out.add ( stock::text ( path, first ) );

	for ( int32_t i = digits; i < marks; i++ )
		out.letter ( '0' );

	return out.number ( number ).add ( path + first + marks ).take ( );

}

program::running_turn::running_turn ( ship::player_state& of, bool every ) : state ( of ), steady ( every ), sent ( of.online.wish.asked ), began ( os::clock_now ( ) ) {

	previous = began;

}

bool program::running_looks ( const running_turn& of ) {

	return of.grasped && play::looking_held ( match::online_shown ( of.state.online ) );

}

bool program::running_fills ( const ship::player_state& state, const stock::list < stock::text >& arguments, const stock::text& choice ) {

	if ( option_number ( arguments, "--frames", 0 ) > 0 || option_given ( arguments, "--windowed" ) )
		return false;

	return option_given ( arguments, "--full-screen" ) || ship::filling_load ( choice, !state.game.windowed );

}

bool program::running_switches ( const os::event& got ) {

	if ( got.kind != os::event_kind::KEY_DOWN || got.repeat )
		return false;

	return got.pressed == os::key::F11 || ( got.pressed == os::key::ENTER && ( got.modifiers & WINDOW_MODIFIER_ALT ) != 0u );

}

void program::running_event ( running_turn& of, const os::event& got ) {

	if ( got.kind == os::event_kind::FOCUS_GAINED || got.kind == os::event_kind::FOCUS_LOST )
		of.away = got.kind == os::event_kind::FOCUS_LOST;

	play::play_state& shown = match::online_shown ( of.state.online );

	shown.handling.fingers.unit = got.from ? got.from->scale : of.unit;

	if ( !of.scripted && ship::prompting_event ( of.state.prompt, shown, of.state.online.playing, got ) )
		return;

	bool turning = got.kind == os::event_kind::MOUSE_DOWN && running_looks ( of );

	if ( !of.scripted && !turning && play::handling_event ( shown, got, true, of.held ) )
		return;

	if ( !of.scripted )
		input::stamps_note ( of.held.changes, got );

	play::interface_event ( shown.stage, got );

}

bool program::running_step ( running_turn& of, int64_t now ) {

	ship::player_state& state = of.state;
	play::delay_watch& presses = state.presses;
	play::play_state& steered = match::online_shown ( state.online );
	int64_t interval = play::timing_interval_now ( state.play.time, state.play.in );
	int32_t steps = 0;

	ship::prompting_hear ( state.prompt, steered.telling );
	play::mishaps_hear ( state.mishaps, steered.telling, steered.ticks );
	ship::prompting_hold ( state.prompt, of.held );
	play::delays_read ( presses, of.held.changes, now );

	if ( steered.controlled )
		play::interface_steer ( steered.stage, steered.controls, steered.steering, of.held, static_cast < double > ( now - of.began ) / 1e9 );

	of.waiting = state.online.playing ? 0 : of.waiting + play::hearing_elapsed ( state.play.hearing, state.play.time.by_sound, now - of.previous );
	of.previous = now;

	if ( of.steady && !state.online.playing )
		of.waiting = interval;

	while ( of.waiting >= interval && steps < state.play.time.catch_up ) {

		int64_t start = os::clock_now ( );

		input::stamps_window ( of.held.changes, now - of.waiting, interval );

		if ( !ship::player_ticks ( state, 1, &of.held ) ) {

			dedicated_fail ( "the game stopped", state.play.problem );

			return false;

		}

		of.waiting -= interval;
		play::delays_tick ( presses, now - of.waiting, start, os::clock_now ( ), -1 );
		input::stamps_prune ( of.held.changes, now - of.waiting );
		interval = play::timing_interval_now ( state.play.time, state.play.in );
		steps++;

	}

	if ( of.waiting >= interval )
		of.waiting = 0;

	input::stamps_window ( of.held.changes, now - of.waiting, of.steady ? 0 : of.waiting );

	int64_t start = os::clock_now ( );

	match::online_update ( state.online, now, &of.held );
	match::online_presses ( state.online, presses, start, os::clock_now ( ) );

	if ( state.online.playing )
		input::stamps_prune ( of.held.changes, match::online_unread ( state.online, now ) );
	else
		play::play_blend ( state.play, of.steady ? interval : of.waiting, interval );

	if ( world::world* shown_world = match::online_shown ( state.online ).in )
		match::feeding_update ( state.feed, *shown_world, now );

	play::logging_put ( state.log, match::online_shown ( state.online ).telling );

	if ( state.online.served )
		dedicated_code ( state.online.served->server.link.wire.through, of.shared );
	else
		of.shared = net::route_state::OFF;

	if ( !state.online.problem.empty ( ) ) {

		dedicated_fail ( "the online game", state.online.problem );
		state.trouble = state.online.problem;
		state.online.problem = stock::text ( );
		state.online.metered = state.online.metered || of.sent;

	} else if ( state.online.playing ) {

		state.trouble = stock::text ( );

	}

	return true;

}

void program::running_picture ( running_turn& of, graphics::canvas& paint, int32_t width, int32_t height, int64_t now ) {

	ship::player_state& state = of.state;
	play::play_state& drawing = match::online_shown ( state.online );
	double time = static_cast < double > ( now - of.began ) / 1e9;
	bool inside = drawing.stage.pointer.inside;

	drawing.stage.pointer.looking = false;

	if ( running_looks ( of ) )
		play::looking_blind ( drawing.stage.pointer );

	recounting_begin ( of.telling, drawing.stage );
	drawing.stage.pointer.time = time;

	bool ahead = match::online_view_begin ( state.online, of.held, now );

	state.presses.ahead = ahead;
	ship::player_draw ( state, paint, static_cast < float > ( width ), static_cast < float > ( height ), time );
	match::online_view_end ( state.online, ahead );
	play::interface_settle ( drawing.stage );
	recounting_end ( of.telling, drawing.stage );
	drawing.stage.pointer.inside = inside;

}

int32_t program::running_window ( ship::player_state& state, int32_t frames, const input::scripted_presses* script, tailing_state& tail, bool fills, const stock::text& choice ) {

	recovery_count count;
	int32_t result = RECOVERING_AGAIN;

	for ( bool again = false; result == RECOVERING_AGAIN; again = true ) {

		count.opened = os::clock_now ( );
		result = running_opened ( state, frames, script, tail, fills, choice, again );

		if ( result == RECOVERING_AGAIN && !recovering_goes_on ( count, os::clock_now ( ) ) )
			result = 1;

	}

	return result;

}

int32_t program::running_opened ( ship::player_state& state, int32_t frames, const input::scripted_presses* script, tailing_state& tail, bool& fills, const stock::text& choice, bool again ) {

	stock::text why;
	stock::text program;
	stock::text kept_path;
	stock::list < uint8_t > kept;
	gpu::device_options wanted;

	if ( frames <= 0 && os::program_path ( program ) == os::file_error::NONE && gpu::keeping_path ( stock::text ( stock::path_stem ( program ) ).get ( ), kept_path ) && gpu::keeping_read ( kept_path, kept ) )
		wanted.kept = &kept;

	gpu::device on = recovering_open ( wanted, again, why );

	if ( !gpu::device_valid ( on ) ) {

		recovering_missing ( stock::text ( state.game.name.empty ( ) ? "Lathe" : state.game.name.get ( ) ), why, frames <= 0 );

		return 1;

	}

	if ( !kept_path.empty ( ) )
		graphics::compiled_open ( stock::path_parent ( kept_path ) );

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

		if ( !again && !state.online.wish.asked )
			play::prelude_start ( state.play.prelude, state.folder, state.game.intros );

	}

	os::window* shown = os::window_open ( shape );
	bool fullscreen = fills && os::window_fullscreen ( shown, 0 );
	os::window_native native = os::window_native_handle ( shown );
	gpu::surface_desc surface_wanted;

	surface_wanted.module = native.module;
	surface_wanted.window = native.handle;
	surface_wanted.mode = gpu::present_mode::MAILBOX;

	gpu::surface screen = gpu::surface_make ( on, surface_wanted );
	graphics::pack_crew packs;
	graphics::prime_crew priming;
	graphics::canvas paint;
	bool quit = screen.value == 0 || !graphics::canvas_start ( paint, on, gpu::surface_format ( on, screen ) );

	gpu::pipelines_apart ( on, true, os::window_breathe );

	packs.folder = stock::path_join ( state.folder, PACKS_SHIPPED );
	packs.care = graphics::pack_care::BEST;
	paint.packs = &packs;
	paint.priming = frames <= 0 && graphics::priming_start ( priming ) ? &priming : nullptr;

	os::pad_reader pads;
	os::pad_readings read;
	running_turn turn ( state, frames > 0 );
	int64_t drawn = 0;
	int64_t paced = os::clock_now ( );
	calm_state calm;
	stock::text controls;

	turn.grasped = frames <= 0 && !script;

	if ( script ) {

		turn.scripted = true;
		turn.script = *script;

	}

	if ( frames <= 0 ) {

		os::pads_reading_start ( pads );

		if ( !program.empty ( ) && ship::controls_path ( stock::text ( stock::path_stem ( program ) ).get ( ), controls ) && !ship::controls_load ( state.play, controls, why ) )
			dedicated_fail ( "the controls", why );

	}

	bool lost = false;

	while ( !quit ) {

		os::window_pump ( );

		os::event got;

		while ( os::event_next ( got ) ) {

			running_event ( turn, got );

			if ( got.kind == os::event_kind::FOCUS_LOST )
				turn.grasped = false;
			else if ( got.kind == os::event_kind::MOUSE_DOWN )
				turn.grasped = !script;

			if ( got.kind == os::event_kind::CLOSE_REQUESTED ) {

				quit = true;

			} else if ( running_switches ( got ) ) {

				if ( fullscreen )
					os::window_leave_fullscreen ( shown );

				fullscreen = !fullscreen && os::window_fullscreen ( shown, 0 );

				if ( !ship::filling_keep ( choice, fullscreen ) )
					dedicated_fail ( "the window's choice", stock::text ( "cannot be saved" ) );

			}

		}

		if ( quit )
			break;

		stock::text taken;

		if ( tailing_frame ( tail, state, paint, taken ) > 0 ) {

			stock::text line = stock::writer ( ).add ( taken ).letter ( '\n' ).take ( );

			os::console_write ( line.get ( ), line.size ( ) );

		}

		int64_t now = os::clock_now ( );

		stock::list < stock::text > came;
		stock::text wrong;

		ship::player_parts ( state, now, came, wrong );

		for ( const stock::text& one : came )
			tailing_one ( state.folder, one, state, paint );

		if ( !wrong.empty ( ) ) {

			dedicated_fail ( "the game", wrong );
			state.trouble = wrong;

		}

		os::pads_reading_take ( pads, read );

		if ( script )
			input::scripted_play ( turn.script, turn.began, now, turn.held );
		else
			input::devices_sample ( shown, read, now, turn.held );

		if ( !script )
			play::handling_settle ( match::online_shown ( state.online ), now, turn.held );

		if ( script && turn.script.quit > 0 && now - turn.began >= turn.script.quit )
			break;

		if ( !running_step ( turn, now ) )
			break;

		play::play_state& steered = match::online_shown ( state.online );

		play::gripping_send ( steered.gripping, pads, turn.held, turn.away || steered.paused, now );
		os::window_capture_mouse ( shown, running_looks ( turn ) );

		int64_t drawing_from = os::clock_now ( );

		gpu::frame_begin ( on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 ) {

			int32_t width = gpu::surface_width ( on, screen );
			int32_t height = gpu::surface_height ( on, screen );
			gpu::commands list = gpu::commands_begin ( on );

			graphics::canvas_begin ( paint, width, height );
			turn.telling = shown->telling;

			if ( &steered != &state.play )
				steered.photos.folder = state.play.photos.folder;

			play::photos_begin ( steered.photos );
			running_picture ( turn, paint, width, height, now );

			if ( !ship::controls_keep ( state, controls ) )
				dedicated_fail ( "the controls", stock::text ( "cannot be saved" ) );

			graphics::canvas_upload ( paint, list );
			graphics::showing_draw ( paint, list, image, nullptr, "game" );
			play::photos_shown ( steered.photos, paint, list );
			play::photos_sent ( steered.photos, gpu::commands_submit ( on, list ) );

		}

		gpu::frame_end ( on );
		lost = gpu::device_lost ( on );

		if ( lost )
			break;

		play::photos_settle ( steered, true );
		play::delays_picture ( state.presses, drawing_from, os::clock_now ( ) );

		int64_t ended = os::clock_now ( );
		int32_t rate = workshop::pacing_rate_drawn ( state.play.time.frames, calming_refresh ( calm, shown, ended ) );

		paced = workshop::pacing_next ( paced, ended, frames > 0 ? 0 : rate );
		os::clock_rest_until ( paced );
		drawn++;

		if ( frames > 0 && drawn >= frames )
			quit = true;

	}

	os::pads_reading_stop ( pads );
	gpu::wait_idle ( on );
	play::photos_leave ( match::online_shown ( state.online ), on );
	graphics::canvas_stop ( paint );
	graphics::priming_stop ( priming );

	if ( screen.value )
		gpu::surface_destroy ( on, screen );

	os::window_close ( shown );

	if ( !lost && !kept_path.empty ( ) && gpu::pipelines_made ( on ) > gpu::pipelines_found ( on ) )
		gpu::keeping_write ( on, kept_path );

	graphics::compiled_close ( );

	gpu::device_close ( on );
	fills = fullscreen;

	return lost ? RECOVERING_AGAIN : 0;

}