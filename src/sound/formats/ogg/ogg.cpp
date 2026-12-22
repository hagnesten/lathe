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

bool sound::ogg_take ( ogg_pager& pager, const uint8_t* page, stock::list < uint8_t >& bytes, stock::list < ogg_packet >& packets ) {

	uint32_t kind = page [ 5 ];
	uint32_t serial = stock::read_le32 ( page + 14 );
	int64_t granule = static_cast < int64_t > ( stock::read_le64 ( page + 6 ) );
	int32_t segments = page [ 26 ];

	if ( !pager.chosen && ( kind & OGG_FIRST ) ) {

		pager.chosen = true;
		pager.serial = serial;

	}

	if ( !pager.chosen || serial != pager.serial )
		return false;

	if ( pager.open && !( kind & OGG_CONTINUED ) ) {

		pager.open = false;
		bytes.resize ( static_cast < int32_t > ( pager.growing.from ) );

	}

	int32_t first = 0;
	int64_t body = OGG_HEADER + segments;
	int32_t done_before = packets.count ( );

	if ( !pager.open && ( kind & OGG_CONTINUED ) ) {

		while ( first < segments && page [ OGG_HEADER + first ] == 255 )
			body += page [ OGG_HEADER + first++ ];

		if ( first < segments )
			body += page [ OGG_HEADER + first++ ];

	}

	for ( int32_t s = first; s < segments; s++ ) {

		int32_t lace = page [ OGG_HEADER + s ];

		if ( !pager.open ) {

			pager.growing = ogg_packet ( );
			pager.growing.from = bytes.count ( );
			pager.open = true;

		}

		bytes.add ( page + body, lace );
		body += lace;

		if ( lace < 255 ) {

			pager.growing.size = static_cast < int32_t > ( bytes.count ( ) - pager.growing.from );
			packets.push ( pager.growing );
			pager.open = false;

		}

	}

	if ( granule >= 0 && packets.count ( ) > done_before )
		packets.back ( ).granule = granule;

	pager.ended = ( kind & OGG_LAST ) != 0;

	return true;

}

bool sound::ogg_read ( const uint8_t* bytes, int64_t size, ogg_stream& out, stock::text& why ) {

	ogg_pager pager;
	int64_t at = 0;

	out = ogg_stream ( );

	if ( !bytes || size < OGG_HEADER || size > OGG_FILE_MOST || ogg_find ( bytes, size, 0 ) != 0 ) {

		why = stock::text ( "it is not an Ogg file" );

		return false;

	}

	while ( at >= 0 && at + OGG_HEADER <= size && !pager.ended ) {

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

		if ( ogg_take ( pager, page, out.bytes, out.packets ) ) {

			int64_t granule = static_cast < int64_t > ( stock::read_le64 ( page + 6 ) );

			out.pages++;

			if ( granule >= 0 )
				out.last_granule = granule;

		}

		at += length;

	}

	out.serial = pager.serial;
	out.ended = pager.ended;

	if ( out.packets.empty ( ) ) {

		why = stock::text ( "the Ogg file holds no whole packet" );

		return false;

	}

	return true;

}

void sound::ogg_page ( ogg_writer& pages, bool last, stock::list < uint8_t >& out ) {

	int32_t at = out.count ( );
	int32_t size = OGG_HEADER + pages.laces.count ( ) + pages.body.count ( );
	const char* mark = "OggS";

	out.resize ( at + OGG_HEADER );

	uint8_t* head = out.data ( ) + at;

	for ( int32_t i = 0; i < 4; i++ )
		head [ i ] = static_cast < uint8_t > ( mark [ i ] );

	head [ 5 ] = static_cast < uint8_t > ( ( pages.continued ? OGG_CONTINUED : 0 ) | ( pages.number == 0 ? OGG_FIRST : 0 ) | ( last ? OGG_LAST : 0 ) );
	stock::write_le64 ( head + 6, static_cast < uint64_t > ( pages.granule ) );
	stock::write_le32 ( head + 14, pages.serial );
	stock::write_le32 ( head + 18, static_cast < uint32_t > ( pages.number ) );
	head [ 26 ] = static_cast < uint8_t > ( pages.laces.count ( ) );
	out.add ( pages.laces.data ( ), pages.laces.count ( ) );
	out.add ( pages.body.data ( ), pages.body.count ( ) );
	stock::write_le32 ( out.data ( ) + at + 22, ogg_page_crc ( out.data ( ) + at, size ) );
	pages.laces.clear ( );
	pages.body.clear ( );
	pages.number++;
	pages.granule = -1;
	pages.continued = false;

}

void sound::ogg_put ( ogg_writer& pages, const stock::list < uint8_t >& packet, int64_t granule, bool flush, bool last, stock::list < uint8_t >& out ) {

	int32_t laces = packet.count ( ) / 255 + 1;

	for ( int32_t i = 0; i < laces; i++ ) {

		int32_t lace = i + 1 < laces ? 255 : packet.count ( ) % 255;

		if ( pages.laces.count ( ) == OGG_LACES_MOST ) {

			ogg_page ( pages, false, out );
			pages.continued = i > 0;

		}

		pages.laces.push ( static_cast < uint8_t > ( lace ) );
		pages.body.add ( packet.data ( ) + i * 255, lace );

	}

	pages.granule = granule;

	if ( flush || last || pages.body.count ( ) >= OGG_PAGE_FULL )
		ogg_page ( pages, last, out );

}