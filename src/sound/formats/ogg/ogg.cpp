#include "sound/formats/ogg/ogg.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/writer/writer.h"

uint32_t sound::ogg_crc ( const uint8_t* bytes, int64_t size, uint32_t crc ) {

	for ( int64_t i = 0; i < size; i++ ) {

		crc ^= static_cast < uint32_t > ( bytes [ i ] ) << 24;

		for ( int32_t bit = 0; bit < 8; bit++ )
			crc = ( crc & 0x80000000u ) ? ( crc << 1 ) ^ OGG_POLY : crc << 1;

	}

	return crc;

}

uint32_t sound::ogg_page_crc ( const uint8_t* page, int64_t size ) {

	const uint8_t zero [ 4 ] = { 0, 0, 0, 0 };
	uint32_t crc = ogg_crc ( page, 22, 0 );

	crc = ogg_crc ( zero, 4, crc );

	return ogg_crc ( page + 26, size - 26, crc );

}

int64_t sound::ogg_find ( const uint8_t* bytes, int64_t size, int64_t from ) {

	for ( int64_t at = from; at + 4 <= size; at++ )
		if ( bytes [ at ] == 'O' && bytes [ at + 1 ] == 'g' && bytes [ at + 2 ] == 'g' && bytes [ at + 3 ] == 'S' )
			return at;

	return -1;

}

bool sound::ogg_read ( const uint8_t* bytes, int64_t size, ogg_stream& out, stock::text& why ) {

	bool chosen = false;
	bool open = false;
	int64_t at = 0;
	ogg_packet growing;

	out = ogg_stream ( );

	if ( !bytes || size < OGG_HEADER || size > OGG_FILE_MOST || ogg_find ( bytes, size, 0 ) != 0 ) {

		why = stock::text ( "it is not an Ogg file" );

		return false;

	}

	while ( at >= 0 && at + OGG_HEADER <= size && !out.ended ) {

		const uint8_t* page = bytes + at;
		int32_t segments = page [ 26 ];
		int64_t length = OGG_HEADER + segments;

		if ( page [ 4 ] != 0 || at + length > size ) {

			out.bad_pages++;
			at = ogg_find ( bytes, size, at + 1 );

			continue;

		}

		for ( int32_t i = 0; i < segments; i++ )
			length += page [ OGG_HEADER + i ];

		if ( at + length > size || ogg_page_crc ( page, length ) != stock::read_le32 ( page + 22 ) ) {

			out.bad_pages++;
			at = ogg_find ( bytes, size, at + 1 );

			continue;

		}

		uint32_t kind = page [ 5 ];
		uint32_t serial = stock::read_le32 ( page + 14 );
		int64_t granule = static_cast < int64_t > ( stock::read_le64 ( page + 6 ) );

		if ( !chosen && ( kind & OGG_FIRST ) ) {

			chosen = true;
			out.serial = serial;

		}

		if ( !chosen || serial != out.serial ) {

			at += length;

			continue;

		}

		out.pages++;

		if ( open && !( kind & OGG_CONTINUED ) ) {

			open = false;
			out.bytes.resize ( static_cast < int32_t > ( growing.from ) );

		}

		int32_t first = 0;
		int64_t body = at + OGG_HEADER + segments;
		int32_t done_before = out.packets.count ( );

		if ( !open && ( kind & OGG_CONTINUED ) ) {

			while ( first < segments && page [ OGG_HEADER + first ] == 255 )
				body += page [ OGG_HEADER + first++ ];

			if ( first < segments )
				body += page [ OGG_HEADER + first++ ];

		}

		for ( int32_t s = first; s < segments; s++ ) {

			int32_t lace = page [ OGG_HEADER + s ];

			if ( !open ) {

				growing = ogg_packet ( );
				growing.from = out.bytes.count ( );
				open = true;

			}

			out.bytes.add ( bytes + body, lace );
			body += lace;

			if ( lace < 255 ) {

				growing.size = static_cast < int32_t > ( out.bytes.count ( ) - growing.from );
				out.packets.push ( growing );
				open = false;

			}

		}

		if ( granule >= 0 ) {

			out.last_granule = granule;

			if ( out.packets.count ( ) > done_before )
				out.packets.back ( ).granule = granule;

		}

		out.ended = ( kind & OGG_LAST ) != 0;
		at += length;

	}

	if ( out.packets.empty ( ) ) {

		why = stock::text ( "the Ogg file holds no whole packet" );

		return false;

	}

	return true;

}