#include "image/pict_shapes/pict_shapes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

int32_t image::pict_box::wide ( ) const {

	return right - left;

}

int32_t image::pict_box::high ( ) const {

	return bottom - top;

}

image::pict_pen::pict_pen ( ) {

	stock::bytes_fill ( drawn.bits, 255, PICT_PATTERN );
	stock::bytes_fill ( filled.bits, 255, PICT_PATTERN );

}

bool image::pict_region_read ( const uint8_t* from, int64_t size, pict_region& out ) {

	stock::list < int32_t > now;
	stock::list < int32_t > next;
	stock::list < int32_t > turns;
	int64_t at = 8;

	out = pict_region ( );

	if ( size < 8 )
		return false;

	out.box.top = static_cast < int16_t > ( stock::read_be16 ( from ) );
	out.box.left = static_cast < int16_t > ( stock::read_be16 ( from + 2 ) );
	out.box.bottom = static_cast < int16_t > ( stock::read_be16 ( from + 4 ) );
	out.box.right = static_cast < int16_t > ( stock::read_be16 ( from + 6 ) );

	while ( at + 2 <= size ) {

		int32_t top = static_cast < int16_t > ( stock::read_be16 ( from + at ) );
		int32_t place = 0;

		at += 2;

		if ( top == PICT_REGION_END )
			return true;

		if ( !out.bands.empty ( ) && top <= out.bands.back ( ).top )
			return false;

		turns.clear ( );

		for ( ; ; at += 2 ) {

			if ( at + 2 > size )
				return false;

			int32_t x = static_cast < int16_t > ( stock::read_be16 ( from + at ) );

			if ( x == PICT_REGION_END )
				break;

			if ( !turns.empty ( ) && x <= turns.back ( ) )
				return false;

			turns.push ( x );

		}

		at += 2;
		next.clear ( );

		for ( int32_t x : now ) {

			while ( place < turns.count ( ) && turns [ place ] < x )
				next.push ( turns [ place++ ] );

			if ( place < turns.count ( ) && turns [ place ] == x )
				place++;
			else
				next.push ( x );

		}

		while ( place < turns.count ( ) )
			next.push ( turns [ place++ ] );

		if ( out.edges.count ( ) + next.count ( ) > PICT_REGION_EDGES_MOST )
			return false;

		out.bands.push ( pict_band { top, out.edges.count ( ), next.count ( ) } );
		out.edges.add ( next.data ( ), next.count ( ) );
		stock::swap ( now, next );

	}

	return out.bands.empty ( );

}

bool image::pict_region::has ( double x, double y ) const {

	int32_t low = 0;
	int32_t high = bands.count ( );

	if ( x < box.left || x >= box.right || y < box.top || y >= box.bottom )
		return false;

	if ( bands.empty ( ) )
		return true;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( bands [ middle ].top <= y )
			low = middle + 1;
		else
			high = middle;

	}

	if ( low == 0 )
		return false;

	const pict_band& band = bands [ low - 1 ];

	low = 0;
	high = band.count;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( edges [ band.first + middle ] <= x )
			low = middle + 1;
		else
			high = middle;

	}

	return ( low & 1 ) != 0;

}

const image::pict_box& image::pict_shape::room ( ) const {

	return kind == pict_kind::REGION ? region.box : kind == pict_kind::POLYGON ? outline : box;

}

image::pict_shape image::pict_shape::inset ( int32_t wide, int32_t high ) const {

	pict_shape made = *this;

	made.box.left += wide;
	made.box.right -= wide;
	made.box.top += high;
	made.box.bottom -= high;
	made.oval_wide = stock::max ( oval_wide - wide * 2, 0 );
	made.oval_high = stock::max ( oval_high - high * 2, 0 );

	return made;

}

bool image::pict_shape::has ( double x, double y ) const {

	const pict_box& held = room ( );

	if ( x < held.left || x >= held.right || y < held.top || y >= held.bottom )
		return false;

	if ( kind == pict_kind::REGION )
		return region.has ( x, y );

	if ( kind == pict_kind::POLYGON )
		return has_inside ( x, y );

	if ( kind == pict_kind::ROUND )
		return has_corner ( x, y );

	if ( kind == pict_kind::OVAL )
		return has_oval ( x, y );

	return kind != pict_kind::ARC || ( has_oval ( x, y ) && has_turn ( x, y ) );

}

bool image::pict_shape::has_corner ( double x, double y ) const {

	double across = stock::min ( oval_wide, box.wide ( ) ) * 0.5;
	double down = stock::min ( oval_high, box.high ( ) ) * 0.5;
	double u = stock::max ( box.left + across - x, x - box.right + across );
	double v = stock::max ( box.top + down - y, y - box.bottom + down );

	if ( u <= 0.0 || v <= 0.0 )
		return true;

	return u * u / ( across * across ) + v * v / ( down * down ) <= 1.0;

}

bool image::pict_shape::has_oval ( double x, double y ) const {

	double u = ( x - box.left ) * 2.0 / box.wide ( ) - 1.0;
	double v = ( y - box.top ) * 2.0 / box.high ( ) - 1.0;

	return u * u + v * v <= 1.0;

}

bool image::pict_shape::has_turn ( double x, double y ) const {

	double u = ( x - box.left ) * 2.0 / box.wide ( ) - 1.0;
	double v = ( y - box.top ) * 2.0 / box.high ( ) - 1.0;
	double angle = stock::atan2 ( u, -v ) * 57.29577951308232 - ( turn < 0 ? start + turn : start );

	angle -= stock::floor ( angle / 360.0 ) * 360.0;

	return angle <= stock::abs ( turn );

}

bool image::pict_shape::has_inside ( double x, double y ) const {

	int32_t count = points.count ( ) / 2;
	bool inside = false;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t k = i == 0 ? count - 1 : i - 1;
		double top = points [ i * 2 ];
		double before = points [ k * 2 ];

		if ( ( top > y ) != ( before > y ) && x < points [ i * 2 + 1 ] + ( y - top ) * ( points [ k * 2 + 1 ] - points [ i * 2 + 1 ] ) / ( before - top ) )
			inside = !inside;

	}

	return inside;

}

bool image::pict_shape::has_line ( double x, double y, const pict_pen& pen ) const {

	double across = box.right - box.left;
	double down = box.bottom - box.top;
	bool flat = stock::abs ( across ) >= stock::abs ( down );
	double length = flat ? across : down;
	double along = flat ? x - pen.wide * 0.5 - box.left : y - pen.high * 0.5 - box.top;
	double share = length == 0.0 ? 0.0 : stock::clamp ( along / length, 0.0, 1.0 );
	double left = stock::min ( box.left, box.right );
	double top = stock::min ( box.top, box.bottom );

	if ( flat )
		return x >= left && x < left + stock::abs ( across ) + pen.wide && y >= box.top + down * share && y < box.top + down * share + pen.high;

	return y >= top && y < top + stock::abs ( down ) + pen.high && x >= box.left + across * share && x < box.left + across * share + pen.wide;

}

void image::pict_color_old ( int32_t number, uint8_t out [ 3 ] ) {

	const int32_t numbers [ PICT_COLORS_OLD ] = { 33, 30, 205, 341, 409, 273, 137, 69 };
	const uint8_t colors [ PICT_COLORS_OLD ] [ 3 ] = { { 0, 0, 0 }, { 255, 255, 255 }, { 221, 8, 6 }, { 0, 100, 17 }, { 0, 0, 212 }, { 2, 171, 234 }, { 242, 8, 132 }, { 252, 243, 5 } };

	for ( int32_t i = 0; i < PICT_COLORS_OLD; i++ )
		if ( numbers [ i ] == number )
			stock::bytes_copy ( out, colors [ i ], 3 );

}

void image::pict_ink ( const pict_pen& pen, const pict_pattern& pattern, pict_mode mode, bool turned, int32_t x, int32_t y, uint8_t* pixel ) {

	bool tiled = pattern.wide > 0;
	bool set = tiled || ( ( pattern.bits [ y & 7 ] >> ( 7 - ( x & 7 ) ) & 1 ) != 0 ) != turned;
	const uint8_t* color = set ? pen.front : pen.back;

	if ( tiled ) {

		int32_t u = x % pattern.wide;
		int32_t v = y % pattern.high;

		color = pattern.colors.data ( ) + ( ( v < 0 ? v + pattern.high : v ) * pattern.wide + ( u < 0 ? u + pattern.wide : u ) ) * 3;

	}

	if ( mode != pict_mode::COPY && !set )
		return;

	for ( int32_t k = 0; k < 3; k++ )
		pixel [ k ] = mode == pict_mode::INVERT ? static_cast < uint8_t > ( 255 - pixel [ k ] ) : mode == pict_mode::CLEAR ? pen.back [ k ] : color [ k ];

	pixel [ 3 ] = 255;

}

int64_t image::pict_paint_outline ( picture& work, const pict_box& frame, const pict_pen& pen, const pict_shape& shape, int64_t room ) {

	int64_t drawn = 0;
	pict_shape line;

	line.kind = pict_kind::LINE;

	for ( int32_t i = 2; i + 1 < shape.points.count ( ) && drawn <= room; i += 2 ) {

		line.box = pict_box { shape.points [ i - 2 ], shape.points [ i - 1 ], shape.points [ i ], shape.points [ i + 1 ] };
		drawn += pict_paint ( work, frame, pen, line, pict_verb::PAINT, room - drawn );

	}

	return drawn;

}

int64_t image::pict_paint ( picture& work, const pict_box& frame, const pict_pen& pen, const pict_shape& shape, pict_verb verb, int64_t room ) {

	bool line = shape.kind == pict_kind::LINE;
	bool region = shape.kind == pict_kind::REGION;
	bool edge = verb == pict_verb::FRAME && !line;
	bool inked = verb == pict_verb::FRAME || verb == pict_verb::PAINT;
	const pict_box& box = shape.room ( );
	pict_pen plain;
	const pict_pattern& pattern = verb == pict_verb::ERASE ? pen.behind : verb == pict_verb::FILL ? pen.filled : verb == pict_verb::INVERT ? plain.drawn : pen.drawn;
	pict_mode mode = verb == pict_verb::INVERT ? pict_mode::INVERT : inked && pen.mode < 32 ? static_cast < pict_mode > ( pen.mode & 3 ) : pict_mode::COPY;
	bool turned = inked && pen.mode < 32 && ( pen.mode & 4 ) != 0;

	if ( verb == pict_verb::FRAME && shape.kind == pict_kind::POLYGON )
		return pict_paint_outline ( work, frame, pen, shape, room );

	if ( ( line || edge ) && ( pen.wide <= 0 || pen.high <= 0 ) )
		return 0;

	double across = static_cast < double > ( work.width ) / frame.wide ( );
	double down = static_cast < double > ( work.height ) / frame.high ( );
	double right = stock::max ( box.left, box.right ) + ( line ? pen.wide : 0 ) - frame.left;
	double bottom = stock::max ( box.top, box.bottom ) + ( line ? pen.high : 0 ) - frame.top;
	int32_t first_u = static_cast < int32_t > ( stock::clamp ( ( stock::min ( box.left, box.right ) - frame.left ) * across - 1.0, 0.0, static_cast < double > ( work.width ) ) );
	int32_t first_v = static_cast < int32_t > ( stock::clamp ( ( stock::min ( box.top, box.bottom ) - frame.top ) * down - 1.0, 0.0, static_cast < double > ( work.height ) ) );
	int32_t last_u = static_cast < int32_t > ( stock::clamp ( right * across + 1.0, 0.0, static_cast < double > ( work.width ) ) );
	int32_t last_v = static_cast < int32_t > ( stock::clamp ( bottom * down + 1.0, 0.0, static_cast < double > ( work.height ) ) );
	int64_t drawn = static_cast < int64_t > ( last_u - first_u ) * ( last_v - first_v ) * ( 4 + ( shape.kind == pict_kind::POLYGON ? shape.points.count ( ) : 0 ) ) + 64;
	pict_shape inner = edge && !region ? shape.inset ( pen.wide, pen.high ) : pict_shape ( );

	if ( drawn > room )
		return drawn;

	for ( int32_t v = first_v; v < last_v; v++ ) {

		double y = frame.top + ( v + 0.5 ) / down;

		for ( int32_t u = first_u; u < last_u; u++ ) {

			double x = frame.left + ( u + 0.5 ) / across;

			if ( !( line ? shape.has_line ( x, y, pen ) : shape.has ( x, y ) ) )
				continue;

			if ( edge && ( region ? shape.has ( x - pen.wide, y ) && shape.has ( x + pen.wide, y ) && shape.has ( x, y - pen.high ) && shape.has ( x, y + pen.high ) : shape.kind == pict_kind::ARC ? inner.box.wide ( ) > 0 && inner.box.high ( ) > 0 && inner.has_oval ( x, y ) : inner.has ( x, y ) ) )
				continue;

			if ( pen.clipped && !pen.clip.has ( x, y ) )
				continue;

			pict_ink ( pen, pattern, mode, turned, static_cast < int32_t > ( stock::floor ( x ) ), static_cast < int32_t > ( stock::floor ( y ) ), work.row ( v ) + u * 4 );

		}

	}

	return drawn;

}