#include "stock/formats/der/der.h"
#include "stock/calendar/dates/dates.h"

bool stock::der_piece::is ( const char* object ) const {

	int32_t at = 0;
	uint64_t held = 0;
	uint64_t first = 0;
	int32_t part = 0;

	if ( tag != DER_OBJECT )
		return false;

	while ( *object ) {

		uint64_t wanted = 0;

		for ( ; *object && *object != '.'; object++ )
			wanted = wanted * 10 + static_cast < uint64_t > ( *object - '0' );

		if ( *object )
			object++;

		if ( part++ == 0 ) {

			first = wanted * 40;
			continue;

		}

		if ( part == 2 )
			wanted += first;

		held = 0;

		do {

			if ( at == size || held >> 56 != 0 )
				return false;

			held = ( held << 7 ) | ( bytes [ at ] & 0x7F );

		} while ( bytes [ at++ ] & 0x80 );

		if ( held != wanted )
			return false;

	}

	return at == size;

}

stock::der_reader::der_reader ( const uint8_t* from, int32_t count ) {

	bytes = from;
	size = count;

}

stock::der_reader::der_reader ( const der_piece& inside ) {

	bytes = inside.bytes;
	size = inside.size;

}

bool stock::der_reader::more ( ) const {

	return at < size;

}

bool stock::der_reader::next ( der_piece& out ) {

	int32_t start = at;
	uint32_t length = 0;

	if ( size - at < 2 || ( bytes [ at ] & 0x1F ) == 0x1F )
		return false;

	out.tag = bytes [ at++ ];
	length = bytes [ at++ ];

	if ( length >= 0x80 ) {

		int32_t count = static_cast < int32_t > ( length & 0x7F );

		length = 0;

		if ( count == 0 || count > 3 || size - at < count || bytes [ at ] == 0 )
			return false;

		for ( int32_t i = 0; i < count; i++ )
			length = ( length << 8 ) | bytes [ at++ ];

		if ( length < 0x80 )
			return false;

	}

	if ( length > static_cast < uint32_t > ( size - at ) )
		return false;

	out.bytes = bytes + at;
	out.size = static_cast < int32_t > ( length );
	at += out.size;
	out.whole = bytes + start;
	out.whole_size = at - start;

	return true;

}

bool stock::der_reader::take ( uint8_t tag, der_piece& out ) {

	return next ( out ) && out.tag == tag;

}

bool stock::der_reader::given ( uint8_t tag, der_piece& out ) {

	return more ( ) && bytes [ at ] == tag && next ( out );

}

bool stock::der_number ( const der_piece& from, const uint8_t*& bytes, int32_t& size ) {

	if ( from.tag != DER_INTEGER || from.size == 0 || ( from.bytes [ 0 ] & 0x80 ) != 0 )
		return false;

	if ( from.size > 1 && from.bytes [ 0 ] == 0 && ( from.bytes [ 1 ] & 0x80 ) == 0 )
		return false;

	bytes = from.bytes;
	size = from.size;

	return true;

}

bool stock::der_small ( const der_piece& from, int32_t& out ) {

	const uint8_t* bytes = nullptr;
	int32_t size = 0;

	if ( !der_number ( from, bytes, size ) || size > 3 )
		return false;

	out = 0;

	for ( int32_t i = 0; i < size; i++ )
		out = ( out << 8 ) | bytes [ i ];

	return true;

}

bool stock::der_whole_bits ( const der_piece& from, const uint8_t*& bytes, int32_t& size ) {

	if ( from.tag != DER_BITS || from.size < 1 || from.bytes [ 0 ] != 0 )
		return false;

	bytes = from.bytes + 1;
	size = from.size - 1;

	return true;

}

bool stock::der_time ( const der_piece& from, int64_t& out ) {

	int32_t year_letters = from.tag == DER_UTC_TIME ? 2 : 4;
	int32_t fields [ 6 ] = { };
	int32_t at = 0;
	date_parts when;

	if ( ( from.tag != DER_UTC_TIME && from.tag != DER_FULL_TIME ) || from.size != year_letters + 11 || from.bytes [ from.size - 1 ] != 'Z' )
		return false;

	for ( int32_t i = 0; i < 6; i++ )
		for ( int32_t letters = i == 0 ? year_letters : 2; letters > 0; letters--, at++ ) {

			if ( from.bytes [ at ] < '0' || from.bytes [ at ] > '9' )
				return false;

			fields [ i ] = fields [ i ] * 10 + from.bytes [ at ] - '0';

		}

	if ( from.tag == DER_UTC_TIME )
		fields [ 0 ] += fields [ 0 ] < 50 ? 2000 : 1900;

	if ( fields [ 1 ] < 1 || fields [ 1 ] > 12 || fields [ 2 ] < 1 || fields [ 2 ] > 31 || fields [ 3 ] > 23 || fields [ 4 ] > 59 || fields [ 5 ] > 60 )
		return false;

	if ( fields [ 0 ] < 1700 || fields [ 0 ] > 2261 )
		fields [ 0 ] = fields [ 0 ] < 1700 ? 1700 : 2261;

	when.year = fields [ 0 ];
	when.month = fields [ 1 ];
	when.day = fields [ 2 ];
	when.hour = fields [ 3 ];
	when.minute = fields [ 4 ];
	when.second = fields [ 5 ];
	out = dates_join ( when );

	return true;

}