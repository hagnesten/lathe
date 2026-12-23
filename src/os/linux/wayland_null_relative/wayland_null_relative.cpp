#include "os/linux/wayland_null_relative/wayland_null_relative.h"
#include "os/linux/wayland_null_contacts/wayland_null_contacts.h"

#if defined ( __linux__ )

void os::wayland_null_relative_request ( wayland_null_client& client, wayland_kind kind, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::RELATIVES && opcode == 1 ) {

		client.relative = wayland_get ( body, size, at );
		wayland_null_object ( client, client.relative, wayland_kind::RELATIVE );

	} else if ( kind == wayland_kind::CONSTRAINTS && opcode == 1 ) {

		uint32_t made = wayland_get ( body, size, at );

		client.locked = wayland_get ( body, size, at );
		wayland_null_object ( client, made, wayland_kind::LOCKED );
		wayland_null_tell ( client, made, 0, nullptr, 0 );

	} else if ( kind == wayland_kind::RELATIVE && opcode == 0 ) {

		client.relative = 0;

	} else if ( kind == wayland_kind::LOCKED && opcode == 0 ) {

		client.locked = 0;

	}

}

void os::wayland_null_relative_order ( wayland_null_client& client, const wayland_null_order& order, uint32_t time ) {

	uint64_t microseconds = static_cast < uint64_t > ( time ) * 1000;
	uint32_t x = static_cast < uint32_t > ( order.first );
	uint32_t y = static_cast < uint32_t > ( order.second );
	const uint32_t words [ ] = { static_cast < uint32_t > ( microseconds >> 32 ), static_cast < uint32_t > ( microseconds ), x * 2, y * 2, x, y };

	if ( client.relative != 0 )
		wayland_null_tell ( client, client.relative, 0, words, 6 );

}

#endif