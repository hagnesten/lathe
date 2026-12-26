#include "fonts/writing/trimming/trimming.h"
#include "fonts/writing/styling/styling.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool fonts::trimming_step ( trimming& made, int64_t amount ) {

	made.steps += amount;

	return made.steps <= TRIMMING_STEPS_MOST;

}

void fonts::trimming_keep ( trimming& made, uint32_t glyph ) {

	if ( glyph >= static_cast < uint32_t > ( made.kept.count ( ) ) || made.kept [ static_cast < int32_t > ( glyph ) ] )
		return;

	made.kept [ static_cast < int32_t > ( glyph ) ] = 1;
	made.fresh.push ( glyph );

}

bool fonts::trimming_kept ( const trimming& made, uint32_t glyph ) {

	return glyph < static_cast < uint32_t > ( made.kept.count ( ) ) && made.kept [ static_cast < int32_t > ( glyph ) ];

}

void fonts::trimming_codes ( trimming& made, const stock::list < trimming_span >& wanted ) {

	stock::list < trimming_span > spans = wanted;
	uint32_t next = 0;

	for ( int32_t i = 1; i < spans.count ( ); i++ )
		for ( int32_t j = i; j > 0 && spans [ j ].first < spans [ j - 1 ].first; j-- )
			stock::swap ( spans [ j ], spans [ j - 1 ] );

	for ( const trimming_span& span : spans ) {

		for ( uint32_t code = stock::max ( span.first, next ); code <= span.last && code < TRIMMING_CODES_MOST; code++ ) {

			uint32_t glyph = face_glyph ( made.from, code );

			next = code + 1;

			if ( glyph == 0 )
				continue;

			trimming_keep ( made, glyph );
			made.codes.push ( builder_code { code, glyph } );

		}

	}

}

void fonts::trimming_parts ( trimming& made ) {

	while ( !made.fresh.empty ( ) ) {

		view data;
		int64_t at = 10;
		uint32_t flags = GLYF_MORE_PARTS;
		uint32_t glyph = made.fresh.back ( );

		made.fresh.cut ( made.fresh.count ( ) - 1 );

		if ( made.from.has_cff || !glyf_range ( made.from.glyphs, glyph, data ) || data.i16 ( 0 ) >= 0 )
			continue;

		while ( ( flags & GLYF_MORE_PARTS ) && data.holds ( at, 4 ) ) {

			flags = data.u16 ( at );
			trimming_keep ( made, data.u16 ( at + 2 ) );
			at += 4 + ( flags & GLYF_ARGS_WORDS ? 4 : 2 ) + ( flags & GLYF_HAS_SCALE ? 2 : flags & GLYF_HAS_XY_SCALE ? 4 : flags & GLYF_HAS_MATRIX ? 8 : 0 );

		}

	}

}

bool fonts::trimming_covered ( trimming& made, const view& table, int64_t at, stock::list < uint32_t >& out ) {

	int32_t form = table.u16 ( at );
	int32_t count = table.u16 ( at + 2 );

	out.clear ( );

	if ( !trimming_step ( made, count ) )
		return false;

	for ( int32_t i = 0; i < count && form == 1; i++ )
		out.push ( table.u16 ( at + 4 + i * 2 ) );

	for ( int32_t i = 0; i < count && form == 2; i++ ) {

		uint32_t first = table.u16 ( at + 4 + i * 6 );
		uint32_t last = table.u16 ( at + 6 + i * 6 );

		if ( last < first || !trimming_step ( made, last - first ) || out.count ( ) > 65535 )
			return false;

		for ( uint32_t glyph = first; glyph <= last; glyph++ )
			out.push ( glyph );

	}

	return true;

}

bool fonts::trimming_swaps ( trimming& made ) {

	const view& table = made.from.gsub;
	int64_t lookups = table.u16 ( 8 );
	bool more = true;

	if ( table.empty ( ) || lookups == 0 )
		return true;

	while ( more ) {

		int32_t before = made.fresh.count ( );

		for ( int32_t i = 0; i < table.u16 ( lookups ); i++ ) {

			int64_t lookup = lookups + table.u16 ( lookups + 2 + i * 2 );
			int32_t subtables = table.u16 ( lookup + 4 );

			for ( int32_t k = 0; k < subtables; k++ ) {

				int32_t kind = table.u16 ( lookup );
				int64_t at = lookup + table.u16 ( lookup + 6 + k * 2 );

				if ( kind == 7 ) {

					kind = table.u16 ( at + 2 );
					at += table.u32 ( at + 4 );

				}

				if ( !trimming_step ( made, 1 ) || !trimming_swap ( made, kind, table.rest ( at ) ) )
					return false;

			}

		}

		more = made.fresh.count ( ) > before;
		trimming_parts ( made );

	}

	return true;

}

bool fonts::trimming_swap ( trimming& made, int32_t kind, const view& table ) {

	stock::list < uint32_t > covered;
	int32_t form = table.u16 ( 0 );

	if ( kind != 1 && kind != 2 && kind != 3 && kind != 4 && kind != 8 )
		return true;

	if ( !trimming_covered ( made, table, table.u16 ( 2 ), covered ) )
		return false;

	int64_t results = 6;

	if ( kind == 8 ) {

		results = 6 + table.u16 ( 4 ) * 2;
		results += 4 + table.u16 ( results ) * 2;

	}

	for ( int32_t i = 0; i < covered.count ( ); i++ ) {

		if ( !trimming_kept ( made, covered [ i ] ) )
			continue;

		if ( kind == 1 && form == 1 ) {

			trimming_keep ( made, ( covered [ i ] + table.u16 ( 4 ) ) & 0xFFFF );

			continue;

		}

		if ( kind == 1 || kind == 8 ) {

			if ( i < table.u16 ( kind == 1 ? 4 : results - 2 ) )
				trimming_keep ( made, table.u16 ( results + i * 2 ) );

			continue;

		}

		if ( i >= table.u16 ( 4 ) )
			continue;

		view group = table.rest ( table.u16 ( 6 + i * 2 ) );
		int32_t count = group.u16 ( 0 );

		if ( !trimming_step ( made, count ) )
			return false;

		for ( int32_t k = 0; k < count; k++ ) {

			if ( kind != 4 ) {

				trimming_keep ( made, group.u16 ( 2 + k * 2 ) );

				continue;

			}

			view joined = group.rest ( group.u16 ( 2 + k * 2 ) );
			int32_t parts = joined.u16 ( 2 );
			bool whole = true;

			for ( int32_t p = 1; p < parts && whole; p++ )
				whole = trimming_kept ( made, joined.u16 ( 2 + p * 2 ) );

			if ( !trimming_step ( made, parts ) )
				return false;

			if ( whole )
				trimming_keep ( made, joined.u16 ( 0 ) );

		}

	}

	return true;

}

void fonts::trimming_glyf ( const trimming& made, stock::list < uint8_t >& glyf, stock::list < uint8_t >& loca ) {

	for ( int32_t glyph = 0; glyph < made.kept.count ( ); glyph++ ) {

		view data;

		builder_u32 ( loca, static_cast < uint32_t > ( glyf.count ( ) ) );

		if ( !made.kept [ glyph ] || !glyf_range ( made.from.glyphs, static_cast < uint32_t > ( glyph ), data ) )
			continue;

		glyf.add ( data.bytes, static_cast < int32_t > ( data.size ) );
		builder_pad ( glyf, 4 );

	}

	builder_u32 ( loca, static_cast < uint32_t > ( glyf.count ( ) ) );

}

bool fonts::trimming_cff ( const trimming& made, stock::list < uint8_t >& out ) {

	const cff_index& from = made.from.charstrings.char_strings;
	int32_t place = static_cast < int32_t > ( from.whole.bytes - made.from.cff.bytes );
	int32_t end = place + static_cast < int32_t > ( from.size );
	int32_t at = 1;

	out.clear ( );
	out.add ( made.from.cff.bytes, static_cast < int32_t > ( made.from.cff.size ) );

	int32_t data = place + static_cast < int32_t > ( from.data_at );

	for ( int32_t glyph = 0; glyph <= from.count; glyph++ ) {

		for ( int32_t k = 0; k < from.offset_size; k++ )
			out [ place + 3 + glyph * from.offset_size + k ] = static_cast < uint8_t > ( at >> ( ( from.offset_size - 1 - k ) * 8 ) );

		if ( glyph == from.count )
			break;

		view code = cff_index_item ( from, glyph );
		bool kept = trimming_kept ( made, static_cast < uint32_t > ( glyph ) ) && !code.empty ( );
		int32_t size = kept ? static_cast < int32_t > ( code.size ) : 1;

		if ( size > end - data - at )
			return false;

		if ( kept )
			stock::bytes_copy ( out.data ( ) + data + at, code.bytes, size );
		else
			out [ data + at ] = TRIMMING_CFF_END;

		at += size;

	}

	stock::bytes_zero ( out.data ( ) + data + at, end - data - at );

	if ( end == out.count ( ) )
		out.cut ( data + at );

	return true;

}

void fonts::trimming_cmap ( const trimming& made, stock::list < uint8_t >& out ) {

	int32_t groups = 0;

	builder_u16 ( out, 0 );
	builder_u16 ( out, 1 );
	builder_u16 ( out, 3 );
	builder_u16 ( out, 10 );
	builder_u32 ( out, 12 );
	builder_u16 ( out, 12 );
	builder_u16 ( out, 0 );
	builder_u32 ( out, 0 );
	builder_u32 ( out, 0 );
	builder_u32 ( out, 0 );

	for ( int32_t i = 0; i < made.codes.count ( ); i++ ) {

		const builder_code& one = made.codes [ i ];

		if ( i > 0 && one.code == made.codes [ i - 1 ].code + 1 && one.glyph == made.codes [ i - 1 ].glyph + 1 ) {

			builder_set_u32 ( out, out.count ( ) - 8, one.code );

			continue;

		}

		builder_u32 ( out, one.code );
		builder_u32 ( out, one.code );
		builder_u32 ( out, one.glyph );
		groups++;

	}

	builder_set_u32 ( out, 16, static_cast < uint32_t > ( out.count ( ) - 12 ) );
	builder_set_u32 ( out, 24, static_cast < uint32_t > ( groups ) );

}

bool fonts::trimming_dropped ( uint32_t name ) {

	const char* dropped [ ] = { "DSIG", "fpgm", "prep", "cvt", "gasp", "hdmx", "LTSH", "VDMX", "PCLT", "EBDT", "EBLC", "EBSC" };

	for ( const char* one : dropped )
		if ( name == tag ( one ) )
			return true;

	return false;

}

bool fonts::trimming_write ( const view& file, const stock::list < trimming_span >& wanted, stock::list < uint8_t >& out ) {

	trimming made;
	stock::list < builder_table > tables;
	stock::list < uint8_t > loca;

	out.clear ( );

	if ( !face_open ( file, 0, made.from ) || ( !made.from.has_cff && made.from.glyphs.glyph_count == 0 ) )
		return false;

	if ( made.from.has_cff && made.from.charstrings.newer ) {

		stock::list < uint8_t > plain;
		stock::text why;

		return styling_write ( file, stock::text ( ), plain, why ) && trimming_write ( view { plain.data ( ), plain.count ( ) }, wanted, out );

	}

	made.kept.fill ( made.from.glyph_count, 0 );
	trimming_keep ( made, 0 );
	trimming_codes ( made, wanted );
	trimming_parts ( made );

	if ( !trimming_swaps ( made ) )
		return false;

	int64_t directory = file.u32 ( 0 ) == tag ( "ttcf" ) ? file.u32 ( 12 ) : 0;
	int32_t count = file.u16 ( directory + 4 );

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t name = file.u32 ( directory + 12 + i * 16 );
		view given = file.part ( file.u32 ( directory + 20 + i * 16 ), file.u32 ( directory + 24 + i * 16 ) );
		bool twice = false;
		builder_table one;

		for ( const builder_table& other : tables )
			twice = twice || other.name == name;

		if ( twice || given.empty ( ) || trimming_dropped ( name ) || !trimming_step ( made, given.size ) )
			continue;

		one.name = name;

		if ( name == tag ( "cmap" ) )
			trimming_cmap ( made, one.bytes );
		else if ( name == tag ( "glyf" ) && !made.from.has_cff )
			trimming_glyf ( made, one.bytes, loca );
		else if ( name == tag ( "CFF" ) && made.from.has_cff && !trimming_cff ( made, one.bytes ) )
			return false;
		else if ( one.bytes.empty ( ) && !( name == tag ( "loca" ) && !made.from.has_cff ) )
			one.bytes.add ( given.bytes, static_cast < int32_t > ( given.size ) );

		if ( name == tag ( "head" ) && !made.from.has_cff )
			builder_set_u16 ( one.bytes, 50, 1 );

		if ( name == tag ( "post" ) && one.bytes.count ( ) >= 32 ) {

			one.bytes.cut ( 32 );
			builder_set_u32 ( one.bytes, 0, 0x00030000u );

		}

		tables.push ( stock::move ( one ) );

	}

	for ( builder_table& one : tables )
		if ( one.name == tag ( "loca" ) && !made.from.has_cff )
			one.bytes = loca;
		else if ( one.name == tag ( "head" ) )
			builder_set_u32 ( one.bytes, 8, 0 );

	builder_file ( tables, made.from.has_cff, out );

	return true;

}