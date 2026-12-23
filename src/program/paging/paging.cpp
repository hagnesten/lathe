#include "program/paging/paging.h"
#include "program/commands/commands.h"
#include "program/dedicated/dedicated.h"
#include "program/page/page.h"
#include "image/jpeg_writing/jpeg_writing.h"
#include "os/process/console/console.h"
#include "os/process/stopping/stopping.h"
#include "os/time/clock/clock.h"
#include "play/hearing/hearing.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

constinit const char* const program::paging_codes [ PAGING_CODES ] = {

	"",
	"KeyA", "KeyB", "KeyC", "KeyD", "KeyE", "KeyF", "KeyG", "KeyH", "KeyI", "KeyJ", "KeyK", "KeyL", "KeyM", "KeyN", "KeyO", "KeyP", "KeyQ", "KeyR", "KeyS", "KeyT", "KeyU", "KeyV", "KeyW", "KeyX", "KeyY", "KeyZ",
	"Digit0", "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9",
	"Enter", "Escape", "Backspace", "Tab", "Space", "Minus", "Equal", "BracketLeft", "BracketRight", "Backslash", "Semicolon", "Quote", "Backquote", "Comma", "Period", "Slash", "CapsLock",
	"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
	"F13", "F14", "F15", "F16", "F17", "F18", "F19", "F20", "F21", "F22", "F23", "F24",
	"PrintScreen", "ScrollLock", "Pause", "Insert", "Home", "PageUp", "Delete", "End", "PageDown", "ArrowRight", "ArrowLeft", "ArrowDown", "ArrowUp",
	"NumLock", "NumpadDivide", "NumpadMultiply", "NumpadSubtract", "NumpadAdd", "NumpadEnter", "Numpad1", "Numpad2", "Numpad3", "Numpad4", "Numpad5", "Numpad6", "Numpad7", "Numpad8", "Numpad9", "Numpad0", "NumpadDecimal", "NumpadEqual", "NumpadComma",
	"IntlBackslash", "IntlRo", "IntlYen", "KanaMode", "Convert", "NonConvert", "Lang1", "Lang2",
	"ContextMenu", "ControlLeft", "ShiftLeft", "AltLeft", "MetaLeft", "ControlRight", "ShiftRight", "AltRight", "MetaRight"

};

static_assert ( PAGING_CODES == static_cast < int32_t > ( os::key::META_RIGHT ) + 1 );

int32_t program::paging_run ( ship::player_state& state, const stock::list < stock::text >& arguments ) {

	const char* given = option_value ( arguments, "--page" );
	uint32_t port = PAGING_PORT;
	int32_t rate = option_number ( arguments, "--rate", PAGING_RATE );
	stock::text why;

	if ( given && !stock::starts ( given, "--" ) && ( stock::scan_natural ( given, stock::length ( given ), port ).used != stock::length ( given ) || port > 65535 ) ) {

		dedicated_fail ( "the page has no address", stock::writer ( ).add ( "--page takes a port from 0 to 65535, not " ).add ( given ).take ( ) );

		return 1;

	}

	gpu::device on = gpu::device_open ( gpu::device_options ( ), why );

	if ( !gpu::device_valid ( on ) ) {

		dedicated_fail ( "no GPU device", why );

		return 1;

	}

	paging* made = stock::create < paging > ( stock::memory_tag::NET );
	bool everyone = option_given ( arguments, "--public" );
	os::net_address at = everyone ? os::address_every ( os::address_family::V4, static_cast < uint16_t > ( port ) ) : os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( port ) );
	int32_t code = 1;

	if ( net::visits_open ( made->desk, at, page_write ( state.game.name ), why ) && made->workers.start ( ) ) {

		stock::writer said;

		os::tcp_local ( made->desk.door, at );
		said.add ( "lathe: play at http://" ).add ( os::address_print ( at ) ).add ( "/#" ).add ( made->desk.key ).letter ( '\n' );

		if ( everyone )
			said.add ( "lathe: from another computer, put this one's address in place of 0.0.0.0\n" );

		os::console_write ( said.get ( ), said.size ( ) );
		code = paging_loop ( *made, state, on, 1000000000ll / stock::clamp ( rate, 1, PAGING_RATE_MOST ) );

	} else {

		dedicated_fail ( "the page did not open", why );

	}

	made->workers.stop ( );
	stock::destroy ( made );
	gpu::device_close ( on );

	return code;

}

int32_t program::paging_loop ( paging& of, ship::player_state& state, gpu::device on, int64_t interval ) {

	running_turn turn ( state, false );
	stock::list < uint8_t > pixels;
	stock::text why;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	int64_t next = os::clock_now ( );
	int32_t code = 0;

	os::stopping_begin ( );
	os::events_begin ( );

	while ( !os::stopping_asked ( ) ) {

		paging_visits ( of, turn, os::clock_now ( ) );

		int64_t now = os::clock_now ( );

		if ( !running_step ( turn, now ) ) {

			code = 1;

			break;

		}

		paging_sound ( of, match::online_shown ( state.online ).hearing );

		if ( paging_waits ( of ) ) {

			int64_t drawing_from = os::clock_now ( );

			if ( !graphics::offscreen_draw ( on, state.game.width, state.game.height, clear, paging_fill, &turn, pixels, why ) ) {

				dedicated_fail ( "the picture was not drawn", why );
				code = 1;

				break;

			}

			paging_show ( of, pixels, state.game.width, state.game.height, os::clock_now ( ) );
			play::delays_picture ( state.presses, drawing_from, os::clock_now ( ) );

		}

		next = stock::max ( next + interval, now );
		os::clock_rest_until ( next );

	}

	os::events_end ( );

	return code;

}

void program::paging_visits ( paging& of, running_turn& turn, int64_t now ) {

	net::visit* player = nullptr;

	net::visits_update ( of.desk, now );

	for ( net::visit* one : of.desk.visits ) {

		if ( one->step != net::visit_step::WELCOME )
			continue;

		if ( !player )
			player = one;

		if ( one != player && !one->told ) {

			one->told = true;
			net::visits_words ( *one, "watching" );

		}

	}

	if ( player != of.player ) {

		paging_release ( turn );
		play::phoning_begin ( match::online_shown ( turn.state.online ).phoning, false );
		of.typing = stock::text ( );
		of.player = player;

		if ( player )
			net::visits_words ( *player, "playing" );

	}

	for ( net::visit* one : of.desk.visits )
		if ( one->step == net::visit_step::WELCOME )
			paging_hear ( of, *one, turn, now );

	paging_ask ( of, match::online_shown ( turn.state.online ), now );
	os::events_settle ( );

}

void program::paging_ask ( paging& of, play::play_state& shown, int64_t now ) {

	const char* senses [ lathe::PHONE_SENSES ] = { " place", " heading" };
	play::phoning_state& phone = shown.phoning;
	bool here = of.player != nullptr;

	if ( phone.here != here )
		play::phoning_begin ( phone, here );

	if ( !here )
		return;

	uint32_t wanted = play::phoning_wanted ( phone, now );
	stock::text typing = paging_typing ( shown.stage.ui );

	if ( wanted != phone.told ) {

		stock::writer said;

		said.add ( "want" );

		for ( uint32_t i = 0; i < lathe::PHONE_SENSES; i++ )
			if ( ( wanted & 1u << i ) != 0 )
				said.add ( senses [ i ] );

		phone.told = wanted;
		net::visits_words ( *of.player, said.get ( ) );

	}

	if ( typing == of.typing )
		return;

	net::visits_words ( *of.player, typing.empty ( ) ? "keys" : typing.get ( ) );
	of.typing = stock::move ( typing );

}

stock::text program::paging_typing ( const gui::context& ui ) {

	stock::writer said;

	for ( const gui::node& one : ui.nodes ) {

		if ( one.kind != gui::node_kind::FIELD || !one.focused )
			continue;

		said.add ( "keys " ).number ( stock::round_to_int32 ( one.x ) ).letter ( ' ' ).number ( stock::round_to_int32 ( one.y ) ).letter ( ' ' ).number ( stock::round_to_int32 ( one.width ) ).letter ( ' ' ).number ( stock::round_to_int32 ( one.height ) );

		break;

	}

	return said.take ( );

}

bool program::paging_sense ( const stock::text& words, play::phoning_state& into, int64_t now ) {

	double place [ 4 ] = { };
	double angles [ 4 ] = { };
	double degrees = 0.0;

	if ( words.starts ( "place " ) )
		return paging_numbers ( words.part ( 6, words.size ( ) - 6 ), place, 4 ) && play::phoning_place ( into, place, now );

	if ( words == "refuse place" || words == "refuse heading" ) {

		play::phoning_refuse ( into, words == "refuse place" ? lathe::PHONE_PLACE : lathe::PHONE_HEADING );

		return true;

	}

	if ( words.starts ( "facing " ) && paging_numbers ( words.part ( 7, words.size ( ) - 7 ), angles, 4 ) )
		degrees = play::phoning_facing ( angles [ 0 ], angles [ 1 ], angles [ 2 ], angles [ 3 ] );
	else if ( !words.starts ( "heading " ) || !paging_numbers ( words.part ( 8, words.size ( ) - 8 ), &degrees, 1 ) )
		return false;

	play::phoning_head ( into, degrees );

	return true;

}

void program::paging_hear ( paging& of, net::visit& from, running_turn& turn, int64_t now ) {

	for ( const net::web_message& one : from.talk.messages ) {

		stock::text words ( reinterpret_cast < const char* > ( one.bytes.data ( ) ), one.bytes.count ( ) );
		os::event got = os::event_make ( nullptr, os::event_kind::NONE );
		uint32_t number = 0;

		if ( !one.words )
			continue;

		if ( words.starts ( "seen " ) && stock::scan_natural ( words.get ( ) + 5, words.size ( ) - 5, number ).fine && number > from.seen && number <= from.shown )
			from.seen = number;
		else if ( words == "film" )
			from.film = true;
		else if ( words == "again" )
			from.follows = false;
		else if ( &from == of.player && words == "away" )
			paging_release ( turn );
		else if ( &from == of.player && paging_unit ( words, turn.unit ) )
			continue;
		else if ( &from == of.player && paging_sense ( words, match::online_shown ( turn.state.online ).phoning, now ) )
			continue;
		else if ( &from == of.player && paging_read ( words, turn.state.game, got ) )
			paging_take ( turn, got );

	}

	from.talk.messages.clear ( );

}

bool program::paging_read ( const stock::text& words, const ship::game_manifest& game, os::event& out ) {

	const os::mouse_button buttons [ 5 ] = { os::mouse_button::LEFT, os::mouse_button::MIDDLE, os::mouse_button::RIGHT, os::mouse_button::BACK, os::mouse_button::FORWARD };
	int32_t space = words.find ( " " );
	stock::text act = words.part ( 0, stock::max ( space, 0 ) );
	stock::text rest = words.part ( space + 1, words.size ( ) - space - 1 );
	const char* touches [ PAGING_TOUCHES ] = { "touch", "slide", "lift", "drop" };
	float numbers [ 2 ] = { };

	for ( int32_t i = 0; i < PAGING_TOUCHES; i++ )
		if ( act == touches [ i ] )
			return paging_touch ( rest, static_cast < os::event_kind > ( static_cast < int32_t > ( os::event_kind::CONTACT_DOWN ) + i ), game, out );

	if ( act == "down" || act == "up" ) {

		out.kind = act == "down" ? os::event_kind::KEY_DOWN : os::event_kind::KEY_UP;
		out.pressed = paging_key ( rest );

		return out.pressed != os::key::NONE;

	}

	if ( act == "text" ) {

		out.kind = os::event_kind::TEXT;

		if ( rest.empty ( ) || rest.size ( ) > 4 )
			return false;

		os::event_keep ( out, rest.get ( ), rest.size ( ) );

		return true;

	}

	if ( act == "at" ) {

		out.kind = os::event_kind::MOUSE_MOVED;

		if ( !paging_numbers ( rest, numbers, 2 ) )
			return false;

		out.x = static_cast < int32_t > ( stock::clamp ( numbers [ 0 ], 0.0f, static_cast < float > ( game.width - 1 ) ) );
		out.y = static_cast < int32_t > ( stock::clamp ( numbers [ 1 ], 0.0f, static_cast < float > ( game.height - 1 ) ) );

		return true;

	}

	if ( act == "turn" ) {

		out.kind = os::event_kind::MOUSE_MOTION;

		if ( !paging_numbers ( rest, numbers, 2 ) )
			return false;

		out.delta_x = stock::clamp ( numbers [ 0 ], -PAGING_TURN_MOST, PAGING_TURN_MOST );
		out.delta_y = stock::clamp ( numbers [ 1 ], -PAGING_TURN_MOST, PAGING_TURN_MOST );

		return true;

	}

	if ( !paging_numbers ( rest, numbers, 1 ) )
		return false;

	if ( act == "wheel" ) {

		out.kind = os::event_kind::MOUSE_WHEEL;
		out.delta_y = stock::clamp ( numbers [ 0 ], -1.0f, 1.0f );

		return true;

	}

	if ( ( act != "press" && act != "release" ) || numbers [ 0 ] < 0.0f || numbers [ 0 ] >= 5.0f )
		return false;

	out.kind = act == "press" ? os::event_kind::MOUSE_DOWN : os::event_kind::MOUSE_UP;
	out.button = buttons [ static_cast < int32_t > ( numbers [ 0 ] ) ];

	return true;

}

bool program::paging_touch ( const stock::text& words, os::event_kind kind, const ship::game_manifest& game, os::event& out ) {

	float numbers [ PAGING_TOUCH_NUMBERS ] = { };

	if ( !paging_numbers ( words, numbers, PAGING_TOUCH_NUMBERS ) || numbers [ 0 ] < 0.0f || numbers [ 0 ] >= PAGING_TOUCH_IDS || numbers [ 1 ] < 0.0f || numbers [ 1 ] >= 3.0f )
		return false;

	out.kind = kind;
	out.touch.id = static_cast < uint32_t > ( numbers [ 0 ] );
	out.touch.tool = static_cast < os::contact_tool > ( static_cast < int32_t > ( numbers [ 1 ] ) );
	out.touch.down = numbers [ 2 ] != 0.0f;
	out.touch.barrel = numbers [ 3 ] != 0.0f;
	out.touch.x = stock::clamp ( numbers [ 4 ], 0.0f, static_cast < float > ( game.width - 1 ) );
	out.touch.y = stock::clamp ( numbers [ 5 ], 0.0f, static_cast < float > ( game.height - 1 ) );
	out.touch.pressure = stock::clamp ( numbers [ 6 ], 0.0f, 1.0f );
	out.touch.tilt_x = stock::clamp ( numbers [ 7 ], -PAGING_TILT_MOST, PAGING_TILT_MOST );
	out.touch.tilt_y = stock::clamp ( numbers [ 8 ], -PAGING_TILT_MOST, PAGING_TILT_MOST );
	out.touch.twist = stock::clamp ( numbers [ 9 ], 0.0f, PAGING_TWIST_MOST );
	out.x = static_cast < int32_t > ( out.touch.x );
	out.y = static_cast < int32_t > ( out.touch.y );

	return true;

}

bool program::paging_unit ( const stock::text& words, float& out ) {

	float unit = 0.0f;

	if ( !words.starts ( "unit " ) || !paging_numbers ( words.part ( 5, words.size ( ) - 5 ), &unit, 1 ) )
		return false;

	out = stock::clamp ( unit, PAGING_UNIT_LEAST, PAGING_UNIT_MOST );

	return true;

}

os::key program::paging_key ( const stock::text& code ) {

	for ( int32_t i = 1; i < PAGING_CODES; i++ )
		if ( code == paging_codes [ i ] )
			return static_cast < os::key > ( i );

	return os::key::NONE;

}

void program::paging_take ( running_turn& turn, const os::event& got ) {

	os::event made = got;
	const gui::pointer_state& pointer = match::online_shown ( turn.state.online ).stage.pointer;
	bool key = got.kind == os::event_kind::KEY_DOWN || got.kind == os::event_kind::KEY_UP;
	bool button = got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP;
	bool down = got.kind == os::event_kind::KEY_DOWN || got.kind == os::event_kind::MOUSE_DOWN;

	if ( got.kind == os::event_kind::MOUSE_MOTION || got.kind == os::event_kind::MOUSE_MOVED )
		turn.grasped = got.kind == os::event_kind::MOUSE_MOTION;

	if ( key || button ) {

		bool& held = key ? turn.held.keys [ static_cast < int32_t > ( got.pressed ) ] : turn.held.mouse [ static_cast < int32_t > ( got.button ) ];

		if ( held == down )
			return;

		held = down;

	}

	if ( button ) {

		made.x = static_cast < int32_t > ( pointer.x );
		made.y = static_cast < int32_t > ( pointer.y );

	}

	running_event ( turn, made );

}

void program::paging_release ( running_turn& turn ) {

	os::event made = os::event_make ( nullptr, os::event_kind::KEY_UP );

	play::handling_drop ( match::online_shown ( turn.state.online ), made.time, turn.held );

	for ( int32_t i = 1; i < DEVICES_KEYS; i++ ) {

		made.pressed = static_cast < os::key > ( i );
		paging_take ( turn, made );

	}

	made.kind = os::event_kind::MOUSE_UP;

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ ) {

		made.button = static_cast < os::mouse_button > ( i );
		paging_take ( turn, made );

	}

}

void program::paging_sound ( paging& of, play::hearing_state& heard ) {

	const sound::mixer_settings& settings = heard.mixer.settings;
	stock::list < uint8_t > bytes;

	if ( heard.keeping && !heard.unheard.empty ( ) && of.player ) {

		uint8_t head [ 6 ] = { static_cast < uint8_t > ( paging_kind::SOUND ), static_cast < uint8_t > ( settings.channels ) };

		stock::write_be32 ( head + 2, static_cast < uint32_t > ( settings.sample_rate ) );
		bytes.add ( head, 6 );
		bytes.resize ( 6 + heard.unheard.count ( ) * 2 );

		for ( int32_t i = 0; i < heard.unheard.count ( ); i++ )
			stock::write_le16 ( bytes.data ( ) + 6 + i * 2, static_cast < uint16_t > ( static_cast < int16_t > ( stock::clamp ( heard.unheard [ i ], -1.0f, 1.0f ) * 32767.0f ) ) );

		for ( net::visit* one : of.desk.visits )
			if ( one->step == net::visit_step::WELCOME )
				net::visits_say ( *one, net::chatter_kind::BYTES, bytes.data ( ), bytes.count ( ) );

	}

	heard.unheard.clear ( );
	heard.keeping = true;

}

bool program::paging_ready ( const net::visit& one ) {

	return one.step == net::visit_step::WELCOME && one.shown - one.seen < PAGING_FLYING;

}

bool program::paging_waits ( const paging& of ) {

	const net::visit* leader = paging_leader ( of );

	for ( const net::visit* one : of.desk.visits )
		if ( ( !one->film || one == leader ) && paging_ready ( *one ) )
			return true;

	return false;

}

const net::visit* program::paging_leader ( const paging& of ) {

	for ( const net::visit* one : of.desk.visits )
		if ( one->step == net::visit_step::WELCOME && one->film )
			return one;

	return nullptr;

}

bool program::paging_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	running_turn& turn = *static_cast < running_turn* > ( given );

	running_picture ( turn, paint, turn.state.game.width, turn.state.game.height, turn.previous );

	return true;

}

void program::paging_show ( paging& of, const stock::list < uint8_t >& pixels, int32_t width, int32_t height, int64_t now ) {

	const net::visit* leader = paging_leader ( of );
	bool still = false;

	of.drawn++;

	if ( of.player )
		paging_adapt ( of, paging_ready ( *of.player ) );

	for ( const net::visit* one : of.desk.visits )
		still = still || ( !one->film && paging_ready ( *one ) );

	if ( still ) {

		stock::list < uint8_t > picture;

		image::jpeg_write ( pixels.data ( ), width, height, of.quality, of.workers, picture );
		paging_picture ( of, picture );

	}

	if ( leader && paging_ready ( *leader ) )
		paging_film ( of, pixels, width, height, now );

}

void program::paging_picture ( paging& of, const stock::list < uint8_t >& picture ) {

	stock::list < uint8_t > bytes;
	uint8_t head [ 5 ] = { static_cast < uint8_t > ( paging_kind::PICTURE ) };

	stock::write_be32 ( head + 1, of.drawn );
	bytes.add ( head, 5 );
	bytes.add ( picture.data ( ), picture.count ( ) );

	for ( net::visit* one : of.desk.visits ) {

		if ( one->film || !paging_ready ( *one ) )
			continue;

		net::visits_say ( *one, net::chatter_kind::BYTES, bytes.data ( ), bytes.count ( ) );
		one->shown = of.drawn;

	}

}

void program::paging_film ( paging& of, const stock::list < uint8_t >& pixels, int32_t width, int32_t height, int64_t now ) {

	bool waiting = false;
	bool followed = false;

	for ( const net::visit* one : of.desk.visits ) {

		if ( !one->film || !paging_ready ( *one ) )
			continue;

		waiting = waiting || !one->follows;
		followed = followed || one->follows;

	}

	bool whole = waiting && ( !of.film.started || now - of.whole_from >= PAGING_WHOLE_REST );
	stock::list < uint8_t > written;

	if ( !whole && !followed )
		return;

	if ( of.film.width != width || of.film.height != height )
		video::vp8_begin ( of.film, width, height );

	int32_t step = stock::max ( 100 - of.quality - of.finer, PAGING_FINEST );

	if ( !video::vp8_write ( of.film, pixels.data ( ), step, whole, of.workers, written ) )
		return;

	if ( written.count ( ) > of.film.squares.count ( ) * PAGING_BUSY )
		of.finer = 0;
	else if ( written.count ( ) < of.film.squares.count ( ) )
		of.finer = 100 - of.quality - step + PAGING_FINER_STEP;

	stock::list < uint8_t > bytes;
	uint8_t head [ 6 ] = { static_cast < uint8_t > ( paging_kind::FILM ) };

	if ( of.film.whole )
		of.whole_from = now;

	stock::write_be32 ( head + 1, of.drawn );
	head [ 5 ] = of.film.whole ? 1 : 0;
	bytes.add ( head, 6 );
	bytes.add ( written.data ( ), written.count ( ) );

	for ( net::visit* one : of.desk.visits ) {

		if ( !one->film || one->step != net::visit_step::WELCOME )
			continue;

		one->follows = paging_ready ( *one ) && ( one->follows || of.film.whole );

		if ( !one->follows )
			continue;

		net::visits_say ( *one, net::chatter_kind::BYTES, bytes.data ( ), bytes.count ( ) );
		one->shown = of.drawn;

	}

}

void program::paging_adapt ( paging& of, bool ready ) {

	of.steady = ready ? of.steady + 1 : 0;

	if ( !ready )
		of.quality = stock::max ( of.quality - PAGING_QUALITY_STEP, PAGING_QUALITY_LEAST );

	if ( of.steady < PAGING_STEADY )
		return;

	of.quality = stock::min ( of.quality + PAGING_QUALITY_STEP, PAGING_QUALITY );
	of.steady = 0;

}