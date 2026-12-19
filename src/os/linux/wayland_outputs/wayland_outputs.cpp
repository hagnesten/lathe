#include "os/linux/wayland_outputs/wayland_outputs.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/window/window_events/window_events.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

#if defined ( __linux__ )

void os::wayland_outputs_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.xdg_outputs = wayland_bind ( link, "zxdg_output_manager_v1", WAYLAND_XDG_OUTPUTS_MOST, wayland_kind::XDG_OUTPUTS, version );

	for ( const wayland_global& one : link.globals )
		if ( one.interface == "wl_output" )
			wayland_output_bind ( link, one );

}

void os::wayland_output_bind ( wayland_link& link, const wayland_global& global ) {

	wayland_output made;
	int32_t at = wayland_begin ( link, link.registry, 0 );

	made.id = wayland_new ( link, wayland_kind::OUTPUT );
	made.name = global.name;
	made.version = stock::min ( global.version, WAYLAND_OUTPUT_MOST );
	wayland_put ( link.out, global.name );
	wayland_put_text ( link.out, "wl_output", 9 );
	wayland_put ( link.out, made.version );
	wayland_put ( link.out, made.id );
	wayland_end ( link.out, at );
	wayland_output_xdg ( link, made );
	link.outputs.push ( made );

}

void os::wayland_output_xdg ( wayland_link& link, wayland_output& output ) {

	if ( link.xdg_outputs == 0 || output.xdg != 0 )
		return;

	output.xdg = wayland_new ( link, wayland_kind::XDG_OUTPUT );

	int32_t at = wayland_begin ( link, link.xdg_outputs, 1 );

	wayland_put ( link.out, output.xdg );
	wayland_put ( link.out, output.id );
	wayland_end ( link.out, at );

}

void os::wayland_output_gone ( wayland_link& link, uint32_t name ) {

	bool found = false;

	for ( int32_t i = link.outputs.count ( ) - 1; i >= 0; i-- ) {

		if ( link.outputs [ i ].name != name )
			continue;

		wayland_output gone = link.outputs [ i ];
		int32_t at = 0;

		link.outputs.remove ( i );
		found = true;

		if ( gone.xdg != 0 ) {

			at = wayland_begin ( link, gone.xdg, 0 );
			wayland_end ( link.out, at );

		}

		if ( gone.version >= 3 ) {

			at = wayland_begin ( link, gone.id, 0 );
			wayland_end ( link.out, at );

		}

		for ( wayland_view* view : link.views ) {

			int32_t entered = view->outputs.find ( gone.id );

			if ( entered >= 0 )
				view->outputs.remove ( entered );

		}

	}

	if ( !found )
		return;

	wayland_output_done ( link );
	wayland_flush ( link );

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

	if ( opcode == 0 ) {

		output->x = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		output->y = static_cast < int32_t > ( wayland_get ( body, size, at ) );

		for ( int32_t i = 0; i < 3; i++ )
			wayland_get ( body, size, at );

		wayland_get_text ( body, size, at );
		wayland_get_text ( body, size, at );
		output->transform = static_cast < int32_t > ( wayland_get ( body, size, at ) & 7u );

	} else if ( opcode == 1 ) {

		uint32_t flags = wayland_get ( body, size, at );
		int32_t width = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		int32_t height = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		int32_t refresh = static_cast < int32_t > ( wayland_get ( body, size, at ) );

		if ( ( flags & 1u ) != 0 ) {

			output->width = width;
			output->height = height;
			output->refresh = refresh;

		}

	} else if ( opcode == 2 ) {

		output->done = true;
		wayland_output_done ( link );

	} else if ( opcode == 3 ) {

		output->scale = stock::max ( 1, static_cast < int32_t > ( wayland_get ( body, size, at ) ) );

	} else if ( opcode == 4 ) {

		stock::text name = wayland_get_text ( body, size, at );

		stock::bytes_zero ( output->label, sizeof ( output->label ) );
		stock::bytes_copy ( output->label, name.get ( ), stock::min ( name.size ( ), 31 ) );

	}

}

void os::wayland_xdg_output_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_output* output = nullptr;
	int32_t at = 0;

	for ( wayland_output& one : link.outputs )
		if ( one.xdg == object )
			output = &one;

	if ( !output )
		return;

	if ( opcode == 0 ) {

		output->logical_x = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		output->logical_y = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		output->placed = true;

	} else if ( opcode == 1 ) {

		output->logical_width = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		output->logical_height = static_cast < int32_t > ( wayland_get ( body, size, at ) );

	} else if ( opcode == 2 ) {

		wayland_output_done ( link );

	} else if ( opcode == 3 && output->label [ 0 ] == 0 ) {

		stock::text name = wayland_get_text ( body, size, at );

		stock::bytes_copy ( output->label, name.get ( ), stock::min ( name.size ( ), 31 ) );

	}

}

void os::wayland_output_done ( wayland_link& link ) {

	wayland_scale_all ( link );

	if ( link.outputs_ready )
		link.monitors_changed = true;

	for ( wayland_view* view : link.views )
		wayland_view_monitor ( link, *view );

}

bool os::wayland_output_monitor ( const wayland_link& link, const wayland_output& output, monitor& out ) {

	out = monitor ( );

	if ( output.width <= 0 || output.height <= 0 )
		return false;

	bool turned = ( output.transform & 1 ) != 0;
	int32_t width = turned ? output.height : output.width;
	int32_t height = turned ? output.width : output.height;

	out.id = WAYLAND_MONITOR_ID | output.name;
	out.x = output.placed ? output.logical_x : output.x;
	out.y = output.placed ? output.logical_y : output.y;
	out.width = width;
	out.height = height;
	out.work_x = out.x;
	out.work_y = out.y;
	out.work_width = width;
	out.work_height = height;
	out.refresh = static_cast < float > ( output.refresh ) / 1000.0f;

	if ( output.logical_width > 0 )
		out.scale = stock::round ( static_cast < float > ( width ) * WAYLAND_SCALE_STEPS / static_cast < float > ( output.logical_width ) ) / WAYLAND_SCALE_STEPS;
	else if ( link.outputs.count ( ) == 1 && link.scale_seen > 0.0f )
		out.scale = link.scale_seen;
	else
		out.scale = static_cast < float > ( stock::max ( 1, output.scale ) );

	if ( output.label [ 0 ] != 0 )
		monitor_name ( out, output.label, stock::length ( output.label ) );
	else
		monitor_name ( out, "Wayland output", 14 );

	return true;

}

void os::wayland_monitors ( const wayland_link& link, stock::list < monitor >& out ) {

	out.clear ( );

	for ( const wayland_output& one : link.outputs ) {

		monitor made;

		if ( wayland_output_monitor ( link, one, made ) )
			out.push ( made );

	}

	if ( out.empty ( ) ) {

		monitor guess;

		guess.id = WAYLAND_MONITOR_ID;
		guess.width = MONITORS_GUESS_WIDTH;
		guess.height = MONITORS_GUESS_HEIGHT;
		guess.work_width = guess.width;
		guess.work_height = guess.height;
		guess.scale = static_cast < float > ( wayland_dpi ( wayland_scale_guess ( link ) ) ) / WAYLAND_DPI_ONE;
		monitor_name ( guess, "Wayland output", 14 );
		out.push ( guess );

	}

	int32_t first = 0;

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		if ( out [ i ].x <= 0 && out [ i ].y <= 0 && out [ i ].x + out [ i ].width > 0 && out [ i ].y + out [ i ].height > 0 ) {

			first = i;

			break;

		}

	}

	out [ first ].primary = true;
	monitors_order ( out );

}

uint64_t os::wayland_primary_id ( const wayland_link& link ) {

	stock::list < monitor > all;

	wayland_monitors ( link, all );

	return all.empty ( ) ? 0 : all [ 0 ].id;

}

void os::wayland_view_monitor ( wayland_link& link, wayland_view& view ) {

	window* on = view.owner;
	uint64_t id = 0;

	if ( !on )
		return;

	for ( uint32_t entered : view.outputs ) {

		wayland_output* output = wayland_output_of ( link, entered );

		if ( output && output->width > 0 ) {

			id = WAYLAND_MONITOR_ID | output->name;

			break;

		}

	}

	if ( id == 0 )
		id = wayland_primary_id ( link );

	if ( id == 0 || id == on->monitor_id )
		return;

	on->monitor_id = id;

	if ( !on->ready )
		return;

	event made = event_make ( on, event_kind::MONITOR_CHANGED );

	made.code = on->dpi;
	made.scale = on->scale;
	event_push ( made );

}

#endif