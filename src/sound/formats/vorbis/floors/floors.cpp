#include "sound/formats/vorbis/floors/floors.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"

float sound::floors_db ( int32_t value ) {

	int32_t step = value < 0 ? 0 : value > 255 ? 255 : value;

	return static_cast < float > ( stock::exp ( FLOORS_DB_TO_LINEAR * FLOORS_DB_STEP * static_cast < double > ( step - 255 ) ) );

}

double sound::floors_bark ( double x ) {

	return 13.1 * stock::atan ( 0.00074 * x ) + 2.24 * stock::atan ( 0.0000000185 * x * x ) + 0.0001 * x;

}

int32_t sound::floors_point ( int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x ) {

	int32_t dy = y1 - y0;
	int32_t across = x1 - x0;
	int32_t rise = dy < 0 ? -dy : dy;

	if ( across <= 0 )
		return y0;

	int32_t off = rise * ( x - x0 ) / across;

	return dy < 0 ? y0 - off : y0 + off;

}

void sound::floors_line ( int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t half, float* out ) {

	int32_t dy = y1 - y0;
	int32_t across = x1 - x0;

	if ( across <= 0 )
		return;

	int32_t rise = dy < 0 ? -dy : dy;
	int32_t base = dy / across;
	int32_t step = dy < 0 ? base - 1 : base + 1;
	int32_t y = y0;
	int32_t error = 0;

	rise -= ( base < 0 ? -base : base ) * across;

	if ( x0 < half && x0 >= 0 )
		out [ x0 ] = floors_db ( y );

	for ( int32_t x = x0 + 1; x < x1 && x < half; x++ ) {

		error += rise;

		if ( error >= across ) {

			error -= across;
			y += step;

		} else {

			y += base;

		}

		if ( x >= 0 )
			out [ x ] = floors_db ( y );

	}

}

bool sound::floors_decode ( const vorbis_setup& setup, const vorbis_floor& floor, vorbis_bits& from, vorbis_floor_data& out ) {

	out.used = false;

	if ( floor.type == 0 ) {

		out.amplitude = static_cast < int32_t > ( vorbis_read ( from, floor.amplitude_bits ) );

		if ( out.amplitude <= 0 || from.ended )
			return true;

		int32_t chosen = static_cast < int32_t > ( vorbis_read ( from, vorbis_ilog ( static_cast < uint32_t > ( floor.books.count ( ) ) ) ) );

		if ( from.ended || chosen >= floor.books.count ( ) )
			return true;

		const vorbis_book& book = setup.books [ floor.books [ chosen ] ];
		float last = 0.0f;

		out.coefficients.clear ( );

		if ( book.vectors.empty ( ) )
			return true;

		while ( out.coefficients.count ( ) < floor.order ) {

			int32_t entry = books_decode ( book, from );
			const float* vector = books_vector ( book, entry );

			if ( !vector )
				return true;

			for ( int32_t d = 0; d < book.dimensions; d++ )
				out.coefficients.push ( vector [ d ] + last );

			last = out.coefficients.back ( );

		}

		out.used = true;

		return true;

	}

	const int32_t ranges [ 4 ] = { 256, 128, 86, 64 };
	int32_t range = ranges [ floor.multiplier - 1 ];
	int32_t bits = vorbis_ilog ( static_cast < uint32_t > ( range - 1 ) );

	if ( vorbis_read ( from, 1 ) == 0 || from.ended )
		return true;

	out.ys [ 0 ] = static_cast < int32_t > ( vorbis_read ( from, bits ) );
	out.ys [ 1 ] = static_cast < int32_t > ( vorbis_read ( from, bits ) );

	int32_t offset = 2;

	for ( int32_t c : floor.partition_classes ) {

		int32_t dimensions = floor.class_dimensions [ c ];
		int32_t sub_bits = floor.class_subclasses [ c ];
		int32_t mask = ( 1 << sub_bits ) - 1;
		int32_t value = 0;

		if ( sub_bits > 0 ) {

			value = books_decode ( setup.books [ floor.class_masters [ c ] ], from );

			if ( value < 0 )
				return true;

		}

		for ( int32_t j = 0; j < dimensions; j++ ) {

			int32_t book = floor.subclass_books [ c ] [ value & mask ];

			value >>= sub_bits;
			out.ys [ offset + j ] = 0;

			if ( book >= 0 ) {

				int32_t entry = books_decode ( setup.books [ book ], from );

				if ( entry < 0 )
					return true;

				out.ys [ offset + j ] = entry;

			}

		}

		offset += dimensions;

	}

	out.used = !from.ended;

	return true;

}

void sound::floors_curve_one ( const vorbis_floor& floor, const vorbis_floor_data& data, int32_t half, float* out ) {

	const int32_t ranges [ 4 ] = { 256, 128, 86, 64 };
	int32_t range = ranges [ floor.multiplier - 1 ];
	int32_t count = floor.xs.count ( );
	int32_t finals [ SETUP_FLOOR1_VALUES_MOST ] = { };
	bool steps [ SETUP_FLOOR1_VALUES_MOST ] = { };

	finals [ 0 ] = data.ys [ 0 ];
	finals [ 1 ] = data.ys [ 1 ];
	steps [ 0 ] = true;
	steps [ 1 ] = true;

	for ( int32_t i = 2; i < count; i++ ) {

		int32_t low = floor.low_neighbors [ i ];
		int32_t high = floor.high_neighbors [ i ];
		int32_t predicted = floors_point ( floor.xs [ low ], finals [ low ], floor.xs [ high ], finals [ high ], floor.xs [ i ] );
		int32_t value = data.ys [ i ];
		int32_t high_room = range - predicted;
		int32_t low_room = predicted;
		int32_t room = ( high_room < low_room ? high_room : low_room ) * 2;

		if ( value == 0 ) {

			steps [ i ] = false;
			finals [ i ] = predicted;

			continue;

		}

		steps [ low ] = true;
		steps [ high ] = true;
		steps [ i ] = true;

		if ( value >= room )
			finals [ i ] = high_room > low_room ? value - low_room + predicted : predicted - value + high_room - 1;
		else
			finals [ i ] = ( value & 1 ) ? predicted - ( value + 1 ) / 2 : predicted + value / 2;

	}

	int32_t lx = 0;
	int32_t ly = finals [ 0 ] * floor.multiplier;
	int32_t hx = 0;
	int32_t hy = ly;

	for ( int32_t i = 1; i < count; i++ ) {

		int32_t at = floor.order_by_x [ i ];

		if ( !steps [ at ] )
			continue;

		hy = finals [ at ] * floor.multiplier;
		hx = floor.xs [ at ];
		floors_line ( lx, ly, hx, hy, half, out );
		lx = hx;
		ly = hy;

	}

	if ( hx < half )
		floors_line ( hx, hy, half, hy, half, out );

}

void sound::floors_curve_zero ( const vorbis_floor& floor, const vorbis_floor_data& data, int32_t half, float* out ) {

	stock::list < int32_t > map;
	double top = floors_bark ( 0.5 * floor.rate );

	map.resize ( half + 1 );

	for ( int32_t i = 0; i < half; i++ ) {

		double place = floors_bark ( static_cast < double > ( floor.rate ) * i / ( 2.0 * half ) ) * floor.bark_size / top;
		int32_t whole = static_cast < int32_t > ( stock::floor ( place ) );

		map [ i ] = whole < floor.bark_size - 1 ? whole : floor.bark_size - 1;

	}

	map [ half ] = -1;

	double scale = static_cast < double > ( ( 1 << floor.amplitude_bits ) - 1 );
	int32_t i = 0;

	while ( i < half ) {

		double omega = stock::pi * map [ i ] / floor.bark_size;
		double near = stock::cos ( omega );
		double p = 1.0;
		double q = 1.0;
		int32_t order = data.coefficients.count ( ) < floor.order ? data.coefficients.count ( ) : floor.order;

		for ( int32_t j = 1; j < order; j += 2 ) {

			double gap = stock::cos ( static_cast < double > ( data.coefficients [ j ] ) ) - near;

			p *= 4.0 * gap * gap;

		}

		for ( int32_t j = 0; j < order; j += 2 ) {

			double gap = stock::cos ( static_cast < double > ( data.coefficients [ j ] ) ) - near;

			q *= 4.0 * gap * gap;

		}

		if ( order & 1 ) {

			p *= 1.0 - near * near;
			q *= 0.25;

		} else {

			p *= 1.0 - near;
			q *= 1.0 + near;

		}

		double sum = p + q;
		double value = sum > 0.0 ? stock::exp ( FLOORS_DB_TO_LINEAR * ( data.amplitude * floor.amplitude_offset / ( scale * stock::sqrt ( sum ) ) - floor.amplitude_offset ) ) : 0.0;
		int32_t held = map [ i ];

		out [ i ] = static_cast < float > ( value );
		i++;

		while ( i < half && map [ i ] == held ) {

			out [ i ] = static_cast < float > ( value );
			i++;

		}

	}

}

void sound::floors_curve ( const vorbis_floor& floor, const vorbis_floor_data& data, int32_t half, float* out ) {

	for ( int32_t i = 0; i < half; i++ )
		out [ i ] = 0.0f;

	if ( !data.used )
		return;

	if ( floor.type == 0 )
		floors_curve_zero ( floor, data, half, out );
	else
		floors_curve_one ( floor, data, half, out );

}