#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/linux/window/window.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

void os::wayland_scale_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.viewporter = wayland_bind ( link, "wp_viewporter", 1, wayland_kind::VIEWPORTER, version );
	link.fractions = wayland_bind ( link, "wp_fractional_scale_manager_v1", 1, wayland_kind::FRACTIONS, version );

	for ( const wayland_global& one : link.globals )
		if ( one.interface == "wl_output" )
			wayland_output_bind ( link, one );

}

void os::wayland_output_bind ( wayland_link& link, const wayland_global& global ) {

	wayland_output made;
	int32_t at = wayland_begin ( link, link.registry, 0 );

	made.id = wayland_new ( link, wayland_kind::OUTPUT );
	made.name = global.name;
	wayland_put ( link.out, global.name );
	wayland_put_text ( link.out, "wl_output", 9 );
	wayland_put ( link.out, stock::min ( global.version, WAYLAND_OUTPUT_MOST ) );
	wayland_put ( link.out, made.id );
	wayland_end ( link.out, at );
	link.outputs.push ( made );

}

void os::wayland_output_gone ( wayland_link& link, uint32_t name ) {

	for ( int32_t i = link.outputs.count ( ) - 1; i >= 0; i-- ) {

		if ( link.outputs [ i ].name != name )
			continue;

		uint32_t id = link.outputs [ i ].id;

		link.outputs.remove ( i );

		for ( wayland_view* view : link.views ) {

			int32_t found = view->outputs.find ( id );

			if ( found >= 0 )
				view->outputs.remove ( found );

		}

	}

	wayland_scale_all ( link );

}

os::wayland_output* os::wayland_output_of ( wayland_link& link, uint32_t id ) {

	for ( wayland_output& one : link.outputs )
		if ( one.id == id )
			return &one;

	return nullptr;

}

void os::wayland_output_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_output* output = wayland_output_of ( link, object );
	int32_t at = 0;

	if ( !output )
		return;

	if ( opcode == 1 ) {

		uint32_t flags = wayland_get ( body, size, at );
		int32_t width = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		int32_t height = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		int32_t refresh = static_cast < int32_t > ( wayland_get ( body, size, at ) );

		if ( ( flags & 1u ) != 0 ) {

			output->width = width;
			output->height = height;
			output->refresh = refresh;

		}

	} else if ( opcode == 3 ) {

		output->scale = stock::max ( 1, static_cast < int32_t > ( wayland_get ( body, size, at ) ) );

	} else if ( opcode == 2 ) {

		wayland_scale_all ( link );

	}

}

void os::wayland_surface_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_view* view = wayland_view_of ( link, object );
	int32_t at = 0;

	if ( !view )
		return;

	if ( opcode == 0 || opcode == 1 ) {

		uint32_t output = wayland_get ( body, size, at );
		int32_t found = view->outputs.find ( output );

		if ( opcode == 0 && found < 0 )
			view->outputs.push ( output );
		else if ( opcode == 1 && found >= 0 )
			view->outputs.remove ( found );

	} else if ( opcode == 2 ) {

		view->buffer_hint = stock::max ( 1, static_cast < int32_t > ( wayland_get ( body, size, at ) ) );

	} else {

		return;

	}

	wayland_scale_apply ( link, *view );

}

void os::wayland_fraction_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode != 0 )
		return;

	int32_t preferred = static_cast < int32_t > ( wayland_get ( body, size, at ) );

	for ( wayland_view* view : link.views ) {

		if ( view->fraction != object || preferred <= 0 )
			continue;

		view->preferred = preferred;
		wayland_scale_apply ( link, *view );

	}

}

void os::wayland_scale_view ( wayland_link& link, wayland_view& view ) {

	int32_t at = 0;

	if ( link.viewporter != 0 && view.viewport == 0 ) {

		view.viewport = wayland_new ( link, wayland_kind::VIEWPORT );
		at = wayland_begin ( link, link.viewporter, 1 );
		wayland_put ( link.out, view.viewport );
		wayland_put ( link.out, view.surface );
		wayland_end ( link.out, at );

	}

	if ( link.fractions != 0 && view.fraction == 0 ) {

		view.fraction = wayland_new ( link, wayland_kind::FRACTION );
		at = wayland_begin ( link, link.fractions, 1 );
		wayland_put ( link.out, view.fraction );
		wayland_put ( link.out, view.surface );
		wayland_end ( link.out, at );

	}

}

void os::wayland_scale_drop ( wayland_link& link, wayland_view& view ) {

	int32_t at = 0;

	if ( view.viewport != 0 ) {

		at = wayland_begin ( link, view.viewport, 0 );
		wayland_end ( link.out, at );
		view.viewport = 0;

	}

	if ( view.fraction != 0 ) {

		at = wayland_begin ( link, view.fraction, 0 );
		wayland_end ( link.out, at );
		view.fraction = 0;

	}

}

float os::wayland_scale_guess ( const wayland_link& link ) {

	int32_t most = 0;

	if ( link.scale_seen > 0.0f )
		return link.scale_seen;

	for ( const wayland_output& one : link.outputs )
		most = stock::max ( most, one.scale );

	return most > 0 ? static_cast < float > ( most ) : 1.0f;

}

float os::wayland_scale_of ( const wayland_link& link, const wayland_view& view ) {

	int32_t most = 0;

	if ( view.preferred > 0 && view.viewport != 0 )
		return static_cast < float > ( view.preferred ) / static_cast < float > ( WAYLAND_FRACTION_ONE );

	if ( view.preferred > 0 )
		return static_cast < float > ( ( view.preferred + WAYLAND_FRACTION_ONE - 1 ) / WAYLAND_FRACTION_ONE );

	if ( view.buffer_hint > 0 )
		return static_cast < float > ( view.buffer_hint );

	for ( uint32_t id : view.outputs )
		for ( const wayland_output& one : link.outputs )
			if ( one.id == id )
				most = stock::max ( most, one.scale );

	return most > 0 ? static_cast < float > ( most ) : wayland_scale_guess ( link );

}

void os::wayland_scale_apply ( wayland_link& link, wayland_view& view ) {

	window* on = view.owner;

	if ( !on )
		return;

	float scale = wayland_scale_of ( link, view );
	uint32_t dpi = wayland_dpi ( scale );

	link.scale_seen = scale;

	if ( dpi == on->dpi )
		return;

	int32_t width = wayland_physical ( view.logical_width, scale );
	int32_t height = wayland_physical ( view.logical_height, scale );

	window_note_dpi ( on, dpi );
	window_note_size ( on, on->maximized ? WINDOW_SIZE_MAXIMIZED : WINDOW_SIZE_RESTORED, width, height );

}

void os::wayland_scale_all ( wayland_link& link ) {

	for ( wayland_view* view : link.views )
		wayland_scale_apply ( link, *view );

}

uint32_t os::wayland_dpi ( float scale ) {

	return static_cast < uint32_t > ( stock::max ( scale, 0.25f ) * WAYLAND_DPI_ONE + 0.5f );

}

int32_t os::wayland_physical ( int32_t logical, float scale ) {

	return stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( logical ) * scale + 0.5f ) );

}

int32_t os::wayland_logical ( int32_t physical, float scale ) {

	return stock::max ( 1, static_cast < int32_t > ( static_cast < float > ( physical ) / stock::max ( scale, 0.25f ) + 0.5f ) );

}

int32_t os::wayland_point ( uint32_t fixed, float scale ) {

	return static_cast < int32_t > ( static_cast < float > ( static_cast < int32_t > ( fixed ) ) * scale / 256.0f );

}

void os::wayland_scale_frame ( wayland_link& link, wayland_view& view, int32_t width, int32_t height ) {

	int32_t at = 0;

	if ( view.viewport != 0 ) {

		if ( view.logical_width <= 0 || view.logical_height <= 0 || ( view.logical_width == view.destination_width && view.logical_height == view.destination_height ) )
			return;

		view.destination_width = view.logical_width;
		view.destination_height = view.logical_height;
		at = wayland_begin ( link, view.viewport, 2 );
		wayland_put ( link.out, static_cast < uint32_t > ( view.destination_width ) );
		wayland_put ( link.out, static_cast < uint32_t > ( view.destination_height ) );
		wayland_end ( link.out, at );

		return;

	}

	if ( link.compositor_version < 3 || !view.owner )
		return;

	int32_t factor = stock::max ( 1, static_cast < int32_t > ( view.owner->scale + 0.5f ) );

	if ( width % factor != 0 || height % factor != 0 || width / factor != view.logical_width || height / factor != view.logical_height )
		factor = 1;

	if ( factor == view.buffer_scale )
		return;

	view.buffer_scale = factor;
	at = wayland_begin ( link, view.surface, 8 );
	wayland_put ( link.out, static_cast < uint32_t > ( factor ) );
	wayland_end ( link.out, at );

}

void os::wayland_window_size ( wayland_link& link, window* on, uint32_t kind, int32_t width, int32_t height ) {

	wayland_view* view = static_cast < wayland_view* > ( on->presenter );

	width = stock::max ( width, 1 );
	height = stock::max ( height, 1 );

	if ( view ) {

		view->logical_width = wayland_logical ( width, on->scale );
		view->logical_height = wayland_logical ( height, on->scale );

	}

	window_note_size ( on, kind, width, height );

}

void os::wayland_monitor ( const wayland_link& link, monitor& out ) {

	const wayland_output* first = link.outputs.empty ( ) ? nullptr : &link.outputs [ 0 ];

	out = monitor ( );
	out.id = LINUX_MONITOR_ID;
	out.width = first && first->width > 0 ? first->width : MONITORS_GUESS_WIDTH;
	out.height = first && first->height > 0 ? first->height : MONITORS_GUESS_HEIGHT;
	out.work_width = out.width;
	out.work_height = out.height;
	out.scale = static_cast < float > ( wayland_dpi ( wayland_scale_guess ( link ) ) ) / WAYLAND_DPI_ONE;
	out.refresh = first ? static_cast < float > ( first->refresh ) / 1000.0f : 0.0f;
	out.primary = true;
	stock::bytes_copy ( out.name, "Wayland output", 15 );

}

#endif