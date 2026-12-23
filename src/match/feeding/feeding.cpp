#include "match/feeding/feeding.h"
#include "sdk/lathe/lathe.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

match::match_feed::~match_feed ( ) {

	os::tcp_close ( link );

}

bool match::feeding_open ( match_feed& of, const stock::text& names, const char* port, stock::text& why ) {

	int64_t number = 0;
	stock::scanned read = stock::scan_number ( port, stock::length ( port ), number );

	if ( !read.fine || read.used != stock::length ( port ) || number < 1 || number > 65535 ) {

		why = stock::text ( "--feed takes the port of a program on this computer, 1 to 65535" );

		return false;

	}

	for ( int32_t at = 0; at < names.size ( ); at++ ) {

		int32_t from = at;

		while ( at < names.size ( ) && names.get ( ) [ at ] != ',' )
			at++;

		int32_t end = at;

		while ( from < end && names.get ( ) [ from ] == ' ' )
			from++;

		while ( end > from && names.get ( ) [ end - 1 ] == ' ' )
			end--;

		if ( end > from )
			of.names.push ( stock::text ( names.get ( ) + from, end - from ) );

	}

	if ( of.names.empty ( ) ) {

		why = stock::text ( "the project's feed setting names no components to send" );

		return false;

	}

	of.to = os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( number ) );

	return true;

}

void match::feeding_update ( match_feed& of, world::world& in, int64_t now ) {

	if ( of.names.empty ( ) )
		return;

	if ( of.link.state == os::tcp_state::CLOSED ) {

		if ( now >= of.next_at )
			feeding_begin ( of, in, now );

		return;

	}

	if ( feeding_go_on ( of ) && now < of.give_up )
		return;

	bool whole = of.sent == of.request.size ( );

	os::tcp_close ( of.link );
	of.told = whole ? of.sending : 0;
	of.next_at = now + ( whole ? FEEDING_EVERY : FEEDING_AGAIN );

}

void match::feeding_begin ( match_feed& of, world::world& in, int64_t now ) {

	stock::json_writer said;
	stock::writer whole;
	const uint8_t* cell = world::resource_read ( in, in.types.network );
	const uint8_t* clock = world::resource_read ( in, in.types.tick );
	lathe::network online;
	lathe::tick time;

	of.next_at = now + FEEDING_EVERY;
	feeding_say ( of, in, said );
	of.sending = stock::hash_bytes ( said.out.get ( ), said.out.size ( ) );

	if ( of.sending == of.told )
		return;

	if ( cell )
		stock::bytes_copy ( &online, cell, sizeof ( online ) );

	if ( clock )
		stock::bytes_copy ( &time, clock, sizeof ( time ) );

	whole.add ( "{\"tick\":" ).number ( time.number ).add ( ",\"slot\":" ).number ( online.slot ).add ( ",\"watching\":" ).add ( online.watching ? "true" : "false" ).add ( ",\"game\":" ).add ( said.out.get ( ), said.out.size ( ) ).letter ( '}' );

	stock::writer request;

	request.add ( "POST / HTTP/1.1\r\nHost: " ).add ( os::address_print ( of.to ) ).add ( "\r\nContent-Type: application/json\r\nContent-Length: " ).number ( whole.size ( ) ).add ( "\r\nConnection: close\r\n\r\n" ).add ( whole.get ( ), whole.size ( ) );
	of.request = request.take ( );
	of.sent = 0;
	of.give_up = now + FEEDING_PATIENCE;

	os::socket_error begun = os::tcp_connect ( of.link, of.to );

	if ( begun != os::socket_error::NONE )
		of.next_at = now + FEEDING_AGAIN;

}

bool match::feeding_go_on ( match_feed& of ) {

	os::socket_error state = os::tcp_connected ( of.link );
	uint8_t answer [ 1024 ];
	int32_t count = 0;

	while ( state == os::socket_error::NONE && of.sent < of.request.size ( ) ) {

		state = os::tcp_send ( of.link, of.request.get ( ) + of.sent, of.request.size ( ) - of.sent, count );
		of.sent += count;

	}

	for ( int32_t i = 0; i < FEEDING_READS_MOST && state == os::socket_error::NONE; i++ )
		state = os::tcp_receive ( of.link, answer, sizeof ( answer ), count );

	return state == os::socket_error::NONE || state == os::socket_error::EMPTY || state == os::socket_error::NO_ROOM;

}

void match::feeding_say ( const match_feed& of, world::world& in, stock::json_writer& out ) {

	stock::json_begin_object ( out );

	for ( const stock::text& name : of.names ) {

		int32_t type = world::types_find ( in.types, name.get ( ) );
		const world::type_record* record = world::types_at ( in.types, type );

		if ( !record )
			continue;

		if ( record->role == world::type_role::RESOURCE ) {

			const uint8_t* cell = world::resource_read ( in, type );

			if ( cell ) {

				stock::json_key ( out, name.get ( ) );
				feeding_record ( in, *record, cell, out );

			}

			continue;

		}

		if ( record->role != world::type_role::COMPONENT && record->role != world::type_role::TAG )
			continue;

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( all, type, world::query_access::READ );
		stock::json_key ( out, name.get ( ) );
		stock::json_begin_list ( out );

		while ( world::query_next ( in, all, walk, chunk ) ) {

			for ( int32_t r = 0; r < chunk.count; r++ ) {

				uint32_t net = feeding_net ( in, chunk.ids [ r ] );
				int32_t owner = -1;

				stock::json_begin_object ( out );

				if ( net != 0 ) {

					stock::bytes_copy ( &owner, world::world_read ( in, chunk.ids [ r ], in.types.net_entity ) + 4, 4 );
					stock::json_key ( out, "id" );
					stock::json_write_integer ( out, net );
					stock::json_key ( out, "owner" );
					stock::json_write_integer ( out, owner );

				}

				if ( record->size > 0 ) {

					stock::json_key ( out, "value" );
					feeding_record ( in, *record, static_cast < const uint8_t* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * record->size, out );

				}

				stock::json_end ( out );

			}

		}

		stock::json_end ( out );

	}

	stock::json_end ( out );

}

void match::feeding_record ( const world::world& in, const world::type_record& record, const uint8_t* cell, stock::json_writer& out ) {

	stock::json_begin_object ( out );

	for ( const world::field_record& field : record.fields ) {

		if ( field.kind == world::field_kind::BUFFER && !world::field_lists ( field ) )
			continue;

		stock::json_key ( out, field.name.get ( ) );
		feeding_field ( in, field, cell + field.offset, out );

	}

	stock::json_end ( out );

}

void match::feeding_field ( const world::world& in, const world::field_record& field, const uint8_t* cell, stock::json_writer& out ) {

	if ( field.kind == world::field_kind::BUFFER ) {

		feeding_list ( in, field, cell, out );

		return;

	}

	const world::type_record* nested = field.kind == world::field_kind::RECORD ? world::types_at ( in.types, field.record ) : nullptr;
	int32_t step = nested ? nested->size : world::field_size ( field.kind );

	if ( field.count > 1 )
		stock::json_begin_list ( out );

	for ( int32_t i = 0; i < field.count; i++ ) {

		if ( nested )
			feeding_record ( in, *nested, cell + i * step, out );
		else
			feeding_value ( in, field, cell + i * step, out );

	}

	if ( field.count > 1 )
		stock::json_end ( out );

}

void match::feeding_list ( const world::world& in, const world::field_record& field, const uint8_t* cell, stock::json_writer& out ) {

	int32_t size = world::field_item_size ( in.types, field );
	world::field_record item = world::field_items ( in.types, field, size );
	world::store_handle handle;

	item.names = field.names;
	stock::bytes_copy ( &handle, cell, 8 );
	stock::json_begin_list ( out );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );
	int32_t count = bytes && size > 0 ? world::store_size ( in.data, handle ) / size : 0;

	for ( int32_t i = 0; i < count; i++ )
		feeding_field ( in, item, bytes + i * size, out );

	stock::json_end ( out );

}

void match::feeding_value ( const world::world& in, const world::field_record& field, const uint8_t* cell, stock::json_writer& out ) {

	if ( field.kind == world::field_kind::BOOLEAN ) {

		stock::json_write_truth ( out, cell [ 0 ] != 0 );

	} else if ( field.kind == world::field_kind::FLOAT32 ) {

		float value = 0.0f;

		stock::bytes_copy ( &value, cell, 4 );
		stock::json_write_number ( out, value );

	} else if ( field.kind == world::field_kind::FLOAT64 ) {

		double value = 0.0;

		stock::bytes_copy ( &value, cell, 8 );
		stock::json_write_number ( out, value );

	} else if ( field.kind == world::field_kind::ENTITY ) {

		world::entity link;

		stock::bytes_copy ( &link, cell, 8 );

		uint32_t net = feeding_net ( in, link );

		if ( net != 0 )
			stock::json_write_integer ( out, net );
		else
			stock::json_write_nothing ( out );

	} else if ( field.kind == world::field_kind::TEXT ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, cell, 8 );
		stock::json_write_text ( out, world::store_text ( in.data, handle ) );

	} else {

		feeding_whole ( field, cell, out );

	}

}

void match::feeding_whole ( const world::field_record& field, const uint8_t* cell, stock::json_writer& out ) {

	int32_t size = world::field_size ( field.kind );
	bool is_signed = field.kind == world::field_kind::INT8 || field.kind == world::field_kind::INT16 || field.kind == world::field_kind::INT32 || field.kind == world::field_kind::INT64 || field.kind == world::field_kind::ENUM;
	uint64_t value = 0;

	stock::bytes_copy ( &value, cell, size );

	if ( is_signed && size < 8 && ( value >> ( size * 8 - 1 ) ) != 0 )
		value |= ~0ull << ( size * 8 );

	if ( field.kind == world::field_kind::ENUM && value < static_cast < uint64_t > ( field.names.count ( ) ) )
		stock::json_write_text ( out, field.names [ static_cast < int32_t > ( value ) ].get ( ) );
	else if ( size < 8 )
		stock::json_write_integer ( out, static_cast < int64_t > ( value ) );
	else if ( is_signed )
		stock::json_write_text ( out, stock::writer ( ).number ( static_cast < int64_t > ( value ) ).get ( ) );
	else
		stock::json_write_text ( out, stock::writer ( ).natural ( value ).get ( ) );

}

uint32_t match::feeding_net ( const world::world& in, world::entity which ) {

	const uint8_t* cell = in.types.net_entity >= 0 ? world::world_read ( in, which, in.types.net_entity ) : nullptr;
	uint32_t net = 0;

	if ( cell )
		stock::bytes_copy ( &net, cell, 4 );

	return net;

}