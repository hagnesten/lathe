#include "fonts/file/cmap/cmap.h"
#include "stock/essentials/basics/basics.h"

int32_t fonts::cmap_rank ( int32_t platform, int32_t encoding, int32_t format ) {

	bool wide = format == 12 || format == 13;
	bool narrow = format == 4 || format == 6;

	if ( platform == 1 && encoding == 0 )
		return format == 0 || narrow ? 1 : 0;

	if ( !wide && !narrow )
		return 0;

	if ( platform == 3 && encoding == 10 )
		return wide ? 6 : 0;

	if ( platform == 0 && encoding != 5 )
		return wide ? 5 : 3;

	if ( platform == 3 && encoding == 1 )
		return narrow ? 4 : 0;

	if ( platform == 3 && encoding == 0 )
		return narrow ? 2 : 0;

	return 0;

}

bool fonts::cmap_check ( const view& sub, int32_t format ) {

	if ( format == 4 ) {

		int64_t doubled = sub.u16 ( 6 );

		return doubled >= 2 && ( doubled & 1 ) == 0 && sub.holds ( 0, 16 + doubled * 4 );

	}

	if ( format == 0 )
		return sub.holds ( 0, 262 );

	if ( format == 6 )
		return sub.holds ( 0, 10 + static_cast < int64_t > ( sub.u16 ( 8 ) ) * 2 );

	if ( format == 12 || format == 13 )
		return sub.holds ( 0, 16 + static_cast < int64_t > ( sub.u32 ( 12 ) ) * 12 );

	if ( format == 14 )
		return sub.holds ( 0, 10 + static_cast < int64_t > ( sub.u32 ( 6 ) ) * 11 );

	return false;

}

bool fonts::cmap_open ( const view& table, cmap_table& out ) {

	int64_t count = table.u16 ( 2 );
	int32_t best = 0;

	out = cmap_table ( );

	if ( !table.holds ( 0, 4 + count * 8 ) )
		return false;

	for ( int64_t i = 0; i < count; i++ ) {

		int32_t platform = table.u16 ( 4 + i * 8 );
		int32_t encoding = table.u16 ( 6 + i * 8 );
		view sub = table.rest ( table.u32 ( 8 + i * 8 ) );
		int32_t format = sub.u16 ( 0 );

		if ( sub.empty ( ) || !cmap_check ( sub, format ) )
			continue;

		if ( format == 14 ) {

			if ( platform == 0 && encoding == 5 )
				out.variants = sub;

			continue;

		}

		int32_t rank = cmap_rank ( platform, encoding, format );

		if ( rank > best ) {

			best = rank;
			out.main = sub;
			out.format = format;
			out.symbol = platform == 3 && encoding == 0;
			out.roman = platform == 1;

		}

	}

	return best > 0;

}

uint32_t fonts::cmap_segments ( const view& sub, uint32_t code ) {

	int64_t doubled = sub.u16 ( 6 );
	int64_t low = 0;
	int64_t high = doubled / 2 - 1;

	if ( code > 0xFFFF || high < 0 )
		return 0;

	while ( low < high ) {

		int64_t middle = ( low + high ) / 2;

		if ( sub.u16 ( 14 + middle * 2 ) < code )
			low = middle + 1;
		else
			high = middle;

	}

	uint32_t last = sub.u16 ( 14 + low * 2 );
	uint32_t first = sub.u16 ( 16 + doubled + low * 2 );

	if ( last < code || first > code )
		return 0;

	uint32_t shift = sub.u16 ( 16 + doubled * 2 + low * 2 );
	int64_t range_at = 16 + doubled * 3 + low * 2;
	uint32_t range = sub.u16 ( range_at );

	if ( range == 0 )
		return ( code + shift ) & 0xFFFF;

	uint32_t glyph = sub.u16 ( range_at + range + static_cast < int64_t > ( code - first ) * 2 );

	return glyph == 0 ? 0 : ( glyph + shift ) & 0xFFFF;

}

uint32_t fonts::cmap_trimmed ( const view& sub, uint32_t code ) {

	uint32_t first = sub.u16 ( 6 );
	uint32_t count = sub.u16 ( 8 );

	if ( code < first || code - first >= count )
		return 0;

	return sub.u16 ( 10 + static_cast < int64_t > ( code - first ) * 2 );

}

uint32_t fonts::cmap_groups ( const view& sub, uint32_t code, bool many_to_one ) {

	int64_t low = 0;
	int64_t high = static_cast < int64_t > ( sub.u32 ( 12 ) ) - 1;

	while ( low <= high ) {

		int64_t middle = ( low + high ) / 2;
		int64_t at = 16 + middle * 12;
		uint32_t first = sub.u32 ( at );
		uint32_t last = sub.u32 ( at + 4 );

		if ( code < first )
			high = middle - 1;
		else if ( code > last )
			low = middle + 1;
		else
			return many_to_one ? sub.u32 ( at + 8 ) : sub.u32 ( at + 8 ) + ( code - first );

	}

	return 0;

}

uint32_t fonts::cmap_roman ( uint32_t code ) {

	const uint16_t high [ 128 ] = {

		0x00C4, 0x00C5, 0x00C7, 0x00C9, 0x00D1, 0x00D6, 0x00DC, 0x00E1, 0x00E0, 0x00E2, 0x00E4, 0x00E3, 0x00E5, 0x00E7, 0x00E9, 0x00E8,
		0x00EA, 0x00EB, 0x00ED, 0x00EC, 0x00EE, 0x00EF, 0x00F1, 0x00F3, 0x00F2, 0x00F4, 0x00F6, 0x00F5, 0x00FA, 0x00F9, 0x00FB, 0x00FC,
		0x2020, 0x00B0, 0x00A2, 0x00A3, 0x00A7, 0x2022, 0x00B6, 0x00DF, 0x00AE, 0x00A9, 0x2122, 0x00B4, 0x00A8, 0x2260, 0x00C6, 0x00D8,
		0x221E, 0x00B1, 0x2264, 0x2265, 0x00A5, 0x00B5, 0x2202, 0x2211, 0x220F, 0x03C0, 0x222B, 0x00AA, 0x00BA, 0x03A9, 0x00E6, 0x00F8,
		0x00BF, 0x00A1, 0x00AC, 0x221A, 0x0192, 0x2248, 0x2206, 0x00AB, 0x00BB, 0x2026, 0x00A0, 0x00C0, 0x00C3, 0x00D5, 0x0152, 0x0153,
		0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0x00F7, 0x25CA, 0x00FF, 0x0178, 0x2044, 0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02,
		0x2021, 0x00B7, 0x201A, 0x201E, 0x2030, 0x00C2, 0x00CA, 0x00C1, 0x00CB, 0x00C8, 0x00CD, 0x00CE, 0x00CF, 0x00CC, 0x00D3, 0x00D4,
		0xF8FF, 0x00D2, 0x00DA, 0x00DB, 0x00D9, 0x0131, 0x02C6, 0x02DC, 0x00AF, 0x02D8, 0x02D9, 0x02DA, 0x00B8, 0x02DD, 0x02DB, 0x02C7

	};

	if ( code < 128 )
		return code;

	for ( uint32_t i = 0; i < 128; i++ )
		if ( high [ i ] == code )
			return 128 + i;

	return CMAP_NO_ROMAN;

}

uint32_t fonts::cmap_find ( const cmap_table& map, uint32_t code ) {

	uint32_t glyph = 0;

	if ( map.roman )
		code = cmap_roman ( code );

	if ( map.format == 0 )
		glyph = code < 256 ? map.main.u8 ( 6 + static_cast < int64_t > ( code ) ) : 0;
	else if ( map.format == 4 )
		glyph = cmap_segments ( map.main, code );
	else if ( map.format == 6 )
		glyph = cmap_trimmed ( map.main, code );
	else if ( map.format == 12 || map.format == 13 )
		glyph = cmap_groups ( map.main, code, map.format == 13 );

	if ( glyph == 0 && map.symbol && code < 0x100 )
		return map.format == 4 ? cmap_segments ( map.main, 0xF000 + code ) : cmap_trimmed ( map.main, 0xF000 + code );

	return glyph;

}

uint32_t fonts::cmap_variant ( const cmap_table& map, uint32_t code, uint32_t selector ) {

	const view& sub = map.variants;
	int64_t low = 0;
	int64_t high = static_cast < int64_t > ( sub.u32 ( 6 ) ) - 1;
	int64_t found = -1;

	if ( sub.empty ( ) )
		return CMAP_NO_VARIANT;

	while ( low <= high && found < 0 ) {

		int64_t middle = ( low + high ) / 2;
		uint32_t here = sub.u24 ( 10 + middle * 11 );

		if ( selector < here )
			high = middle - 1;
		else if ( selector > here )
			low = middle + 1;
		else
			found = middle;

	}

	if ( found < 0 )
		return CMAP_NO_VARIANT;

	view plain = sub.rest ( sub.u32 ( 10 + found * 11 + 3 ) );
	view mapped = sub.rest ( sub.u32 ( 10 + found * 11 + 7 ) );

	if ( sub.u32 ( 10 + found * 11 + 3 ) != 0 && !plain.empty ( ) ) {

		low = 0;
		high = stock::min ( static_cast < int64_t > ( plain.u32 ( 0 ) ), ( plain.size - 4 ) / 4 ) - 1;

		while ( low <= high ) {

			int64_t middle = ( low + high ) / 2;
			uint32_t first = plain.u24 ( 4 + middle * 4 );
			uint32_t last = first + plain.u8 ( 4 + middle * 4 + 3 );

			if ( code < first )
				high = middle - 1;
			else if ( code > last )
				low = middle + 1;
			else
				return CMAP_DEFAULT_VARIANT;

		}

	}

	if ( sub.u32 ( 10 + found * 11 + 7 ) != 0 && !mapped.empty ( ) ) {

		low = 0;
		high = stock::min ( static_cast < int64_t > ( mapped.u32 ( 0 ) ), ( mapped.size - 4 ) / 5 ) - 1;

		while ( low <= high ) {

			int64_t middle = ( low + high ) / 2;
			uint32_t here = mapped.u24 ( 4 + middle * 5 );

			if ( code < here )
				high = middle - 1;
			else if ( code > here )
				low = middle + 1;
			else
				return mapped.u16 ( 4 + middle * 5 + 3 );

		}

	}

	return CMAP_NO_VARIANT;

}

uint32_t fonts::cmap_glyph ( const cmap_table& map, uint32_t code, uint32_t selector ) {

	if ( selector != 0 ) {

		uint32_t variant = cmap_variant ( map, code, selector );

		if ( variant != CMAP_NO_VARIANT && variant != CMAP_DEFAULT_VARIANT )
			return variant;

	}

	return cmap_find ( map, code );

}

bool fonts::cmap_selector ( uint32_t code ) {

	return ( code >= 0xFE00 && code <= 0xFE0F ) || ( code >= 0xE0100 && code <= 0xE01EF ) || ( code >= 0x180B && code <= 0x180D );

}