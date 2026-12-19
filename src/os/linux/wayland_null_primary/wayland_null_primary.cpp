#include "os/linux/wayland_null_primary/wayland_null_primary.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"

#if defined ( __linux__ )

void os::wayland_null_primary_request ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::PRIMARY_MANAGER ) {

		uint32_t id = wayland_get ( body, size, at );

		if ( opcode == 0 ) {

			wayland_null_source made;

			made.id = id;
			wayland_null_object ( client, id, wayland_kind::PRIMARY_SOURCE );
			client.primary_sources.push ( stock::move ( made ) );

		} else if ( opcode == 1 ) {

			wayland_null_object ( client, id, wayland_kind::PRIMARY_DEVICE );
			client.primary_device = id;
			wayland_null_primary_offer ( server, client );

		}

		return;

	}

	if ( kind == wayland_kind::PRIMARY_SOURCE ) {

		for ( int32_t i = 0; i < client.primary_sources.count ( ); i++ ) {

			if ( client.primary_sources [ i ].id != object )
				continue;

			if ( opcode == 0 ) {

				client.primary_sources [ i ].kinds.push ( wayland_get_text ( body, size, at ) );

			} else if ( opcode == 1 ) {

				client.primary_sources.remove ( i );

				if ( !server.primary.ours && server.primary.socket == client.socket && server.primary.source == object )
					wayland_null_primary_select ( server, -1, 0, stock::list < stock::text > ( ), stock::text ( ), false );

			}

			return;

		}

		return;

	}

	if ( kind == wayland_kind::PRIMARY_DEVICE ) {

		if ( opcode == 0 ) {

			uint32_t source = wayland_get ( body, size, at );
			const wayland_null_source* found = nullptr;
			stock::list < stock::text > kinds;

			for ( const wayland_null_source& one : client.primary_sources )
				if ( one.id == source )
					found = &one;

			if ( found )
				kinds = found->kinds;

			wayland_null_primary_select ( server, found ? client.socket : -1, found ? source : 0u, kinds, stock::text ( ), false );

		} else if ( opcode == 1 ) {

			client.primary_device = 0;

		}

		return;

	}

	if ( kind != wayland_kind::PRIMARY_OFFER )
		return;

	if ( opcode == 0 ) {

		stock::text mime = wayland_get_text ( body, size, at );

		if ( client.files.empty ( ) )
			return;

		int32_t file = client.files [ 0 ];

		client.files.remove ( 0 );
		wayland_null_primary_receive ( server, mime, file );

	} else if ( opcode == 1 ) {

		int32_t found = client.primary_offers.find ( object );

		if ( found >= 0 )
			client.primary_offers.remove ( found );

	}

}

void os::wayland_null_primary_select ( wayland_null_server& server, int32_t socket, uint32_t source, const stock::list < stock::text >& kinds, const stock::text& words, bool ours ) {

	wayland_null_selection& now = server.primary;

	if ( !now.ours && now.socket >= 0 && ( now.socket != socket || now.source != source ) ) {

		wayland_null_client* before = wayland_null_client_of ( server, now.socket );

		if ( before ) {

			int32_t started = wayland_null_begin ( *before, now.source, 1 );

			wayland_end ( before->out, started );

		}

	}

	now.socket = ours ? -1 : socket;
	now.source = ours ? 0u : source;
	now.ours = ours;
	now.kinds = kinds;
	now.words = words;

	for ( wayland_null_client& one : server.clients )
		wayland_null_primary_offer ( server, one );

}

void os::wayland_null_primary_offer ( wayland_null_server& server, wayland_null_client& client ) {

	if ( client.primary_device == 0 )
		return;

	uint32_t offer = 0;
	int32_t started = 0;

	if ( server.primary.ours || server.primary.socket >= 0 ) {

		offer = client.next_offer++;
		client.primary_offers.push ( offer );
		started = wayland_null_begin ( client, client.primary_device, 0 );
		wayland_put ( client.out, offer );
		wayland_end ( client.out, started );

		for ( const stock::text& kind : server.primary.kinds ) {

			started = wayland_null_begin ( client, offer, 0 );
			wayland_put_text ( client.out, kind.get ( ), kind.size ( ) );
			wayland_end ( client.out, started );

		}

	}

	started = wayland_null_begin ( client, client.primary_device, 1 );
	wayland_put ( client.out, offer );
	wayland_end ( client.out, started );

}

void os::wayland_null_primary_receive ( wayland_null_server& server, const stock::text& kind, int32_t file ) {

	wayland_null_selection& now = server.primary;
	wayland_null_client* owner = !now.ours && now.socket >= 0 ? wayland_null_client_of ( server, now.socket ) : nullptr;

	if ( now.ours ) {

		wayland_pipe_write ( file, now.words.get ( ), now.words.size ( ), WAYLAND_COPY_WAIT );
		linux_call ( LINUX_CALL_CLOSE, file );

		return;

	}

	if ( !owner ) {

		linux_call ( LINUX_CALL_CLOSE, file );

		return;

	}

	int32_t started = wayland_null_begin ( *owner, now.source, 0 );

	wayland_put_text ( owner->out, kind.get ( ), kind.size ( ) );
	wayland_end ( owner->out, started );
	owner->out_files.push ( file );

}

void os::wayland_null_primary_order ( wayland_null_server& server, const wayland_null_order& order ) {

	if ( order.kind == WAYLAND_NULL_PRIMARY_SELECT ) {

		stock::list < stock::text > kinds;

		for ( int32_t i = 0; i < WAYLAND_TEXT_KINDS; i++ )
			if ( ( order.first & ( 1 << i ) ) != 0 )
				kinds.push ( stock::text ( wayland_text_kinds [ i ] ) );

		wayland_null_primary_select ( server, -1, 0, kinds, order.words, true );

	} else if ( order.kind == WAYLAND_NULL_PRIMARY_PASTE ) {

		wayland_null_primary_receive ( server, order.words, order.first );

	}

}

void os::wayland_null_primary_gone ( wayland_null_server& server, int32_t socket ) {

	if ( !server.primary.ours && server.primary.socket == socket )
		wayland_null_primary_select ( server, -1, 0, stock::list < stock::text > ( ), stock::text ( ), false );

}

#endif