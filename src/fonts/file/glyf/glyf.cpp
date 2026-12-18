#include "fonts/file/glyf/glyf.h"

bool fonts::glyf_range ( const glyf_source& source, uint32_t glyph, view& out ) {

	out = view ( );

	if ( glyph >= static_cast < uint32_t > ( source.glyph_count ) )
		return false;

	int64_t start = 0;
	int64_t end = 0;

	if ( source.long_offsets ) {

		if ( !source.loca.holds ( static_cast < int64_t > ( glyph ) * 4, 8 ) )
			return false;

		start = source.loca.u32 ( static_cast < int64_t > ( glyph ) * 4 );
		end = source.loca.u32 ( static_cast < int64_t > ( glyph ) * 4 + 4 );

	} else {

		if ( !source.loca.holds ( static_cast < int64_t > ( glyph ) * 2, 4 ) )
			return false;

		start = static_cast < int64_t > ( source.loca.u16 ( static_cast < int64_t > ( glyph ) * 2 ) ) * 2;
		end = static_cast < int64_t > ( source.loca.u16 ( static_cast < int64_t > ( glyph ) * 2 + 2 ) ) * 2;

	}

	if ( start > end || end > source.glyf.size )
		return false;

	if ( start < end )
		out = source.glyf.part ( start, end - start );

	return true;

}

bool fonts::glyf_box ( const glyf_source& source, uint32_t glyph, int32_t* box ) {

	view data;

	box [ 0 ] = 0;
	box [ 1 ] = 0;
	box [ 2 ] = 0;
	box [ 3 ] = 0;

	if ( !glyf_range ( source, glyph, data ) || !data.holds ( 0, 10 ) )
		return false;

	box [ 0 ] = data.i16 ( 2 );
	box [ 1 ] = data.i16 ( 4 );
	box [ 2 ] = data.i16 ( 6 );
	box [ 3 ] = data.i16 ( 8 );

	return true;

}

bool fonts::glyf_simple ( const view& data, glyf_shape& into ) {

	int32_t contours = data.i16 ( 0 );
	int32_t base = into.points.count ( );

	if ( contours <= 0 )
		return contours == 0;

	if ( !data.holds ( 10, static_cast < int64_t > ( contours ) * 2 + 2 ) )
		return false;

	int32_t last = -1;

	for ( int32_t i = 0; i < contours; i++ ) {

		int32_t end = data.u16 ( 10 + i * 2 );

		if ( end <= last )
			return false;

		last = end;

	}

	int32_t count = last + 1;

	if ( base + count > GLYF_POINTS_MOST )
		return false;

	int64_t at = 12 + static_cast < int64_t > ( contours ) * 2;

	at += data.u16 ( at - 2 );

	stock::list < uint8_t > flags;

	flags.reserve ( count );

	while ( flags.count ( ) < count ) {

		if ( !data.holds ( at, 1 ) )
			return false;

		uint8_t flag = data.u8 ( at++ );
		int32_t times = 1;

		if ( flag & GLYF_REPEAT ) {

			if ( !data.holds ( at, 1 ) )
				return false;

			times += data.u8 ( at++ );

		}

		for ( int32_t i = 0; i < times && flags.count ( ) < count; i++ )
			flags.push ( flag );

	}

	into.points.resize ( base + count );

	int32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t flag = flags [ i ];

		if ( flag & GLYF_X_SHORT ) {

			int32_t step = data.u8 ( at++ );

			value += ( flag & GLYF_X_SAME ) ? step : -step;

		} else if ( !( flag & GLYF_X_SAME ) ) {

			value += data.i16 ( at );
			at += 2;

		}

		into.points [ base + i ].x = static_cast < float > ( value );
		into.points [ base + i ].on = ( flag & GLYF_ON_CURVE ) != 0;

	}

	value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t flag = flags [ i ];

		if ( flag & GLYF_Y_SHORT ) {

			int32_t step = data.u8 ( at++ );

			value += ( flag & GLYF_Y_SAME ) ? step : -step;

		} else if ( !( flag & GLYF_Y_SAME ) ) {

			value += data.i16 ( at );
			at += 2;

		}

		into.points [ base + i ].y = static_cast < float > ( value );

	}

	if ( at > data.size ) {

		into.points.cut ( base );

		return false;

	}

	for ( int32_t i = 0; i < contours; i++ )
		into.ends.push ( base + data.u16 ( 10 + i * 2 ) );

	return true;

}

bool fonts::glyf_points ( const glyf_source& source, uint32_t glyph, int32_t depth, glyf_shape& into ) {

	view data;

	if ( depth > GLYF_DEPTH_MOST || !glyf_range ( source, glyph, data ) )
		return false;

	if ( data.empty ( ) )
		return true;

	if ( !data.holds ( 0, 10 ) )
		return false;

	if ( data.i16 ( 0 ) >= 0 )
		return glyf_simple ( data, into );

	int64_t at = 10;
	uint32_t flags = 0;

	do {

		if ( !data.holds ( at, 4 ) )
			return false;

		flags = data.u16 ( at );

		uint32_t child = data.u16 ( at + 2 );
		bool words = ( flags & GLYF_ARGS_WORDS ) != 0;
		bool shift = ( flags & GLYF_ARGS_XY ) != 0;
		int32_t first = 0;
		int32_t second = 0;

		at += 4;

		if ( words ) {

			first = shift ? data.i16 ( at ) : data.u16 ( at );
			second = shift ? data.i16 ( at + 2 ) : data.u16 ( at + 2 );
			at += 4;

		} else {

			first = shift ? data.i8 ( at ) : data.u8 ( at );
			second = shift ? data.i8 ( at + 1 ) : data.u8 ( at + 1 );
			at += 2;

		}

		float a = 1.0f;
		float b = 0.0f;
		float c = 0.0f;
		float d = 1.0f;

		if ( flags & GLYF_HAS_SCALE ) {

			a = data.f2dot14 ( at );
			d = a;
			at += 2;

		} else if ( flags & GLYF_HAS_XY_SCALE ) {

			a = data.f2dot14 ( at );
			d = data.f2dot14 ( at + 2 );
			at += 4;

		} else if ( flags & GLYF_HAS_MATRIX ) {

			a = data.f2dot14 ( at );
			b = data.f2dot14 ( at + 2 );
			c = data.f2dot14 ( at + 4 );
			d = data.f2dot14 ( at + 6 );
			at += 8;

		}

		if ( at > data.size )
			return false;

		int32_t begin = into.points.count ( );

		if ( !glyf_points ( source, child, depth + 1, into ) )
			return false;

		int32_t end = into.points.count ( );

		for ( int32_t i = begin; i < end; i++ ) {

			glyf_point& each = into.points [ i ];
			float x = each.x;
			float y = each.y;

			each.x = a * x + c * y;
			each.y = b * x + d * y;

		}

		float dx = 0.0f;
		float dy = 0.0f;

		if ( shift ) {

			dx = static_cast < float > ( first );
			dy = static_cast < float > ( second );

			if ( ( flags & GLYF_SCALED_OFFSET ) && !( flags & GLYF_UNSCALED_OFFSET ) ) {

				float x = dx;

				dx = a * x + c * dy;
				dy = b * x + d * dy;

			}

		} else {

			if ( first >= begin || begin + second >= end )
				return false;

			dx = into.points [ first ].x - into.points [ begin + second ].x;
			dy = into.points [ first ].y - into.points [ begin + second ].y;

		}

		for ( int32_t i = begin; i < end; i++ ) {

			into.points [ i ].x += dx;
			into.points [ i ].y += dy;

		}

	} while ( flags & GLYF_MORE_PARTS );

	return true;

}

void fonts::glyf_contours ( const glyf_shape& shape, outline& out ) {

	int32_t start = 0;

	for ( int32_t end : shape.ends ) {

		int32_t count = end + 1 - start;
		const glyf_point* given = shape.points.data ( ) + start;

		start = end + 1;

		if ( count <= 0 )
			continue;

		point first;
		int32_t from = 0;
		int32_t until = count;

		if ( given [ 0 ].on ) {

			first = point { given [ 0 ].x, given [ 0 ].y };
			from = 1;

		} else if ( given [ count - 1 ].on ) {

			first = point { given [ count - 1 ].x, given [ count - 1 ].y };
			until = count - 1;

		} else {

			first = point { ( given [ 0 ].x + given [ count - 1 ].x ) * 0.5f, ( given [ 0 ].y + given [ count - 1 ].y ) * 0.5f };

		}

		out.move ( first.x, first.y );

		bool pending = false;
		point bend;

		for ( int32_t i = from; i < until; i++ ) {

			const glyf_point& here = given [ i ];

			if ( here.on ) {

				if ( pending )
					out.quad ( bend.x, bend.y, here.x, here.y );
				else
					out.line ( here.x, here.y );

				pending = false;

			} else {

				if ( pending )
					out.quad ( bend.x, bend.y, ( bend.x + here.x ) * 0.5f, ( bend.y + here.y ) * 0.5f );

				bend = point { here.x, here.y };
				pending = true;

			}

		}

		if ( pending )
			out.quad ( bend.x, bend.y, first.x, first.y );
		else
			out.line ( first.x, first.y );

	}

}

bool fonts::glyf_outline ( const glyf_source& source, uint32_t glyph, outline& out ) {

	glyf_shape shape;

	out.clear ( );

	if ( !glyf_points ( source, glyph, 0, shape ) )
		return false;

	glyf_contours ( shape, out );

	return true;

}