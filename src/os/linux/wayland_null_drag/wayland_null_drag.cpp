#include "os/linux/wayland_null_drag/wayland_null_drag.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/time/clock/clock.h"

#if defined ( __linux__ )

constinit const char* const os::wayland_null_drag_kinds [ WAYLAND_NULL_DRAG_KINDS ] = { "text/uri-list", "text/plain;charset=utf-8", "application/x-kde4-urilist" };

void os::wayland_null_drag_order ( wayland_null_server& server, const wayland_null_order& order ) {

	wayland_null_client* client = wayland_null_owner ( server, order.surface );
	wayland_null_drag& drag = server.drag;
	uint32_t time = static_cast < uint32_t > ( clock_now ( ) / 1000000ll );
	int32_t started = 0;

	if ( !client || client->data_device == 0 )
		return;

	if ( order.kind == WAYLAND_NULL_DRAG ) {

		drag = wayland_null_drag ( );
		drag.socket = client->socket;
		drag.surface = order.surface;
		drag.words = order.words;
		drag.source_actions = static_cast < uint32_t > ( order.fifth );
		drag.offer = client->next_offer++;
		client->offers.push ( drag.offer );
		started = wayland_null_begin ( *client, client->data_device, 0 );
		wayland_put ( client->out, drag.offer );
		wayland_end ( client->out, started );

		for ( int32_t i = 0; i < WAYLAND_NULL_DRAG_KINDS; i++ ) {

			if ( ( order.fourth & ( 1 << i ) ) == 0 )
				continue;

			started = wayland_null_begin ( *client, drag.offer, 0 );
			wayland_put_text ( client->out, wayland_null_drag_kinds [ i ], stock::length ( wayland_null_drag_kinds [ i ] ) );
			wayland_end ( client->out, started );

		}

		started = wayland_null_begin ( *client, drag.offer, 1 );
		wayland_put ( client->out, drag.source_actions );
		wayland_end ( client->out, started );
		started = wayland_null_begin ( *client, client->data_device, 1 );
		wayland_put ( client->out, client->serial++ );
		wayland_put ( client->out, order.surface );
		wayland_put ( client->out, static_cast < uint32_t > ( order.first * 256 ) );
		wayland_put ( client->out, static_cast < uint32_t > ( order.second * 256 ) );
		wayland_put ( client->out, drag.offer );
		wayland_end ( client->out, started );

		return;

	}

	if ( drag.offer == 0 || drag.socket != client->socket )
		return;

	if ( order.kind == WAYLAND_NULL_DRAG_MOVE ) {

		started = wayland_null_begin ( *client, client->data_device, 3 );
		wayland_put ( client->out, time );
		wayland_put ( client->out, static_cast < uint32_t > ( order.first * 256 ) );
		wayland_put ( client->out, static_cast < uint32_t > ( order.second * 256 ) );
		wayland_end ( client->out, started );

	} else if ( order.kind == WAYLAND_NULL_DRAG_DROP || order.kind == WAYLAND_NULL_DRAG_LEAVE ) {

		bool dropped = order.kind == WAYLAND_NULL_DRAG_DROP && drag.action != 0 && !drag.accepted.empty ( );

		started = wayland_null_begin ( *client, client->data_device, dropped ? 4u : 2u );
		wayland_end ( client->out, started );

	}

}

bool os::wayland_null_drag_request ( wayland_null_server& server, wayland_null_client& client, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_null_drag& drag = server.drag;
	int32_t at = 0;

	if ( drag.offer == 0 || object != drag.offer || client.socket != drag.socket )
		return false;

	if ( opcode == 0 ) {

		wayland_get ( body, size, at );
		drag.accepted = wayland_get_text ( body, size, at );
		drag.answered = true;

	} else if ( opcode == 1 ) {

		stock::text mime = wayland_get_text ( body, size, at );

		if ( client.files.empty ( ) )
			return true;

		int32_t file = client.files [ 0 ];

		client.files.remove ( 0 );
		drag.receives++;

		if ( mime == wayland_null_drag_kinds [ 0 ] || mime == wayland_null_drag_kinds [ 2 ] )
			wayland_pipe_write ( file, drag.words.get ( ), drag.words.size ( ), WAYLAND_COPY_WAIT );

		linux_call ( LINUX_CALL_CLOSE, file );

	} else if ( opcode == 2 ) {

		int32_t found = client.offers.find ( object );

		if ( found >= 0 )
			client.offers.remove ( found );

		drag.gone = true;

	} else if ( opcode == 3 ) {

		drag.finished = true;

	} else if ( opcode == 4 ) {

		drag.actions = wayland_get ( body, size, at );

		uint32_t preferred = wayland_get ( body, size, at );
		uint32_t common = drag.actions & drag.source_actions;

		drag.action = ( preferred & common ) != 0 ? preferred : common & ( ~common + 1u );

		int32_t started = wayland_null_begin ( client, object, 2 );

		wayland_put ( client.out, drag.action );
		wayland_end ( client.out, started );

	}

	return true;

}

#endif