#include "os/linux/wayland_primary/wayland_primary.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/linux/window/window.h"

#if defined ( __linux__ )

void os::wayland_primary_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.primary_manager = wayland_bind ( link, WAYLAND_PRIMARY_NAME, 1, wayland_kind::PRIMARY_MANAGER, version );

	if ( link.primary_manager == 0 || link.seat == 0 || link.primary_device != 0 )
		return;

	link.primary_device = wayland_new ( link, wayland_kind::PRIMARY_DEVICE );

	int32_t at = wayland_begin ( link, link.primary_manager, 1 );

	wayland_put ( link.out, link.primary_device );
	wayland_put ( link.out, link.seat );
	wayland_end ( link.out, at );

}

void os::wayland_primary_device_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 0 ) {

		wayland_offer made;

		made.id = wayland_get ( body, size, at );
		made.primary = true;

		if ( made.id >= WAYLAND_SERVER_FIRST && !wayland_offer_of ( link, made.id ) )
			link.offers.push ( made );

		return;

	}

	if ( opcode != 1 )
		return;

	uint32_t offer = wayland_get ( body, size, at );
	uint32_t before = link.primary_selection;

	link.primary_selection = offer;

	if ( before != 0 && before != offer ) {

		wayland_primary_drop ( link, before );
		wayland_flush ( link );

	}

}

void os::wayland_primary_offer_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;
	wayland_offer* offer = wayland_offer_of ( link, object );

	if ( !offer || opcode != 0 )
		return;

	int32_t kind = wayland_text_kind ( wayland_get_text ( body, size, at ) );

	if ( kind >= 0 )
		offer->kinds |= 1u << kind;

}

void os::wayland_primary_source_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 0 ) {

		wayland_source_send ( link, linux_primary_now, object == link.primary_source, wayland_text_kind ( wayland_get_text ( body, size, at ) ) );

		return;

	}

	if ( opcode != 1 || object != link.primary_source )
		return;

	at = wayland_begin ( link, object, 1 );
	wayland_end ( link.out, at );
	link.primary_source = 0;
	wayland_flush ( link );

}

void os::wayland_primary_drop ( wayland_link& link, uint32_t id ) {

	for ( int32_t i = 0; i < link.offers.count ( ); i++ ) {

		if ( link.offers [ i ].id != id || !link.offers [ i ].primary )
			continue;

		int32_t at = wayland_begin ( link, id, 1 );

		wayland_end ( link.out, at );
		link.offers.remove ( i );

		break;

	}

	if ( link.primary_selection == id )
		link.primary_selection = 0;

}

bool os::wayland_primary_held ( const wayland_link& link ) {

	return link.primary_device == 0 || link.primary_source != 0;

}

bool os::wayland_primary_read ( wayland_link& link, stock::text& out ) {

	wayland_offer* offer = wayland_offer_of ( link, link.primary_selection );

	out = stock::text ( );

	return offer && wayland_offer_take ( link, *offer, 0, out );

}

bool os::wayland_primary_write ( wayland_link& link ) {

	if ( link.primary_manager == 0 || link.primary_device == 0 || link.broken )
		return false;

	uint32_t made = wayland_new ( link, wayland_kind::PRIMARY_SOURCE );
	int32_t at = wayland_begin ( link, link.primary_manager, 0 );

	wayland_put ( link.out, made );
	wayland_end ( link.out, at );

	for ( const char* kind : wayland_text_kinds ) {

		at = wayland_begin ( link, made, 0 );
		wayland_put_text ( link.out, kind, stock::length ( kind ) );
		wayland_end ( link.out, at );

	}

	at = wayland_begin ( link, link.primary_device, 0 );
	wayland_put ( link.out, made );
	wayland_put ( link.out, link.input_serial );
	wayland_end ( link.out, at );

	if ( link.primary_source != 0 ) {

		at = wayland_begin ( link, link.primary_source, 1 );
		wayland_end ( link.out, at );

	}

	link.primary_source = made;

	return wayland_flush ( link );

}

#endif