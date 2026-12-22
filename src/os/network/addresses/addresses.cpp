#include "os/network/addresses/addresses.h"
#include "stock/strings/writer/writer.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"

bool os::address_parse ( const char* letters, int32_t size, net_address& out ) {

	out = net_address ( );

	if ( !letters || size <= 0 || size > ADDRESSES_TEXT_MOST )
		return false;

	int32_t host_from = 0;
	int32_t host_end = size;
	int32_t port_from = -1;
	bool bracketed = letters [ 0 ] == '[';

	if ( bracketed ) {

		int32_t close = -1;

		for ( int32_t i = 1; i < size && close < 0; i++ )
			if ( letters [ i ] == ']' )
				close = i;

		if ( close < 0 )
			return false;

		host_from = 1;
		host_end = close;

		if ( close + 1 < size ) {

			if ( letters [ close + 1 ] != ':' )
				return false;

			port_from = close + 2;

		}

	} else {

		int32_t colons = 0;
		int32_t last = -1;

		for ( int32_t i = 0; i < size; i++ ) {

			if ( letters [ i ] == ':' ) {

				colons++;
				last = i;

			}

		}

		if ( colons == 1 ) {

			host_end = last;
			port_from = last + 1;

		}

	}

	if ( port_from >= 0 && !address_parse_port ( letters + port_from, size - port_from, out.port ) )
		return false;

	int32_t scope_mark = -1;

	for ( int32_t i = host_from; i < host_end && scope_mark < 0; i++ )
		if ( letters [ i ] == '%' )
			scope_mark = i;

	bool v6 = bracketed;

	for ( int32_t i = host_from; i < host_end && !v6; i++ )
		v6 = letters [ i ] == ':';

	if ( !v6 ) {

		if ( scope_mark >= 0 || !address_parse_v4 ( letters + host_from, host_end - host_from, out.bytes ) )
			return false;

		out.family = address_family::V4;

		return true;

	}

	int32_t bare_end = scope_mark >= 0 ? scope_mark : host_end;

	if ( !address_parse_v6 ( letters + host_from, bare_end - host_from, out.bytes ) )
		return false;

	if ( scope_mark >= 0 ) {

		uint32_t scope = 0;
		int32_t digits = host_end - scope_mark - 1;

		if ( digits <= 0 || digits > 10 )
			return false;

		for ( int32_t i = scope_mark + 1; i < host_end; i++ ) {

			if ( letters [ i ] < '0' || letters [ i ] > '9' )
				return false;

			uint64_t grown = static_cast < uint64_t > ( scope ) * 10u + static_cast < uint32_t > ( letters [ i ] - '0' );

			if ( grown > 0xFFFFFFFFull )
				return false;

			scope = static_cast < uint32_t > ( grown );

		}

		out.scope = scope;

	}

	out.family = address_family::V6;

	return true;

}

bool os::address_parse ( const char* letters, net_address& out ) {

	int32_t size = 0;

	while ( letters && letters [ size ] && size <= ADDRESSES_TEXT_MOST )
		size++;

	return address_parse ( letters, size, out );

}

bool os::address_parse_v4 ( const char* letters, int32_t size, uint8_t* out ) {

	int32_t part = 0;
	int32_t at = 0;

	while ( part < 4 ) {

		int32_t start = at;
		uint32_t value = 0;

		while ( at < size && letters [ at ] >= '0' && letters [ at ] <= '9' && at - start < 4 ) {

			value = value * 10u + static_cast < uint32_t > ( letters [ at ] - '0' );
			at++;

		}

		int32_t digits = at - start;

		if ( digits == 0 || digits > 3 || value > 255 || ( digits > 1 && letters [ start ] == '0' ) )
			return false;

		out [ part++ ] = static_cast < uint8_t > ( value );

		if ( part == 4 )
			break;

		if ( at >= size || letters [ at ] != '.' )
			return false;

		at++;

	}

	return at == size;

}

bool os::address_parse_v6 ( const char* letters, int32_t size, uint8_t* out ) {

	uint16_t head [ ADDRESSES_GROUPS ] = { };
	uint16_t tail [ ADDRESSES_GROUPS ] = { };
	int32_t head_count = 0;
	int32_t tail_count = 0;
	bool gap = false;
	int32_t at = 0;

	if ( size < 2 )
		return false;

	if ( letters [ 0 ] == ':' ) {

		if ( letters [ 1 ] != ':' )
			return false;

		gap = true;
		at = 2;

	}

	while ( at < size ) {

		int32_t start = at;
		uint32_t value = 0;

		while ( at < size && stock::scan_hex_digit ( letters [ at ] ) >= 0 && at - start < 5 ) {

			value = value * 16u + static_cast < uint32_t > ( stock::scan_hex_digit ( letters [ at ] ) );
			at++;

		}

		uint16_t* groups = gap ? tail : head;
		int32_t& count = gap ? tail_count : head_count;

		if ( at < size && letters [ at ] == '.' ) {

			uint8_t quad [ 4 ] = { };

			if ( head_count + tail_count + 2 > ADDRESSES_GROUPS || !address_parse_v4 ( letters + start, size - start, quad ) )
				return false;

			groups [ count++ ] = static_cast < uint16_t > ( ( quad [ 0 ] << 8 ) | quad [ 1 ] );
			groups [ count++ ] = static_cast < uint16_t > ( ( quad [ 2 ] << 8 ) | quad [ 3 ] );
			at = size;

			break;

		}

		int32_t digits = at - start;

		if ( digits == 0 || digits > 4 || head_count + tail_count >= ADDRESSES_GROUPS )
			return false;

		groups [ count++ ] = static_cast < uint16_t > ( value );

		if ( at == size )
			break;

		if ( letters [ at ] != ':' )
			return false;

		at++;

		if ( at < size && letters [ at ] == ':' ) {

			if ( gap )
				return false;

			gap = true;
			at++;

		} else if ( at == size ) {

			return false;

		}

	}

	int32_t total = head_count + tail_count;

	if ( gap ? total > ADDRESSES_GROUPS - 1 : total != ADDRESSES_GROUPS )
		return false;

	uint16_t groups [ ADDRESSES_GROUPS ] = { };

	for ( int32_t i = 0; i < head_count; i++ )
		groups [ i ] = head [ i ];

	for ( int32_t i = 0; i < tail_count; i++ )
		groups [ ADDRESSES_GROUPS - tail_count + i ] = tail [ i ];

	for ( int32_t i = 0; i < ADDRESSES_GROUPS; i++ ) {

		out [ i * 2 ] = static_cast < uint8_t > ( groups [ i ] >> 8 );
		out [ i * 2 + 1 ] = static_cast < uint8_t > ( groups [ i ] );

	}

	return true;

}

bool os::address_parse_port ( const char* letters, int32_t size, uint16_t& out ) {

	uint32_t value = 0;

	if ( size <= 0 || size > 5 )
		return false;

	for ( int32_t i = 0; i < size; i++ ) {

		if ( letters [ i ] < '0' || letters [ i ] > '9' )
			return false;

		value = value * 10u + static_cast < uint32_t > ( letters [ i ] - '0' );

	}

	if ( value > 65535 || ( size > 1 && letters [ 0 ] == '0' ) )
		return false;

	out = static_cast < uint16_t > ( value );

	return true;

}

stock::text os::address_print ( const net_address& of ) {

	stock::writer out;
	const char* digits = "0123456789abcdef";

	if ( of.family == address_family::V4 ) {

		out.number ( of.bytes [ 0 ] ).letter ( '.' ).number ( of.bytes [ 1 ] ).letter ( '.' ).number ( of.bytes [ 2 ] ).letter ( '.' ).number ( of.bytes [ 3 ] );
		out.letter ( ':' ).number ( of.port );

		return out.take ( );

	}

	if ( of.family != address_family::V6 )
		return stock::text ( "none" );

	uint16_t groups [ ADDRESSES_GROUPS ] = { };

	for ( int32_t i = 0; i < ADDRESSES_GROUPS; i++ )
		groups [ i ] = static_cast < uint16_t > ( ( of.bytes [ i * 2 ] << 8 ) | of.bytes [ i * 2 + 1 ] );

	out.letter ( '[' );

	bool mapped = groups [ 5 ] == 0xFFFFu;

	for ( int32_t i = 0; i < 5 && mapped; i++ )
		mapped = groups [ i ] == 0;

	if ( mapped ) {

		out.add ( "::ffff:" ).number ( of.bytes [ 12 ] ).letter ( '.' ).number ( of.bytes [ 13 ] ).letter ( '.' ).number ( of.bytes [ 14 ] ).letter ( '.' ).number ( of.bytes [ 15 ] );

	} else {

		int32_t best_from = -1;
		int32_t best_length = 1;

		for ( int32_t i = 0; i < ADDRESSES_GROUPS; ) {

			if ( groups [ i ] != 0 ) {

				i++;

				continue;

			}

			int32_t from = i;

			while ( i < ADDRESSES_GROUPS && groups [ i ] == 0 )
				i++;

			if ( i - from > best_length ) {

				best_from = from;
				best_length = i - from;

			}

		}

		for ( int32_t i = 0; i < ADDRESSES_GROUPS; ) {

			if ( i == best_from ) {

				out.add ( "::" );
				i += best_length;

				continue;

			}

			if ( i > 0 && i != best_from + best_length )
				out.letter ( ':' );

			bool started = false;

			for ( int32_t shift = 12; shift >= 0; shift -= 4 ) {

				int32_t nibble = ( groups [ i ] >> shift ) & 15;

				if ( nibble != 0 || started || shift == 0 ) {

					out.letter ( digits [ nibble ] );
					started = true;

				}

			}

			i++;

		}

	}

	if ( of.scope != 0 )
		out.letter ( '%' ).natural ( of.scope );

	out.add ( "]:" ).number ( of.port );

	return out.take ( );

}

bool os::address_same ( const net_address& a, const net_address& b ) {

	if ( a.family != b.family || a.port != b.port || a.scope != b.scope )
		return false;

	return stock::bytes_equal ( a.bytes, b.bytes, a.family == address_family::V4 ? 4 : 16 );

}

uint64_t os::address_hash ( const net_address& of ) {

	uint8_t packed [ 24 ] = { };

	packed [ 0 ] = static_cast < uint8_t > ( of.family );
	packed [ 1 ] = static_cast < uint8_t > ( of.port );
	packed [ 2 ] = static_cast < uint8_t > ( of.port >> 8 );
	stock::bytes_copy ( packed + 4, &of.scope, 4 );
	stock::bytes_copy ( packed + 8, of.bytes, of.family == address_family::V4 ? 4 : 16 );

	return stock::hash_bytes ( packed, 24, 0x6E6574u );

}

os::net_address os::address_loopback ( address_family family, uint16_t port ) {

	net_address made;

	made.family = family;
	made.port = port;

	if ( family == address_family::V4 ) {

		made.bytes [ 0 ] = 127;
		made.bytes [ 3 ] = 1;

	} else {

		made.bytes [ 15 ] = 1;

	}

	return made;

}

os::net_address os::address_toward ( const net_address& peer ) {

	return address_is_loopback ( peer ) ? address_loopback ( peer.family, 0 ) : address_every ( peer.family, 0 );

}

os::net_address os::address_moved ( const net_address& from, uint16_t port ) {

	net_address made = from;

	made.port = port;

	return made;

}

os::net_address os::address_every ( address_family family, uint16_t port ) {

	net_address made;

	made.family = family;
	made.port = port;

	return made;

}

bool os::address_is_loopback ( const net_address& of ) {

	if ( of.family == address_family::V4 )
		return of.bytes [ 0 ] == 127;

	if ( of.family != address_family::V6 )
		return false;

	for ( int32_t i = 0; i < 15; i++ )
		if ( of.bytes [ i ] != 0 )
			return false;

	return of.bytes [ 15 ] == 1;

}

bool os::address_is_every ( const net_address& of ) {

	if ( of.family == address_family::NONE )
		return false;

	for ( int32_t i = 0; i < ( of.family == address_family::V4 ? 4 : 16 ); i++ )
		if ( of.bytes [ i ] != 0 )
			return false;

	return true;

}