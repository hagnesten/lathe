#include "os/window/window_null/window_null.h"
#include "os/linux/window/window.h"
#include "os/linux/wayland_null/wayland_null.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"

#if defined ( _WIN32 )

bool os::window_null_start ( const stock::text& folder ) {

	return false;

}

void os::window_null_stop ( ) {

}

bool os::window_null_settle ( ) {

	return false;

}

bool os::window_null_offer ( const window* on, int32_t width, int32_t height, bool maximized ) {

	return false;

}

bool os::window_null_ask_close ( const window* on ) {

	return false;

}

bool os::window_null_key ( const window* on, key which, bool down ) {

	return false;

}

bool os::window_null_point ( const window* on, int32_t x, int32_t y ) {

	return false;

}

bool os::window_null_button ( const window* on, mouse_button which, bool down ) {

	return false;

}

bool os::window_null_turn ( const window* on, float x, float y ) {

	return false;

}

bool os::window_null_locked ( const window* on ) {

	return false;

}

bool os::window_null_wheel ( const window* on, int32_t steps ) {

	return false;

}

bool os::window_null_contact ( const window* on, event_kind step, const contact& what ) {

	return false;

}

bool os::window_null_picture ( const window* on, stock::list < uint32_t >& pixels, int32_t& width, int32_t& height ) {

	pixels.clear ( );
	width = 0;
	height = 0;

	return false;

}

stock::text os::window_null_title ( const window* on ) {

	return stock::text ( );

}

bool os::window_null_grabs ( const window* on, int32_t& moves, int32_t& resizes ) {

	moves = 0;
	resizes = 0;

	return false;

}

uint32_t os::window_null_surface ( const window* on ) {

	return 0;

}

bool os::window_null_select_text ( const char* words, uint32_t kinds ) {

	return false;

}

bool os::window_null_paste_text ( const char* kind, stock::text& out ) {

	out = stock::text ( );

	return false;

}

bool os::window_null_selection_kinds ( stock::list < stock::text >& out ) {

	out.clear ( );

	return false;

}

bool os::window_null_hide ( uint32_t globals ) {

	return false;

}

bool os::window_null_scale ( int32_t fraction, int32_t output_scale ) {

	return false;

}

bool os::window_null_view ( const window* on, window_null_look& out ) {

	out = window_null_look ( );

	return false;

}

bool os::window_null_icon ( const window* on, stock::list < uint32_t >& pixels, int32_t& size ) {

	pixels.clear ( );
	size = 0;

	return false;

}

bool os::window_null_preedit ( const window* on, const char* words, int32_t cursor ) {

	return false;

}

bool os::window_null_commit_text ( const window* on, const char* words ) {

	return false;

}

bool os::window_null_text_state ( const window* on, bool& enabled, int32_t* area ) {

	enabled = false;

	return false;

}

bool os::window_null_output_add ( int32_t x, int32_t y, int32_t width, int32_t height, int32_t fraction, const char* name ) {

	return false;

}

bool os::window_null_output_remove ( int32_t index ) {

	return false;

}

bool os::window_null_enter ( const window* on, int32_t index ) {

	return false;

}

bool os::window_null_select_primary ( const char* words, uint32_t kinds ) {

	return false;

}

bool os::window_null_paste_primary ( const char* kind, stock::text& out ) {

	out = stock::text ( );

	return false;

}

bool os::window_null_primary_kinds ( stock::list < stock::text >& out ) {

	out.clear ( );

	return false;

}

bool os::window_null_fetch ( int32_t order_kind, const char* kind, stock::text& out ) {

	out = stock::text ( );

	return false;

}

bool os::window_null_drag ( const window* on, int32_t x, int32_t y, const char* uris, uint32_t kinds, uint32_t actions ) {

	return false;

}

bool os::window_null_drag_step ( const window* on, int32_t kind, int32_t x, int32_t y ) {

	return false;

}

bool os::window_null_drag_state ( window_null_dragged& out ) {

	out = window_null_dragged ( );

	return false;

}

#elif defined ( __linux__ )

bool os::window_null_drag ( const window* on, int32_t x, int32_t y, const char* uris, uint32_t kinds, uint32_t actions ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_DRAG;
	order.surface = window_null_surface ( on );
	order.first = x;
	order.second = y;
	order.fourth = static_cast < int32_t > ( kinds );
	order.fifth = static_cast < int32_t > ( actions );
	order.words = stock::text ( uris ? uris : "" );

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_drag_step ( const window* on, int32_t kind, int32_t x, int32_t y ) {

	wayland_null_order order;

	order.kind = kind;
	order.surface = window_null_surface ( on );
	order.first = x;
	order.second = y;

	return order.surface != 0 && kind > WAYLAND_NULL_DRAG && kind <= WAYLAND_NULL_DRAG_LEAVE && wayland_null_push ( order );

}

bool os::window_null_drag_state ( window_null_dragged& out ) {

	wayland_null_server* server = wayland_null_now.server;

	out = window_null_dragged ( );

	if ( !server )
		return false;

	stock::spin_hold hold ( server->lock );
	const wayland_null_drag& drag = server->drag;

	out.accepted = drag.accepted;
	out.answered = drag.answered;
	out.actions = drag.actions;
	out.action = drag.action;
	out.receives = drag.receives;
	out.finished = drag.finished;
	out.gone = drag.gone;

	return drag.offer != 0;

}

bool os::window_null_select_primary ( const char* words, uint32_t kinds ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_PRIMARY_SELECT;
	order.first = static_cast < int32_t > ( kinds );
	order.words = stock::text ( words ? words : "" );

	return wayland_null_push ( order );

}

bool os::window_null_paste_primary ( const char* kind, stock::text& out ) {

	return window_null_fetch ( WAYLAND_NULL_PRIMARY_PASTE, kind, out );

}

bool os::window_null_primary_kinds ( stock::list < stock::text >& out ) {

	wayland_null_server* server = wayland_null_now.server;

	out.clear ( );

	if ( !server )
		return false;

	stock::spin_hold hold ( server->lock );

	out = server->primary.kinds;

	return server->primary.ours || server->primary.socket >= 0;

}

bool os::window_null_output_add ( int32_t x, int32_t y, int32_t width, int32_t height, int32_t fraction, const char* name ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_OUTPUT;
	order.first = x;
	order.second = y;
	order.third = width;
	order.fourth = height;
	order.fifth = fraction;
	order.words = stock::text ( name ? name : "" );

	return width > 0 && height > 0 && fraction > 0 && wayland_null_push ( order );

}

bool os::window_null_output_remove ( int32_t index ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_OUTPUT_GONE;
	order.first = index;

	return index > 0 && wayland_null_push ( order );

}

bool os::window_null_enter ( const window* on, int32_t index ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_ENTER;
	order.surface = window_null_surface ( on );
	order.first = index;

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_start ( const stock::text& folder ) {

	if ( window_count ( ) > 0 )
		return false;

	if ( windows_now.system )
		window_system_end ( );

	return wayland_null_start ( folder );

}

void os::window_null_stop ( ) {

	if ( windows_now.system && window_count ( ) == 0 )
		window_system_end ( );

	wayland_null_stop ( );

}

bool os::window_null_settle ( ) {

	if ( !wayland_null_settle ( ) )
		return false;

	return !linux_windows_now.wayland || wayland_roundtrip ( *linux_windows_now.wayland );

}

uint32_t os::window_null_surface ( const window* on ) {

	return on && linux_windows_now.wayland && wayland_null_now.server ? static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( on->handle ) ) : 0u;

}

bool os::window_null_offer ( const window* on, int32_t width, int32_t height, bool maximized ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_OFFER;
	order.surface = window_null_surface ( on );
	order.first = width;
	order.second = height;
	order.third = maximized ? 1 : 0;

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_ask_close ( const window* on ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_CLOSE;
	order.surface = window_null_surface ( on );

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_key ( const window* on, key which, bool down ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_KEY;
	order.surface = window_null_surface ( on );
	order.first = static_cast < int32_t > ( key_to_evdev ( which ) );
	order.second = down ? 1 : 0;

	return order.surface != 0 && order.first != 0 && wayland_null_push ( order );

}

bool os::window_null_point ( const window* on, int32_t x, int32_t y ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_POINT;
	order.surface = window_null_surface ( on );
	order.first = x;
	order.second = y;

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_button ( const window* on, mouse_button which, bool down ) {

	const uint32_t codes [ 5 ] = { WAYLAND_BUTTON_LEFT, WAYLAND_BUTTON_RIGHT, WAYLAND_BUTTON_MIDDLE, WAYLAND_BUTTON_SIDE, WAYLAND_BUTTON_EXTRA };
	int32_t index = static_cast < int32_t > ( which );
	wayland_null_order order;

	order.kind = WAYLAND_NULL_BUTTON;
	order.surface = window_null_surface ( on );
	order.first = index >= 0 && index < 5 ? static_cast < int32_t > ( codes [ index ] ) : 0;
	order.second = down ? 1 : 0;

	return order.surface != 0 && order.first != 0 && wayland_null_push ( order );

}

bool os::window_null_turn ( const window* on, float x, float y ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_TURN;
	order.surface = window_null_surface ( on );
	order.first = static_cast < int32_t > ( x * WINDOW_NULL_FIXED );
	order.second = static_cast < int32_t > ( y * WINDOW_NULL_FIXED );

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_locked ( const window* on ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	if ( !server || id == 0 )
		return false;

	stock::spin_hold hold ( server->lock );
	const wayland_null_client* client = wayland_null_owner ( *server, id );

	return client && client->relative != 0 && client->locked == id;

}

bool os::window_null_wheel ( const window* on, int32_t steps ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_WHEEL;
	order.surface = window_null_surface ( on );
	order.first = -steps * WINDOW_NULL_WHEEL_STEP;

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_contact ( const window* on, event_kind step, const contact& what ) {

	bool finger = what.tool == contact_tool::FINGER;
	wayland_null_order order;

	order.kind = finger ? WAYLAND_NULL_FINGER : WAYLAND_NULL_STYLUS;
	order.surface = window_null_surface ( on );
	order.first = static_cast < int32_t > ( step );
	order.second = finger ? static_cast < int32_t > ( what.id ) : static_cast < int32_t > ( what.pressure * WINDOW_NULL_PRESSURE );
	order.third = static_cast < int32_t > ( what.x * WINDOW_NULL_FIXED );
	order.fourth = static_cast < int32_t > ( what.y * WINDOW_NULL_FIXED );
	order.fifth = static_cast < int32_t > ( what.tilt_x * WINDOW_NULL_FIXED );

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_picture ( const window* on, stock::list < uint32_t >& pixels, int32_t& width, int32_t& height ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	pixels.clear ( );
	width = 0;
	height = 0;

	if ( !server || id == 0 )
		return false;

	stock::spin_hold hold ( server->lock );
	wayland_null_client* client = wayland_null_owner ( *server, id );
	wayland_null_surface* surface = client ? wayland_null_surface_of ( *client, id, wayland_kind::SURFACE ) : nullptr;

	if ( !surface || surface->commits == 0 )
		return false;

	pixels = surface->pixels;
	width = surface->width;
	height = surface->height;

	return true;

}

stock::text os::window_null_title ( const window* on ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	if ( !server || id == 0 )
		return stock::text ( );

	stock::spin_hold hold ( server->lock );
	wayland_null_client* client = wayland_null_owner ( *server, id );
	wayland_null_surface* surface = client ? wayland_null_surface_of ( *client, id, wayland_kind::SURFACE ) : nullptr;

	return surface ? surface->title : stock::text ( );

}

bool os::window_null_grabs ( const window* on, int32_t& moves, int32_t& resizes ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	moves = 0;
	resizes = 0;

	if ( !server || id == 0 )
		return false;

	stock::spin_hold hold ( server->lock );
	wayland_null_client* client = wayland_null_owner ( *server, id );
	wayland_null_surface* surface = client ? wayland_null_surface_of ( *client, id, wayland_kind::SURFACE ) : nullptr;

	if ( !surface )
		return false;

	moves = surface->moves;
	resizes = surface->resizes;

	return true;

}

bool os::window_null_select_text ( const char* words, uint32_t kinds ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_SELECT;
	order.first = static_cast < int32_t > ( kinds );
	order.words = stock::text ( words ? words : "" );

	return wayland_null_push ( order );

}

bool os::window_null_paste_text ( const char* kind, stock::text& out ) {

	return window_null_fetch ( WAYLAND_NULL_PASTE, kind, out );

}

bool os::window_null_fetch ( int32_t order_kind, const char* kind, stock::text& out ) {

	int32_t files [ 2 ] = { -1, -1 };
	wayland_null_order order;
	stock::list < char > got;

	out = stock::text ( );

	if ( !wayland_null_now.server || linux_failed ( linux_call ( LINUX_CALL_PIPE2, files, LINUX_O_CLOEXEC ) ) )
		return false;

	order.kind = order_kind;
	order.first = files [ 1 ];
	order.words = stock::text ( kind ? kind : "" );

	if ( !wayland_null_push ( order ) ) {

		linux_call ( LINUX_CALL_CLOSE, files [ 0 ] );
		linux_call ( LINUX_CALL_CLOSE, files [ 1 ] );

		return false;

	}

	bool fine = window_null_settle ( ) && wayland_pipe_read ( files [ 0 ], WAYLAND_PASTE_WAIT, WAYLAND_PASTE_MOST, got );

	linux_call ( LINUX_CALL_CLOSE, files [ 0 ] );
	out = stock::text ( got.data ( ), got.count ( ) );

	return fine && !got.empty ( );

}

bool os::window_null_selection_kinds ( stock::list < stock::text >& out ) {

	wayland_null_server* server = wayland_null_now.server;

	out.clear ( );

	if ( !server )
		return false;

	stock::spin_hold hold ( server->lock );

	out = server->selection.kinds;

	return server->selection.ours || server->selection.socket >= 0;

}

bool os::window_null_hide ( uint32_t globals ) {

	wayland_null_server* server = wayland_null_now.server;

	if ( !server )
		return false;

	stock::spin_hold hold ( server->lock );

	server->hidden = globals;

	return true;

}

bool os::window_null_scale ( int32_t fraction, int32_t output_scale ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_SCALE;
	order.first = fraction;
	order.second = output_scale;

	return wayland_null_push ( order );

}

bool os::window_null_view ( const window* on, window_null_look& out ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	out = window_null_look ( );

	if ( !server || id == 0 )
		return false;

	stock::spin_hold hold ( server->lock );
	wayland_null_client* client = wayland_null_owner ( *server, id );
	wayland_null_surface* surface = client ? wayland_null_surface_of ( *client, id, wayland_kind::SURFACE ) : nullptr;

	if ( !surface )
		return false;

	out.width = surface->width;
	out.height = surface->height;
	out.buffer_scale = surface->buffer_scale;
	out.destination_width = surface->destination_width;
	out.destination_height = surface->destination_height;
	out.viewed = surface->viewport != 0;
	out.fractional = surface->fraction != 0;

	return true;

}

bool os::window_null_icon ( const window* on, stock::list < uint32_t >& pixels, int32_t& size ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	pixels.clear ( );
	size = 0;

	if ( !server || id == 0 )
		return false;

	stock::spin_hold hold ( server->lock );
	wayland_null_client* client = wayland_null_owner ( *server, id );
	wayland_null_surface* surface = client ? wayland_null_surface_of ( *client, id, wayland_kind::SURFACE ) : nullptr;

	if ( !surface || surface->icon_size <= 0 )
		return false;

	pixels = surface->icon;
	size = surface->icon_size;

	return true;

}

bool os::window_null_preedit ( const window* on, const char* words, int32_t cursor ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_PREEDIT;
	order.surface = window_null_surface ( on );
	order.first = cursor;
	order.words = stock::text ( words ? words : "" );

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_commit_text ( const window* on, const char* words ) {

	wayland_null_order order;

	order.kind = WAYLAND_NULL_COMMIT_TEXT;
	order.surface = window_null_surface ( on );
	order.words = stock::text ( words ? words : "" );

	return order.surface != 0 && wayland_null_push ( order );

}

bool os::window_null_text_state ( const window* on, bool& enabled, int32_t* area ) {

	wayland_null_server* server = wayland_null_now.server;
	uint32_t id = window_null_surface ( on );

	enabled = false;

	if ( !server || id == 0 )
		return false;

	stock::spin_hold hold ( server->lock );
	wayland_null_client* client = wayland_null_owner ( *server, id );

	if ( !client || client->text_input == 0 )
		return false;

	enabled = client->text_enabled;

	for ( int32_t i = 0; area && i < 4; i++ )
		area [ i ] = client->text_area [ i ];

	return true;

}

#endif