#include "os/linux/wayland_null_outputs/wayland_null_outputs.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

void os::wayland_null_outputs_start ( wayland_null_server& server ) {

	wayland_null_output made;

	made.name = WAYLAND_NULL_OUTPUT_GLOBAL;
	made.width = WAYLAND_NULL_WIDTH;
	made.height = WAYLAND_NULL_HEIGHT;
	made.fraction = server.fraction;
	made.whole = server.output_scale;
	made.label = stock::text ( WAYLAND_NULL_OUTPUT_LABEL );
	server.outputs.clear ( );
	server.outputs.push ( stock::move ( made ) );

}

os::wayland_null_output* os::wayland_null_output_of ( wayland_null_server& server, uint32_t name ) {

	for ( wayland_null_output& one : server.outputs )
		if ( one.name == name )
			return &one;

	return nullptr;

}

os::wayland_null_bound* os::wayland_null_bound_of ( wayland_null_client& client, uint32_t name ) {

	for ( wayland_null_bound& one : client.outputs )
		if ( one.name == name )
			return &one;

	return nullptr;

}

void os::wayland_null_announce ( wayland_null_client& client, const wayland_null_output& output ) {

	if ( client.registry == 0 )
		return;

	int32_t started = wayland_null_begin ( client, client.registry, 0 );

	wayland_put ( client.out, output.name );
	wayland_put_text ( client.out, "wl_output", 9 );
	wayland_put ( client.out, WAYLAND_NULL_OUTPUT_VERSION );
	wayland_end ( client.out, started );

}

void os::wayland_null_output_bind ( wayland_null_server& server, wayland_null_client& client, uint32_t name, uint32_t version, uint32_t id ) {

	wayland_null_output* output = wayland_null_output_of ( server, name );
	wayland_null_bound made;

	if ( !output )
		return;

	made.id = id;
	made.name = name;
	made.version = version;
	wayland_null_object ( client, id, wayland_kind::OUTPUT );
	client.outputs.push ( made );
	wayland_null_output_send ( client, *output, made, true );

}

void os::wayland_null_output_send ( wayland_null_client& client, const wayland_null_output& output, const wayland_null_bound& bound, bool all ) {

	int32_t started = 0;

	if ( all ) {

		started = wayland_null_begin ( client, bound.id, 0 );
		wayland_put ( client.out, static_cast < uint32_t > ( output.x ) );
		wayland_put ( client.out, static_cast < uint32_t > ( output.y ) );
		wayland_put ( client.out, WAYLAND_NULL_MILLIMETERS_WIDE );
		wayland_put ( client.out, WAYLAND_NULL_MILLIMETERS_HIGH );
		wayland_put ( client.out, 0 );
		wayland_put_text ( client.out, "Lathe", 5 );
		wayland_put_text ( client.out, "Null", 4 );
		wayland_put ( client.out, 0 );
		wayland_end ( client.out, started );
		started = wayland_null_begin ( client, bound.id, 1 );
		wayland_put ( client.out, 3 );
		wayland_put ( client.out, static_cast < uint32_t > ( output.width ) );
		wayland_put ( client.out, static_cast < uint32_t > ( output.height ) );
		wayland_put ( client.out, WAYLAND_NULL_REFRESH );
		wayland_end ( client.out, started );

	}

	if ( bound.version >= 2 ) {

		started = wayland_null_begin ( client, bound.id, 3 );
		wayland_put ( client.out, static_cast < uint32_t > ( output.whole ) );
		wayland_end ( client.out, started );

	}

	if ( all && bound.version >= 4 ) {

		started = wayland_null_begin ( client, bound.id, 4 );
		wayland_put_text ( client.out, output.label.get ( ), output.label.size ( ) );
		wayland_end ( client.out, started );

	}

	if ( bound.xdg != 0 ) {

		int32_t fraction = stock::max ( output.fraction, 1 );

		started = wayland_null_begin ( client, bound.xdg, 0 );
		wayland_put ( client.out, static_cast < uint32_t > ( output.x ) );
		wayland_put ( client.out, static_cast < uint32_t > ( output.y ) );
		wayland_end ( client.out, started );
		started = wayland_null_begin ( client, bound.xdg, 1 );
		wayland_put ( client.out, static_cast < uint32_t > ( output.width * 120 / fraction ) );
		wayland_put ( client.out, static_cast < uint32_t > ( output.height * 120 / fraction ) );
		wayland_end ( client.out, started );

		if ( all ) {

			started = wayland_null_begin ( client, bound.xdg, 3 );
			wayland_put_text ( client.out, output.label.get ( ), output.label.size ( ) );
			wayland_end ( client.out, started );

		}

	}

	if ( bound.version >= 2 ) {

		started = wayland_null_begin ( client, bound.id, 2 );
		wayland_end ( client.out, started );

	}

}

void os::wayland_null_output_request ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::OUTPUT && opcode == 0 ) {

		for ( int32_t i = client.outputs.count ( ) - 1; i >= 0; i-- )
			if ( client.outputs [ i ].id == object )
				client.outputs.remove ( i );

		return;

	}

	if ( kind == wayland_kind::XDG_OUTPUTS && opcode == 1 ) {

		uint32_t made = wayland_get ( body, size, at );
		uint32_t output = wayland_get ( body, size, at );

		wayland_null_object ( client, made, wayland_kind::XDG_OUTPUT );

		for ( wayland_null_bound& one : client.outputs ) {

			wayland_null_output* known = one.id == output ? wayland_null_output_of ( server, one.name ) : nullptr;

			if ( !known )
				continue;

			one.xdg = made;
			wayland_null_output_send ( client, *known, one, true );

		}

		return;

	}

	if ( kind == wayland_kind::XDG_OUTPUT && opcode == 0 )
		for ( wayland_null_bound& one : client.outputs )
			if ( one.xdg == object )
				one.xdg = 0;

}

void os::wayland_null_output_order ( wayland_null_server& server, const wayland_null_order& order ) {

	if ( order.kind == WAYLAND_NULL_OUTPUT ) {

		wayland_null_output made;

		made.name = server.next_output++;
		made.x = order.first;
		made.y = order.second;
		made.width = order.third;
		made.height = order.fourth;
		made.fraction = stock::max ( order.fifth, 1 );
		made.whole = ( made.fraction + 119 ) / 120;
		made.label = order.words;

		for ( wayland_null_client& one : server.clients )
			wayland_null_announce ( one, made );

		server.outputs.push ( stock::move ( made ) );

		return;

	}

	if ( order.kind == WAYLAND_NULL_OUTPUT_GONE ) {

		if ( order.first <= 0 || order.first >= server.outputs.count ( ) )
			return;

		uint32_t name = server.outputs [ order.first ].name;

		for ( wayland_null_client& one : server.clients ) {

			wayland_null_bound* bound = wayland_null_bound_of ( one, name );

			for ( wayland_null_surface& surface : one.surfaces ) {

				if ( !bound || surface.on_output != bound->id )
					continue;

				int32_t started = wayland_null_begin ( one, surface.id, 1 );

				wayland_put ( one.out, bound->id );
				wayland_end ( one.out, started );
				surface.on_output = 0;

			}

			if ( one.registry != 0 ) {

				int32_t started = wayland_null_begin ( one, one.registry, 1 );

				wayland_put ( one.out, name );
				wayland_end ( one.out, started );

			}

		}

		server.outputs.remove ( order.first );

		return;

	}

	if ( order.kind != WAYLAND_NULL_ENTER || order.first < 0 || order.first >= server.outputs.count ( ) )
		return;

	wayland_null_client* client = wayland_null_owner ( server, order.surface );
	wayland_null_surface* surface = client ? wayland_null_surface_of ( *client, order.surface, wayland_kind::SURFACE ) : nullptr;
	wayland_null_bound* bound = client ? wayland_null_bound_of ( *client, server.outputs [ order.first ].name ) : nullptr;

	if ( surface && bound )
		wayland_null_surface_enter ( *client, *surface, bound->id );

}

void os::wayland_null_output_scaled ( wayland_null_server& server, wayland_null_client& client ) {

	if ( server.outputs.empty ( ) )
		return;

	wayland_null_output& first = server.outputs [ 0 ];

	first.fraction = server.fraction;
	first.whole = server.output_scale;

	for ( const wayland_null_bound& one : client.outputs )
		if ( one.name == first.name )
			wayland_null_output_send ( client, first, one, false );

}

void os::wayland_null_surface_enter ( wayland_null_client& client, wayland_null_surface& surface, uint32_t bound ) {

	int32_t started = 0;

	if ( surface.on_output == bound )
		return;

	if ( surface.on_output != 0 ) {

		started = wayland_null_begin ( client, surface.id, 1 );
		wayland_put ( client.out, surface.on_output );
		wayland_end ( client.out, started );

	}

	started = wayland_null_begin ( client, surface.id, 0 );
	wayland_put ( client.out, bound );
	wayland_end ( client.out, started );
	surface.on_output = bound;
	surface.entered = true;

}

#endif