#include "os/linux/wayland_icon/wayland_icon.h"

#if defined ( __linux__ )

void os::wayland_icon_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.icons = wayland_bind ( link, "xdg_toplevel_icon_manager_v1", 1, wayland_kind::ICONS, version );

}

bool os::wayland_icon_set ( wayland_link& link, window* on, const uint32_t* big, int32_t big_size, const uint32_t* small, int32_t small_size ) {

	wayland_view* view = static_cast < wayland_view* > ( on->presenter );

	if ( !view || !big || big_size <= 0 || big_size > WAYLAND_ICON_MOST || link.icons == 0 )
		return false;

	view->icon_pixels.clear ( );
	view->icon_pixels.add ( big, big_size * big_size );
	view->icon_sizes [ 0 ] = big_size;
	view->icon_sizes [ 1 ] = 0;

	if ( small && small_size > 0 && small_size <= WAYLAND_ICON_MOST ) {

		view->icon_pixels.add ( small, small_size * small_size );
		view->icon_sizes [ 1 ] = small_size;

	}

	if ( view->toplevel == 0 )
		return true;

	wayland_icon_apply ( link, *view );

	if ( view->configured ) {

		int32_t at = wayland_begin ( link, view->surface, 6 );

		wayland_end ( link.out, at );

	}

	return wayland_flush ( link );

}

void os::wayland_icon_apply ( wayland_link& link, wayland_view& view ) {

	if ( link.icons == 0 || view.toplevel == 0 || view.icon_sizes [ 0 ] <= 0 )
		return;

	wayland_icon_drop ( link, view );

	uint32_t made = wayland_new ( link, wayland_kind::ICON );
	int32_t at = wayland_begin ( link, link.icons, 1 );
	int32_t from = 0;

	wayland_put ( link.out, made );
	wayland_end ( link.out, at );

	for ( int32_t i = 0; i < WAYLAND_ICON_SIZES; i++ ) {

		int32_t size = view.icon_sizes [ i ];

		if ( size <= 0 )
			continue;

		if ( from + size * size <= view.icon_pixels.count ( ) && wayland_icon_buffer ( link, view.icon_buffers [ i ], view.icon_pixels.data ( ) + from, size ) ) {

			at = wayland_begin ( link, made, 2 );
			wayland_put ( link.out, view.icon_buffers [ i ].id );
			wayland_put ( link.out, 1 );
			wayland_end ( link.out, at );

		}

		from += size * size;

	}

	at = wayland_begin ( link, link.icons, 2 );
	wayland_put ( link.out, view.toplevel );
	wayland_put ( link.out, made );
	wayland_end ( link.out, at );
	view.icon = made;

}

void os::wayland_icon_drop ( wayland_link& link, wayland_view& view ) {

	if ( view.icon != 0 ) {

		int32_t at = wayland_begin ( link, view.icon, 0 );

		wayland_end ( link.out, at );
		view.icon = 0;

	}

	for ( wayland_buffer& buffer : view.icon_buffers )
		wayland_buffer_drop ( link, buffer );

}

bool os::wayland_icon_buffer ( wayland_link& link, wayland_buffer& buffer, const uint32_t* pixels, int32_t size ) {

	if ( !wayland_buffer_make ( link, buffer, size, size, WAYLAND_FORMAT_ARGB ) )
		return false;

	uint32_t* into = reinterpret_cast < uint32_t* > ( buffer.bytes );

	for ( int32_t i = 0; i < size * size; i++ )
		into [ i ] = wayland_premultiply ( pixels [ i ] );

	return true;

}

uint32_t os::wayland_premultiply ( uint32_t pixel ) {

	uint32_t alpha = pixel >> 24;
	uint32_t red = ( ( ( pixel >> 16 ) & 0xFFu ) * alpha + 127u ) / 255u;
	uint32_t green = ( ( ( pixel >> 8 ) & 0xFFu ) * alpha + 127u ) / 255u;
	uint32_t blue = ( ( pixel & 0xFFu ) * alpha + 127u ) / 255u;

	return ( alpha << 24 ) | ( red << 16 ) | ( green << 8 ) | blue;

}

#endif