#include "fonts/web/glyphs/glyphs.h"
#include "fonts/writing/builder/builder.h"
#include "stock/essentials/basics/basics.h"

uint32_t fonts::web_stream::u8 ( ) {

	cut = cut || !from.holds ( at, 1 );

	return from.u8 ( at++ );

}

uint32_t fonts::web_stream::u16 ( ) {

	uint32_t high = u8 ( );

	return high << 8 | u8 ( );

}

uint32_t fonts::web_stream::u32 ( ) {

	uint32_t high = u16 ( );

	return high << 16 | u16 ( );

}

uint32_t fonts::web_stream::few ( ) {

	uint32_t value = u8 ( );

	switch ( value ) {

		case 253: return u16 ( );
		case 254: return u8 ( ) + 506;
		case 255: return u8 ( ) + 253;
		default: return value;

	}

}

uint32_t fonts::web_stream::packed ( ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < 5; i++ ) {

		uint32_t next = u8 ( );

		if ( ( i == 0 && next == 0x80 ) || value >> 25 != 0 )
			break;

		value = value << 7 | ( next & 127 );

		if ( next < 128 )
			return value;

	}

	cut = true;

	return 0;

}

fonts::view fonts::web_stream::take ( int64_t amount ) {

	view made = from.part ( at, amount );

	cut = cut || !from.holds ( at, amount );
	at += amount;

	return made;

}

void fonts::web_point_read ( web_glyphs& made, web_point& at ) {

	int32_t flag = static_cast < int32_t > ( made.flags.u8 ( ) );
	int32_t kind = flag & 127;
	int32_t one = static_cast < int32_t > ( made.points.u8 ( ) );
	int32_t dx = 0;
	int32_t dy = 0;

	if ( kind < 10 ) {

		dy = ( ( kind & 14 ) << 7 ) + one;

	} else if ( kind < 20 ) {

		dx = ( ( ( kind - 10 ) & 14 ) << 7 ) + one;

	} else if ( kind < 84 ) {

		dx = 1 + ( ( kind - 20 ) & 0x30 ) + ( one >> 4 );
		dy = 1 + ( ( ( kind - 20 ) & 0x0C ) << 2 ) + ( one & 15 );

	} else if ( kind < 120 ) {

		dx = 1 + ( ( kind - 84 ) / 12 << 8 ) + one;
		dy = 1 + ( ( ( kind - 84 ) % 12 ) >> 2 << 8 ) + static_cast < int32_t > ( made.points.u8 ( ) );

	} else if ( kind < 124 ) {

		int32_t two = static_cast < int32_t > ( made.points.u8 ( ) );

		dx = ( one << 4 ) + ( two >> 4 );
		dy = ( ( two & 15 ) << 8 ) + static_cast < int32_t > ( made.points.u8 ( ) );

	} else {

		dx = ( one << 8 ) + static_cast < int32_t > ( made.points.u8 ( ) );
		dy = static_cast < int32_t > ( made.points.u16 ( ) );

	}

	bool right = ( flag & 1 ) != 0;
	bool up = kind < 10 ? right : ( flag & 2 ) != 0;

	at.on = flag < 128;
	at.x = static_cast < int16_t > ( at.x + ( right ? dx : -dx ) );
	at.y = static_cast < int16_t > ( at.y + ( up ? dy : -dy ) );

}

bool fonts::web_glyph_box ( web_glyphs& made, int32_t glyph ) {

	if ( ( made.boxed.u8 ( glyph >> 3 ) & ( 0x80 >> ( glyph & 7 ) ) ) != 0 ) {

		view box = made.boxes.take ( 8 );

		made.lefts [ glyph ] = box.i16 ( 0 );
		made.glyf.add ( box.bytes, static_cast < int32_t > ( box.size ) );

		return !made.boxes.cut;

	}

	if ( made.outline.empty ( ) )
		return false;

	web_point least = made.outline [ 0 ];
	web_point most = least;

	for ( const web_point& each : made.outline ) {

		least.x = stock::min ( least.x, each.x );
		least.y = stock::min ( least.y, each.y );
		most.x = stock::max ( most.x, each.x );
		most.y = stock::max ( most.y, each.y );

	}

	made.lefts [ glyph ] = least.x;
	builder_u16 ( made.glyf, static_cast < uint32_t > ( least.x ) & 0xFFFF );
	builder_u16 ( made.glyf, static_cast < uint32_t > ( least.y ) & 0xFFFF );
	builder_u16 ( made.glyf, static_cast < uint32_t > ( most.x ) & 0xFFFF );
	builder_u16 ( made.glyf, static_cast < uint32_t > ( most.y ) & 0xFFFF );

	return true;

}

bool fonts::web_glyph_parts ( web_glyphs& made ) {

	bool taught = false;

	for ( uint32_t flags = WEB_PART_MORE; ( flags & WEB_PART_MORE ) != 0; ) {

		flags = made.parts.u16 ( );

		view rest = made.parts.take ( 2 + ( ( flags & WEB_PART_WORDS ) != 0 ? 4 : 2 ) + ( ( flags & WEB_PART_SCALE ) != 0 ? 2 : ( flags & WEB_PART_SCALES ) != 0 ? 4 : ( flags & WEB_PART_TURN ) != 0 ? 8 : 0 ) );

		if ( made.parts.cut )
			return false;

		taught = taught || ( flags & WEB_PART_TAUGHT ) != 0;
		builder_u16 ( made.glyf, flags );
		made.glyf.add ( rest.bytes, static_cast < int32_t > ( rest.size ) );

	}

	if ( !taught )
		return true;

	uint32_t amount = made.points.few ( );
	view words = made.taught.take ( amount );

	builder_u16 ( made.glyf, amount );
	made.glyf.add ( words.bytes, static_cast < int32_t > ( words.size ) );

	return !made.points.cut && !made.taught.cut;

}

void fonts::web_glyph_points ( web_glyphs& made, bool overlaps ) {

	web_point before;

	for ( const web_point& each : made.outline ) {

		int32_t dx = each.x - before.x;
		int32_t dy = each.y - before.y;
		int32_t flag = each.on ? 1 : 0;

		flag |= &each == made.outline.data ( ) && overlaps ? 0x40 : 0;
		flag |= dx == 0 ? 0x10 : dx > -256 && dx < 256 ? dx > 0 ? 0x12 : 0x02 : 0;
		flag |= dy == 0 ? 0x20 : dy > -256 && dy < 256 ? dy > 0 ? 0x24 : 0x04 : 0;
		made.glyf.push ( static_cast < uint8_t > ( flag ) );
		before = each;

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t last = 0;

		for ( const web_point& each : made.outline ) {

			int32_t now = side == 0 ? each.x : each.y;
			int32_t step = now - last;

			last = now;

			if ( step > -256 && step < 256 && step != 0 )
				made.glyf.push ( static_cast < uint8_t > ( step > 0 ? step : -step ) );
			else if ( step != 0 )
				builder_u16 ( made.glyf, static_cast < uint32_t > ( step ) & 0xFFFF );

		}

	}

}

bool fonts::web_glyph_shape ( web_glyphs& made, int32_t glyph, int32_t contours ) {

	int32_t points = 0;
	int32_t ends = made.glyf.count ( ) + 10;
	stock::list < uint16_t > last;

	made.outline.clear ( );

	for ( int32_t i = 0; i < contours; i++ ) {

		points += static_cast < int32_t > ( made.counts.few ( ) );

		if ( made.counts.cut || points < 1 || points > WEB_GLYPH_POINTS_MOST )
			return false;

		last.push ( static_cast < uint16_t > ( points - 1 ) );

	}

	web_point at;

	for ( int32_t i = 0; i < points && !made.flags.cut && !made.points.cut; i++ ) {

		web_point_read ( made, at );
		made.outline.push ( at );

	}

	uint32_t amount = made.points.few ( );
	view words = made.taught.take ( amount );

	if ( made.flags.cut || made.points.cut || made.taught.cut )
		return false;

	builder_u16 ( made.glyf, static_cast < uint32_t > ( contours ) );

	if ( !web_glyph_box ( made, glyph ) || made.glyf.count ( ) != ends )
		return false;

	for ( uint16_t end : last )
		builder_u16 ( made.glyf, end );

	builder_u16 ( made.glyf, amount );
	made.glyf.add ( words.bytes, static_cast < int32_t > ( words.size ) );
	web_glyph_points ( made, ( made.overlapping.u8 ( glyph >> 3 ) & ( 0x80 >> ( glyph & 7 ) ) ) != 0 );

	return true;

}

bool fonts::web_glyphs_read ( const view& from, web_glyphs& made ) {

	int32_t options = from.u16 ( 2 );
	int64_t at = 8 + WEB_GLYPH_STREAMS * 4;
	web_stream* streams [ WEB_GLYPH_STREAMS ] = { &made.contours, &made.counts, &made.flags, &made.points, &made.parts, &made.boxes, &made.taught };

	made.count = from.u16 ( 4 );

	if ( !from.holds ( 0, at ) )
		return false;

	for ( int32_t i = 0; i < WEB_GLYPH_STREAMS; i++ ) {

		int64_t size = from.u32 ( 8 + i * 4 );

		if ( !from.holds ( at, size ) )
			return false;

		streams [ i ]->from = from.part ( at, size );
		at += size;

	}

	made.boxed = made.boxes.take ( ( made.count + 31 ) / 32 * 4 );

	if ( ( options & 1 ) != 0 )
		made.overlapping = from.part ( at, ( made.count + 7 ) / 8 );

	made.lefts.fill ( made.count, 0 );

	for ( int32_t i = 0; i < made.count; i++ ) {

		int32_t contours = static_cast < int16_t > ( made.contours.u16 ( ) );
		bool fine = contours >= -1;

		builder_u32 ( made.loca, static_cast < uint32_t > ( made.glyf.count ( ) ) );

		if ( contours > 0 )
			fine = web_glyph_shape ( made, i, contours );

		if ( contours == -1 ) {

			made.outline.clear ( );
			builder_u16 ( made.glyf, 0xFFFF );
			fine = web_glyph_box ( made, i ) && web_glyph_parts ( made );

		}

		if ( !fine || made.contours.cut || made.boxes.cut )
			return false;

		builder_pad ( made.glyf, 4 );

	}

	builder_u32 ( made.loca, static_cast < uint32_t > ( made.glyf.count ( ) ) );

	return true;

}

bool fonts::web_widths_read ( const view& from, const stock::list < int32_t >& lefts, int32_t wide, stock::list < uint8_t >& out ) {

	web_stream stream;

	stream.from = from;

	uint32_t flags = stream.u8 ( );

	if ( ( flags & 3 ) == 0 || flags > 3 || wide < 1 || wide > lefts.count ( ) )
		return false;

	view widths = stream.take ( wide * 2 );
	view near = ( flags & 1 ) == 0 ? stream.take ( wide * 2 ) : view ( );
	view rest = ( flags & 2 ) == 0 ? stream.take ( ( lefts.count ( ) - wide ) * 2 ) : view ( );

	if ( stream.cut )
		return false;

	for ( int32_t i = 0; i < lefts.count ( ); i++ ) {

		uint32_t left = static_cast < uint32_t > ( lefts [ i ] ) & 0xFFFF;

		if ( i < wide )
			builder_u16 ( out, widths.u16 ( i * 2 ) );

		if ( i < wide )
			builder_u16 ( out, ( flags & 1 ) != 0 ? left : near.u16 ( i * 2 ) );
		else
			builder_u16 ( out, ( flags & 2 ) != 0 ? left : rest.u16 ( ( i - wide ) * 2 ) );

	}

	return true;

}