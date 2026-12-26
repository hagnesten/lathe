#include "fonts/file/tints/tints.h"
#include "stock/essentials/basics/basics.h"

bool fonts::tints_any ( const face& font ) {

	return !font.colr.empty ( ) || !font.sbix.empty ( ) || !font.cbdt.empty ( );

}

fonts::tint_kind fonts::tints_kind ( const face& font, uint32_t glyph ) {

	tint_picture found;

	if ( !font.colr.empty ( ) && tints_paint ( font, glyph ) != 0 )
		return tint_kind::PAINTS;

	if ( !font.colr.empty ( ) && tints_record ( font, glyph ) != 0 )
		return tint_kind::LAYERS;

	return ( !font.sbix.empty ( ) || !font.cbdt.empty ( ) ) && tints_picture ( font, glyph, 0.0f, found ) ? tint_kind::PICTURE : tint_kind::NONE;

}

int64_t fonts::tints_paint ( const face& font, uint32_t glyph ) {

	int64_t list = font.colr.u16 ( 0 ) >= 1 ? font.colr.u32 ( 14 ) : 0;
	int64_t low = 0;
	int64_t high = list != 0 ? font.colr.u32 ( list ) : 0;

	if ( !font.colr.holds ( list + 4, high * 6 ) )
		return 0;

	while ( low < high ) {

		int64_t middle = ( low + high ) / 2;
		int64_t at = list + 4 + middle * 6;
		uint32_t here = font.colr.u16 ( at );

		if ( here == glyph )
			return list + font.colr.u32 ( at + 2 );

		if ( here < glyph )
			low = middle + 1;
		else
			high = middle;

	}

	return 0;

}

int64_t fonts::tints_record ( const face& font, uint32_t glyph ) {

	int64_t list = font.colr.u32 ( 4 );
	int64_t low = 0;
	int64_t high = list != 0 ? font.colr.u16 ( 2 ) : 0;

	while ( low < high ) {

		int64_t middle = ( low + high ) / 2;
		int64_t at = list + middle * 6;
		uint32_t here = font.colr.u16 ( at );

		if ( here == glyph )
			return at;

		if ( here < glyph )
			low = middle + 1;
		else
			high = middle;

	}

	return 0;

}

int32_t fonts::tints_strikes ( const face& font ) {

	uint32_t count = !font.sbix.empty ( ) ? font.sbix.u32 ( 4 ) : font.cblc.u32 ( 4 );

	return static_cast < int32_t > ( stock::min ( count, static_cast < uint32_t > ( TINTS_STRIKES_MOST ) ) );

}

bool fonts::tints_strike_picture ( const face& font, int32_t strike, uint32_t glyph, tint_picture& out ) {

	out = tint_picture ( );

	if ( !font.sbix.empty ( ) )
		return tints_apple_picture ( font.sbix.rest ( font.sbix.u32 ( 8 + static_cast < int64_t > ( strike ) * 4 ) ), font.glyph_count, glyph, out );

	return tints_google_picture ( font, strike, glyph, out );

}

bool fonts::tints_apple_picture ( const view& strike, int32_t glyphs, uint32_t glyph, tint_picture& out ) {

	for ( int32_t i = 0; i < TINTS_FOLLOWS_MOST && glyph < static_cast < uint32_t > ( glyphs ); i++ ) {

		int64_t from = strike.u32 ( 4 + static_cast < int64_t > ( glyph ) * 4 );
		int64_t to = strike.u32 ( 8 + static_cast < int64_t > ( glyph ) * 4 );
		view data = to - from > 8 ? strike.part ( from, to - from ) : view ( );

		if ( data.empty ( ) )
			return false;

		if ( data.u32 ( 4 ) == tag ( "dupe" ) ) {

			glyph = data.u16 ( 8 );

			continue;

		}

		out.bytes = data.rest ( 8 );
		out.per_em = static_cast < float > ( strike.u16 ( 0 ) );
		out.left = data.i16 ( 0 );
		out.up = data.i16 ( 2 );
		out.from_bottom = true;

		return out.per_em > 0.0f && ( data.u32 ( 4 ) == tag ( "png" ) || data.u32 ( 4 ) == tag ( "jpg" ) );

	}

	return false;

}

bool fonts::tints_google_picture ( const face& font, int32_t strike, uint32_t glyph, tint_picture& out ) {

	int64_t size = 8 + static_cast < int64_t > ( strike ) * TINTS_STRIKE_BYTES;
	int64_t groups = font.cblc.u32 ( size );
	uint32_t count = stock::min ( font.cblc.u32 ( size + 8 ), static_cast < uint32_t > ( TINTS_GROUPS_MOST ) );

	for ( uint32_t i = 0; i < count && font.cblc.holds ( groups + i * 8ll, 8 ); i++ ) {

		uint32_t first = font.cblc.u16 ( groups + i * 8ll );
		uint32_t last = font.cblc.u16 ( groups + i * 8ll + 2 );

		if ( glyph < first || glyph > last )
			continue;

		view head = font.cblc.rest ( groups + font.cblc.u32 ( groups + i * 8ll + 4 ) );
		int32_t form = head.u16 ( 0 );
		int32_t packed = head.u16 ( 2 );
		int64_t base = head.u32 ( 4 );
		int64_t place = glyph - first;
		int64_t from = -1;
		int64_t to = -1;
		view metrics;

		if ( form == 1 && head.holds ( 8 + place * 4, 8 ) ) {

			from = head.u32 ( 8 + place * 4 );
			to = head.u32 ( 12 + place * 4 );

		} else if ( form == 3 && head.holds ( 8 + place * 2, 4 ) ) {

			from = head.u16 ( 8 + place * 2 );
			to = head.u16 ( 10 + place * 2 );

		} else if ( form == 2 ) {

			from = place * head.u32 ( 8 );
			to = from + head.u32 ( 8 );
			metrics = head.rest ( 12 );

		} else if ( form == 4 || form == 5 ) {

			int64_t list = form == 4 ? 12 : 24;
			int64_t step = form == 4 ? 4 : 2;
			int64_t held = head.u32 ( form == 4 ? 8 : 20 );

			for ( int64_t k = 0; k < held && head.holds ( list + k * step, step ) && from < 0; k++ ) {

				if ( head.u16 ( list + k * step ) != glyph )
					continue;

				from = form == 4 ? head.u16 ( list + k * step + 2 ) : k * head.u32 ( 8 );
				to = form == 4 ? head.u16 ( list + k * step + 6 ) : from + head.u32 ( 8 );

			}

			metrics = form == 5 ? head.rest ( 12 ) : view ( );

		}

		view data = from >= 0 && to > from ? font.cbdt.part ( base + from, to - from ) : view ( );
		int64_t before = packed == 17 ? 5 : packed == 18 ? 8 : 0;

		if ( data.empty ( ) || packed < 17 || packed > 19 )
			return false;

		metrics = packed == 19 ? metrics : data;
		out.bytes = data.part ( before + 4, data.u32 ( before ) );
		out.per_em = static_cast < float > ( font.cblc.u8 ( size + 45 ) );
		out.left = metrics.i8 ( 2 );
		out.up = metrics.i8 ( 3 );
		out.advance = metrics.u8 ( 4 );

		return out.per_em > 0.0f && !out.bytes.empty ( );

	}

	return false;

}

bool fonts::tints_picture ( const face& font, uint32_t glyph, float pixels_per_em, tint_picture& out ) {

	int32_t strikes = tints_strikes ( font );
	bool any = false;

	for ( int32_t i = 0; i < strikes; i++ ) {

		tint_picture one;

		if ( !tints_strike_picture ( font, i, glyph, one ) )
			continue;

		bool nearer = out.per_em < pixels_per_em ? one.per_em > out.per_em : one.per_em >= pixels_per_em && one.per_em < out.per_em;

		if ( !any || nearer )
			out = one;

		any = true;

	}

	return any;

}

void fonts::tints_color ( const face& font, uint32_t index, const float* ink, float* out ) {

	const view& table = font.cpal;
	int64_t at = table.u32 ( 8 ) + ( static_cast < int64_t > ( table.u16 ( 12 ) ) + index ) * 4;
	bool known = index != TINTS_TEXT && index < table.u16 ( 2 ) && table.holds ( at, 4 );

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = known ? static_cast < float > ( table.u8 ( at + 2 - i ) ) / 255.0f : ink [ i ];

	out [ 3 ] = known ? static_cast < float > ( table.u8 ( at + 3 ) ) / 255.0f : 1.0f;

}

fonts::tint_paint fonts::tints_paint_kind ( int32_t form ) {

	if ( form == 1 || form == 10 || form == 11 || form == 32 )
		return static_cast < tint_paint > ( form );

	return static_cast < tint_paint > ( form >= 2 && form < 32 ? form & ~1 : 0 );

}

void fonts::tints_walk ( const face& font, int64_t at, int32_t depth, stock::list < uint32_t >& out ) {

	const view& table = font.colr;
	int32_t form = table.u8 ( at );
	tint_paint kind = tints_paint_kind ( form );

	if ( depth > TINTS_DEPTH_MOST || out.count ( ) >= TINTS_PARTS_MOST || form < 1 || form > 32 )
		return;

	if ( kind == tint_paint::LAYERS ) {

		int64_t list = table.u32 ( 18 );
		int64_t first = table.u32 ( at + 2 );

		for ( int32_t i = 0; i < table.u8 ( at + 1 ) && list != 0 && first + i < table.u32 ( list ); i++ )
			tints_walk ( font, list + table.u32 ( list + 4 + ( first + i ) * 4 ), depth + 1, out );

	} else if ( kind == tint_paint::LETTER ) {

		uint32_t glyph = table.u16 ( at + 1 );
		int64_t paint = tints_paint ( font, glyph );

		out.push ( glyph );

		if ( paint != 0 )
			tints_walk ( font, paint, depth + 1, out );

	} else if ( kind >= tint_paint::GLYPH ) {

		if ( kind == tint_paint::GLYPH )
			out.push ( table.u16 ( at + 4 ) );

		if ( kind == tint_paint::MIX )
			tints_walk ( font, at + table.u24 ( at + 5 ), depth + 1, out );

		tints_walk ( font, at + table.u24 ( at + 1 ), depth + 1, out );

	}

}

void fonts::tints_parts ( const face& font, uint32_t glyph, stock::list < uint32_t >& out ) {

	int64_t paint = font.colr.empty ( ) ? 0 : tints_paint ( font, glyph );
	int64_t record = font.colr.empty ( ) ? 0 : tints_record ( font, glyph );

	if ( paint != 0 )
		tints_walk ( font, paint, 0, out );

	for ( int32_t i = 0; record != 0 && i < font.colr.u16 ( record + 4 ); i++ )
		out.push ( font.colr.u16 ( font.colr.u32 ( 8 ) + ( static_cast < int64_t > ( font.colr.u16 ( record + 2 ) ) + i ) * 4 ) );

}