#include "net/replication/remote/remote.h"
#include "net/replication/messages/messages.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void net::remote_add ( world::schedule& plan, remote_box* box ) {

	const world::phase phases [ 5 ] = { world::phase::INPUT, world::phase::BEFORE_TICK, world::phase::TICK, world::phase::AFTER_TICK, world::phase::DRAW };

	for ( int32_t p = 0; p < 5; p++ ) {

		stock::writer name;

		name.add ( REMOTE_SYSTEM ).letter ( '_' ).add ( world::phase_name ( phases [ p ] ) );

		if ( world::schedule_find ( plan, name.get ( ) ) >= 0 )
			continue;

		world::system_record made;

		made.name = name.take ( );
		made.when = phases [ p ];
		made.run = remote_capture;
		made.given = box;
		made.module = -1;
		made.always = true;
		world::schedule_add ( plan, made );

	}

	plan.built = false;

}

void net::remote_capture ( world::system_context& context ) {

	remote_box* box = context.record ? static_cast < remote_box* > ( context.record->given ) : nullptr;

	if ( !box || !box->catalog || box->muted || box->flow == TYPES_FLOW_NONE )
		return;

	world::world& in = *context.in;

	for ( int32_t e = 0; e < box->catalog->events.count ( ); e++ ) {

		const net_event& kind = box->catalog->events [ e ];

		if ( kind.guess >= 0 && box->flow == TYPES_FLOW_TO_SERVER && context.record->when != world::phase::DRAW )
			guessing_note ( box->guesses, in, *box->catalog, e );

		if ( kind.flow != box->flow )
			continue;

		int32_t count = 0;
		const uint8_t* events = world::events_read ( in, kind.type, count );
		const world::type_record* record = world::types_at ( in.types, kind.type );

		for ( int32_t i = 0; i < count && record && box->out.count ( ) < REMOTE_EVENTS_MOST; i++ ) {

			remote_out made;

			if ( kind.type == in.types.carved_3d && box->ids && ids_net ( *box->ids, world::cells_link ( in, reinterpret_cast < const lathe::carved_3d* > ( events ) [ i ].from ) ) == 0 )
				continue;

			made.event = e;
			made.unreliable = kind.unreliable;
			made.tick = kind.guess >= 0 ? box->tick : -1;
			made.bytes.add ( events + static_cast < int64_t > ( i ) * kind.size, kind.size );

			if ( kind.target >= 0 )
				stock::bytes_copy ( &made.target, made.bytes.data ( ) + kind.target, 4 );

			if ( box->ids )
				remote_links ( in, *record, made.bytes.data ( ), 0, *box->ids, true );

			box->out.push ( stock::move ( made ) );
			box->sent++;

		}

	}

}

void net::remote_write ( const remote_out& one, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_EVENT );
	out.varint ( static_cast < uint64_t > ( one.event ) );

	if ( one.tick >= 0 )
		out.varint ( static_cast < uint64_t > ( one.tick ) );

	out.varint ( static_cast < uint64_t > ( one.bytes.count ( ) ) );
	out.raw ( one.bytes.data ( ), one.bytes.count ( ) );

}

bool net::remote_read ( stock::pack_reader& in, world::world& into, remote_box& box, int32_t sender, const rights_held* holds ) {

	if ( in.u8 ( ) != MESSAGES_EVENT )
		return false;

	uint64_t index = in.varint ( );

	if ( in.failed || index >= static_cast < uint64_t > ( box.catalog->events.count ( ) ) )
		return false;

	const net_event& kind = box.catalog->events [ static_cast < int32_t > ( index ) ];
	uint64_t tick = kind.guess >= 0 ? in.varint ( ) : 0;
	uint64_t size = in.varint ( );
	const world::type_record* record = world::types_at ( into.types, kind.type );

	if ( in.failed || kind.flow == box.flow || size != static_cast < uint64_t > ( kind.size ) || !record )
		return false;

	if ( !kind.needs.empty ( ) && ( !holds || !rights_has ( *holds, kind.needs.get ( ) ) ) ) {

		box.refused++;

		return false;

	}

	stock::list < uint8_t > bytes;

	bytes.resize ( kind.size );

	if ( !in.raw ( bytes.data ( ), kind.size ) )
		return false;

	remote_links ( into, *record, bytes.data ( ), 0, *box.ids, false );

	if ( kind.sender >= 0 && sender >= 0 )
		stock::bytes_copy ( bytes.data ( ) + kind.sender, &sender, 4 );

	if ( kind.guess >= 0 ) {

		int32_t from_server = GUESSING_FROM_SERVER;

		if ( guessing_met ( box.guesses, into, *box.catalog, static_cast < int32_t > ( index ), static_cast < int64_t > ( tick ), bytes ) )
			return true;

		stock::bytes_copy ( bytes.data ( ) + kind.guess, &from_server, 4 );

	}

	return world::events_post ( into, kind.type, bytes.data ( ), kind.size );

}

void net::remote_links ( const world::world& in, const world::type_record& record, uint8_t* cell, int32_t base, const id_map& ids, bool outward ) {

	for ( const world::field_record& field : record.fields ) {

		const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( in.types, field.record ) : nullptr;
		int32_t width = nested ? nested->size : world::field_size ( field.kind );

		for ( int32_t i = 0; i < field.count; i++ ) {

			int32_t offset = base + field.offset + i * width;

			if ( nested ) {

				remote_links ( in, *nested, cell, offset, ids, outward );

				continue;

			}

			if ( field.kind == world::field_kind::TEXT || field.kind == world::field_kind::BUFFER ) {

				stock::bytes_zero ( cell + offset, 8 );

				continue;

			}

			if ( field.kind != world::field_kind::ENTITY )
				continue;

			if ( outward ) {

				world::entity link;
				uint32_t mapped [ 2 ] = { 0, 0 };

				stock::bytes_copy ( &link, cell + offset, 8 );
				mapped [ 0 ] = link.valid ( ) ? ids_net ( ids, link ) : 0;
				stock::bytes_copy ( cell + offset, mapped, 8 );

				continue;

			}

			uint32_t mapped [ 2 ] = { 0, 0 };

			stock::bytes_copy ( mapped, cell + offset, 8 );

			world::entity local = ids_local ( ids, mapped [ 0 ] );

			stock::bytes_copy ( cell + offset, &local, 8 );

		}

	}

}