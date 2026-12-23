#include "os/linux/wayland_null_contacts/wayland_null_contacts.h"
#include "os/linux/wayland_contacts/wayland_contacts.h"

#if defined ( __linux__ )

void os::wayland_null_contacts_request ( wayland_null_client& client, wayland_kind kind, uint32_t id ) {

	if ( kind == wayland_kind::SEAT ) {

		wayland_null_object ( client, id, wayland_kind::TOUCH );
		client.touch = id;

		return;

	}

	const uint32_t pen = 0x140u;
	const uint32_t ability = WAYLAND_TOOL_PRESSURE;

	wayland_null_object ( client, id, wayland_kind::TABLET_SEAT );
	client.tool = WAYLAND_NULL_TOOL;
	wayland_null_tell ( client, id, 1, &client.tool, 1 );
	wayland_null_tell ( client, client.tool, 0, &pen, 1 );
	wayland_null_tell ( client, client.tool, 3, &ability, 1 );
	wayland_null_tell ( client, client.tool, 4, nullptr, 0 );

}

void os::wayland_null_contacts_order ( wayland_null_client& client, const wayland_null_order& order, uint32_t time ) {

	if ( order.kind == WAYLAND_NULL_FINGER && client.touch != 0 )
		wayland_null_finger ( client, order, time );

	if ( order.kind == WAYLAND_NULL_STYLUS && client.tool != 0 )
		wayland_null_stylus ( client, order, time );

}

void os::wayland_null_finger ( wayland_null_client& client, const wayland_null_order& order, uint32_t time ) {

	event_kind step = static_cast < event_kind > ( order.first );
	uint32_t id = static_cast < uint32_t > ( order.second );
	uint32_t x = static_cast < uint32_t > ( order.third );
	uint32_t y = static_cast < uint32_t > ( order.fourth );

	if ( step == event_kind::CONTACT_DOWN ) {

		const uint32_t words [ ] = { client.serial++, time, order.surface, id, x, y };

		wayland_null_tell ( client, client.touch, 0, words, 6 );

	} else if ( step == event_kind::CONTACT_UP ) {

		const uint32_t words [ ] = { client.serial++, time, id };

		wayland_null_tell ( client, client.touch, 1, words, 3 );

	} else if ( step == event_kind::CONTACT_MOVED ) {

		const uint32_t words [ ] = { time, id, x, y };

		wayland_null_tell ( client, client.touch, 2, words, 4 );

	} else {

		wayland_null_tell ( client, client.touch, 4, nullptr, 0 );

		return;

	}

	wayland_null_tell ( client, client.touch, 3, nullptr, 0 );

}

void os::wayland_null_stylus ( wayland_null_client& client, const wayland_null_order& order, uint32_t time ) {

	event_kind step = static_cast < event_kind > ( order.first );
	const uint32_t near [ ] = { client.serial++, 0u, order.surface };
	const uint32_t place [ ] = { static_cast < uint32_t > ( order.third ), static_cast < uint32_t > ( order.fourth ) };
	const uint32_t pressure = static_cast < uint32_t > ( order.second );
	const uint32_t tilt [ ] = { static_cast < uint32_t > ( order.fifth ), static_cast < uint32_t > ( -order.fifth ) };

	if ( step == event_kind::CONTACT_DOWN )
		wayland_null_tell ( client, client.tool, 6, near, 3 );

	wayland_null_tell ( client, client.tool, 10, place, 2 );
	wayland_null_tell ( client, client.tool, 11, &pressure, 1 );
	wayland_null_tell ( client, client.tool, 13, tilt, 2 );

	if ( step == event_kind::CONTACT_DOWN )
		wayland_null_tell ( client, client.tool, 8, near, 1 );

	if ( step == event_kind::CONTACT_UP ) {

		wayland_null_tell ( client, client.tool, 9, nullptr, 0 );
		wayland_null_tell ( client, client.tool, 7, nullptr, 0 );

	}

	wayland_null_tell ( client, client.tool, 18, &time, 1 );

}

void os::wayland_null_tell ( wayland_null_client& client, uint32_t object, uint32_t opcode, const uint32_t* words, int32_t count ) {

	int32_t started = wayland_null_begin ( client, object, opcode );

	for ( int32_t i = 0; i < count; i++ )
		wayland_put ( client.out, words [ i ] );

	wayland_end ( client.out, started );

}

#endif