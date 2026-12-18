#include "fonts/raster/coverage/coverage.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/basics/basics.h"

void fonts::raster_segment ( float* cells, int32_t stride, int32_t height, point from, point to ) {

	if ( from.y == to.y )
		return;

	double direction = from.y < to.y ? 1.0 : -1.0;
	point top = from.y < to.y ? from : to;
	point bottom = from.y < to.y ? to : from;
	double slope = ( static_cast < double > ( bottom.x ) - top.x ) / ( static_cast < double > ( bottom.y ) - top.y );
	double first = stock::max ( static_cast < double > ( top.y ), 0.0 );
	double last = stock::min ( static_cast < double > ( bottom.y ), static_cast < double > ( height ) );
	double right = static_cast < double > ( stride - 2 );

	if ( first >= last )
		return;

	double x = top.x + ( first - top.y ) * slope;

	for ( int32_t row = static_cast < int32_t > ( stock::floor ( first ) ); row < height && row < last; row++ ) {

		double row_top = stock::max ( static_cast < double > ( row ), first );
		double row_bottom = stock::min ( static_cast < double > ( row + 1 ), last );

		if ( row_bottom <= row_top )
			continue;

		double dy = row_bottom - row_top;
		double x_next = x + slope * dy;
		double d = dy * direction;
		float* line = cells + static_cast < int64_t > ( row ) * stride;
		double x0 = stock::min ( stock::max ( stock::min ( x, x_next ), 0.0 ), right );
		double x1 = stock::min ( stock::max ( stock::max ( x, x_next ), 0.0 ), right );
		double x0_floor = stock::floor ( x0 );
		double x1_ceil = stock::ceil ( x1 );
		int32_t i0 = static_cast < int32_t > ( x0_floor );
		int32_t i1 = static_cast < int32_t > ( x1_ceil );

		if ( i1 <= i0 + 1 ) {

			double middle = 0.5 * ( x0 + x1 ) - x0_floor;

			line [ i0 ] += static_cast < float > ( d - d * middle );
			line [ i0 + 1 ] += static_cast < float > ( d * middle );

		} else {

			double s = 1.0 / ( x1 - x0 );
			double x0_part = x0 - x0_floor;
			double a0 = 0.5 * s * ( 1.0 - x0_part ) * ( 1.0 - x0_part );
			double x1_part = x1 - x1_ceil + 1.0;
			double am = 0.5 * s * x1_part * x1_part;

			line [ i0 ] += static_cast < float > ( d * a0 );

			if ( i1 == i0 + 2 ) {

				line [ i0 + 1 ] += static_cast < float > ( d * ( 1.0 - a0 - am ) );

			} else {

				double a1 = s * ( 1.5 - x0_part );

				line [ i0 + 1 ] += static_cast < float > ( d * ( a1 - a0 ) );

				for ( int32_t i = i0 + 2; i < i1 - 1; i++ )
					line [ i ] += static_cast < float > ( d * s );

				double a2 = a1 + static_cast < double > ( i1 - i0 - 3 ) * s;

				line [ i1 - 1 ] += static_cast < float > ( d * ( 1.0 - a2 - am ) );

			}

			line [ i1 ] += static_cast < float > ( d * am );

		}

		x = x_next;

	}

}

void fonts::raster_flat ( const flat& shape, int32_t width, int32_t height, raster_work& work, uint8_t* out ) {

	int32_t stride = width + 2;

	work.cells.fill ( stride * height, 0.0f );

	int32_t began = 0;

	for ( int32_t end : shape.ends ) {

		for ( int32_t i = began; i < end; i++ )
			raster_segment ( work.cells.data ( ), stride, height, shape.points [ i ], shape.points [ i + 1 < end ? i + 1 : began ] );

		began = end;

	}

	for ( int32_t row = 0; row < height; row++ ) {

		const float* line = work.cells.data ( ) + static_cast < int64_t > ( row ) * stride;
		float running = 0.0f;

		for ( int32_t x = 0; x < width; x++ ) {

			running += line [ x ];

			float value = stock::min ( stock::abs ( running ), 1.0f );

			out [ row * width + x ] = static_cast < uint8_t > ( value * 255.0f + 0.5f );

		}

	}

}

bool fonts::raster_outline ( const outline& shape, float scale, float shift_x, raster_work& work, coverage& out ) {

	out = coverage ( );

	if ( shape.empty ( ) )
		return true;

	extent bounds = outline_extent ( shape );

	if ( !bounds.any )
		return true;

	int32_t left = static_cast < int32_t > ( stock::floor ( bounds.x_least * scale + shift_x ) ) - 1;
	int32_t right = static_cast < int32_t > ( stock::ceil ( bounds.x_most * scale + shift_x ) ) + 1;
	int32_t top = static_cast < int32_t > ( stock::floor ( -bounds.y_most * scale ) ) - 1;
	int32_t bottom = static_cast < int32_t > ( stock::ceil ( -bounds.y_least * scale ) ) + 1;

	if ( right - left > 4096 || bottom - top > 4096 )
		return false;

	placement where;

	where.xx = scale;
	where.yy = -scale;
	where.dx = shift_x - static_cast < float > ( left );
	where.dy = static_cast < float > ( -top );
	outline_flatten ( shape, where, RASTER_TOLERANCE, work.lines );
	out.width = right - left;
	out.height = bottom - top;
	out.left = left;
	out.top = top;
	out.values.fill ( out.width * out.height, 0 );
	raster_flat ( work.lines, out.width, out.height, work, out.values.data ( ) );

	return true;

}

bool fonts::raster_glyph ( const face& font, uint32_t glyph, float pixels_per_em, float shift_x, raster_work& work, coverage& out ) {

	out = coverage ( );

	if ( font.units_per_em <= 0 || pixels_per_em <= 0.0f || !face_outline ( font, glyph, work.shape ) )
		return false;

	return raster_outline ( work.shape, pixels_per_em / static_cast < float > ( font.units_per_em ), shift_x, work, out );

}