#include "models/unpacking/unpacking.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

uint8_t models::unpack_bytes::take ( ) {

	if ( at >= end ) {

		broken = true;

		return 0;

	}

	return data [ at++ ];

}

uint32_t models::unpack_bytes::number ( ) {

	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 35; shift += 7 ) {

		uint8_t part = take ( );

		made |= static_cast < uint32_t > ( part & 127 ) << shift;

		if ( part < 128 )
			return made;

	}

	broken = true;

	return made;

}

void models::unpack_corners::edge ( uint32_t a, uint32_t b ) {

	edges [ edge_at % UNPACK_FIFO ] [ 0 ] = a;
	edges [ edge_at % UNPACK_FIFO ] [ 1 ] = b;
	edge_at++;

}

void models::unpack_corners::point ( uint32_t one ) {

	points [ point_at % UNPACK_FIFO ] = one;
	point_at++;

}

uint32_t models::unpack_corners::recent ( uint32_t back ) const {

	return points [ ( point_at - 1 - back ) % UNPACK_FIFO ];

}

uint32_t models::unpack_corners::spelled ( unpack_bytes& in ) {

	uint32_t value = in.number ( );

	last += value & 1 ? ~( value >> 1 ) : value >> 1;

	return last;

}

uint32_t models::unpack_corners::choose ( uint32_t code, unpack_bytes& in ) {

	if ( code == 0 )
		return next++;

	return code == 15 ? spelled ( in ) : recent ( code - 1 );

}

bool models::unpack_plane ( unpack_bytes& in, const uint8_t widths [ 4 ], int32_t groups, uint8_t* out ) {

	int64_t heads = in.at;

	if ( in.end - in.at < ( groups + 3 ) / 4 )
		return false;

	in.at += ( groups + 3 ) / 4;

	for ( int32_t g = 0; g < groups; g++ ) {

		int32_t width = widths [ in.data [ heads + g / 4 ] >> ( g % 4 * 2 ) & 3 ];
		int32_t most = ( 1 << width ) - 1;
		uint8_t* group = out + g * UNPACK_GROUP;
		int64_t packed = in.at;

		if ( in.end - in.at < width * 2 )
			return false;

		in.at += width * 2;

		for ( int32_t i = 0; i < UNPACK_GROUP; i++ ) {

			if ( width == 0 ) {

				group [ i ] = 0;

				continue;

			}

			int32_t bit = i * width;
			int32_t shift = width == 1 ? bit % 8 : 8 - width - bit % 8;
			int32_t value = in.data [ packed + bit / 8 ] >> shift & most;

			group [ i ] = value == most && width < 8 ? in.take ( ) : static_cast < uint8_t > ( value );

		}

	}

	return !in.broken;

}

void models::unpack_channel ( const uint8_t* planes, int32_t room, int32_t count, int32_t stride, uint32_t mode, uint8_t* before, uint8_t* out ) {

	uint32_t turn = mode >> 4;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* to = out + static_cast < int64_t > ( i ) * stride;

		if ( ( mode & 15 ) == 0 ) {

			for ( int32_t b = 0; b < 4; b++ ) {

				uint8_t delta = planes [ b * room + i ];

				before [ b ] = static_cast < uint8_t > ( before [ b ] + ( delta & 1 ? ~( delta >> 1 ) : delta >> 1 ) );

			}

		} else if ( ( mode & 15 ) == 1 ) {

			for ( int32_t b = 0; b < 4; b += 2 ) {

				uint32_t delta = planes [ b * room + i ] | static_cast < uint32_t > ( planes [ ( b + 1 ) * room + i ] ) << 8;
				uint32_t value = before [ b ] | static_cast < uint32_t > ( before [ b + 1 ] ) << 8;

				value += delta & 1 ? ~( delta >> 1 ) : delta >> 1;
				before [ b ] = static_cast < uint8_t > ( value );
				before [ b + 1 ] = static_cast < uint8_t > ( value >> 8 );

			}

		} else {

			uint32_t delta = 0;

			for ( int32_t b = 0; b < 4; b++ )
				delta |= static_cast < uint32_t > ( planes [ b * room + i ] ) << ( b * 8 );

			delta = delta >> turn | delta << ( ( 32 - turn ) & 31 );

			for ( int32_t b = 0; b < 4; b++ )
				before [ b ] = static_cast < uint8_t > ( before [ b ] ^ delta >> ( b * 8 ) );

		}

		stock::bytes_copy ( to, before, 4 );

	}

}

bool models::unpack_attributes ( const uint8_t* data, int64_t size, int32_t count, int32_t stride, uint8_t* out ) {

	const uint8_t widths [ 3 ] [ 4 ] = { { 0, 1, 2, 4 }, { 1, 2, 4, 8 }, { 0, 2, 4, 8 } };
	uint8_t planes [ UNPACK_BLOCK_BYTES ];
	uint8_t before [ UNPACK_STRIDE_MOST ];
	uint8_t controls [ UNPACK_STRIDE_MOST / 4 ];

	if ( stride <= 0 || stride > UNPACK_STRIDE_MOST || stride % 4 != 0 || count < 0 || size < 1 || ( data [ 0 ] != UNPACK_ATTRIBUTES_OLD && data [ 0 ] != UNPACK_ATTRIBUTES_NEW ) )
		return false;

	bool newer = data [ 0 ] == UNPACK_ATTRIBUTES_NEW;
	int32_t kept = newer ? stride + stride / 4 : stride;
	int32_t tail = stock::max ( kept, newer ? UNPACK_TAIL_NEW : UNPACK_TAIL_OLD );
	int32_t most = stock::min ( ( UNPACK_BLOCK_BYTES / stride ) & ~( UNPACK_GROUP - 1 ), UNPACK_BLOCK_ELEMENTS );

	if ( size < 1 + tail )
		return false;

	const uint8_t* modes = newer ? data + size - stride / 4 : nullptr;
	unpack_bytes in = { data, 1, size - tail };

	stock::bytes_copy ( before, data + size - kept, stride );

	for ( int32_t c = 0; newer && c < stride / 4; c++ )
		if ( ( modes [ c ] & 15 ) > 2 || ( ( modes [ c ] & 15 ) < 2 && modes [ c ] > 15 ) )
			return false;

	for ( int32_t done = 0; done < count; done += most ) {

		int32_t here = stock::min ( count - done, most );
		int32_t groups = ( here + UNPACK_GROUP - 1 ) / UNPACK_GROUP;
		int32_t room = groups * UNPACK_GROUP;

		for ( int32_t c = 0; newer && c < stride / 4; c++ )
			controls [ c ] = in.take ( );

		for ( int32_t b = 0; b < stride; b++ ) {

			uint8_t* plane = planes + b * room;
			int32_t control = newer ? controls [ b / 4 ] >> ( b % 4 * 2 ) & 3 : 0;

			if ( control < 2 ) {

				if ( !unpack_plane ( in, widths [ newer ? control : 2 ], groups, plane ) )
					return false;

			} else if ( control == 2 ) {

				stock::bytes_fill ( plane, 0, room );

			} else {

				if ( in.end - in.at < here )
					return false;

				stock::bytes_copy ( plane, in.data + in.at, here );
				in.at += here;

			}

		}

		for ( int32_t c = 0; c < stride / 4; c++ )
			unpack_channel ( planes + c * 4 * room, room, here, stride, newer ? modes [ c ] : 0, before + c * 4, out + static_cast < int64_t > ( done ) * stride + c * 4 );

	}

	return !in.broken && in.at == in.end;

}

void models::unpack_index ( uint32_t value, int32_t stride, uint8_t* out ) {

	out [ 0 ] = static_cast < uint8_t > ( value );
	out [ 1 ] = static_cast < uint8_t > ( value >> 8 );

	if ( stride == 4 ) {

		out [ 2 ] = static_cast < uint8_t > ( value >> 16 );
		out [ 3 ] = static_cast < uint8_t > ( value >> 24 );

	}

}

bool models::unpack_triangles ( const uint8_t* data, int64_t size, int32_t count, int32_t stride, uint8_t* out ) {

	int32_t triangles = count / 3;

	if ( ( stride != 2 && stride != 4 ) || count < 0 || count % 3 != 0 || size < 1ll + triangles + UNPACK_TRIANGLES_TAIL || data [ 0 ] != UNPACK_TRIANGLES )
		return false;

	const uint8_t* pairs = data + size - UNPACK_TRIANGLES_TAIL;
	unpack_bytes in = { data, 1ll + triangles, size - UNPACK_TRIANGLES_TAIL };
	unpack_corners state;

	for ( int32_t t = 0; t < triangles; t++ ) {

		uint32_t code = data [ 1 + t ];
		uint32_t low = code & 15;
		uint32_t corner [ 3 ] = { };

		if ( code < 0xF0 ) {

			const uint32_t* edge = state.edges [ ( state.edge_at - 1 - ( code >> 4 ) ) % UNPACK_FIFO ];

			corner [ 0 ] = edge [ 0 ];
			corner [ 1 ] = edge [ 1 ];

			if ( low == 13 || low == 14 )
				state.last += low == 13 ? ~0u : 1u;

			corner [ 2 ] = low == 13 || low == 14 ? state.last : low == 0 ? state.next++ : low == 15 ? state.spelled ( in ) : state.recent ( low );
			state.edge ( corner [ 2 ], corner [ 1 ] );
			state.edge ( corner [ 0 ], corner [ 2 ] );

			if ( low == 0 || low > 12 )
				state.point ( corner [ 2 ] );

		} else {

			uint32_t pair = low < 14 ? pairs [ low ] : in.take ( );

			if ( low >= 14 && pair == 0 )
				state.next = 0;

			corner [ 0 ] = low == 15 ? state.spelled ( in ) : state.next++;
			corner [ 1 ] = state.choose ( pair >> 4, in );
			corner [ 2 ] = state.choose ( pair & 15, in );
			state.edge ( corner [ 1 ], corner [ 0 ] );
			state.edge ( corner [ 2 ], corner [ 1 ] );
			state.edge ( corner [ 0 ], corner [ 2 ] );
			state.point ( corner [ 0 ] );

			if ( pair >> 4 == 0 || pair >> 4 == 15 )
				state.point ( corner [ 1 ] );

			if ( ( pair & 15 ) == 0 || ( pair & 15 ) == 15 )
				state.point ( corner [ 2 ] );

		}

		if ( in.broken )
			return false;

		for ( int32_t k = 0; k < 3; k++ )
			unpack_index ( corner [ k ], stride, out + ( static_cast < int64_t > ( t ) * 3 + k ) * stride );

	}

	return in.at == in.end;

}

bool models::unpack_sequence ( const uint8_t* data, int64_t size, int32_t count, int32_t stride, uint8_t* out ) {

	uint32_t last [ 2 ] = { };

	if ( ( stride != 2 && stride != 4 ) || count < 0 || size < 1 + UNPACK_SEQUENCE_TAIL || data [ 0 ] != UNPACK_SEQUENCE )
		return false;

	unpack_bytes in = { data, 1, size - UNPACK_SEQUENCE_TAIL };

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t value = in.number ( );
		uint32_t& from = last [ value & 1 ];

		if ( in.broken )
			return false;

		from += value & 2 ? ~( value >> 2 ) : value >> 2;
		unpack_index ( from, stride, out + static_cast < int64_t > ( i ) * stride );

	}

	return in.at == in.end;

}

bool models::unpack_filter_fits ( unpack_filter filter, int32_t stride ) {

	if ( filter == unpack_filter::OCTAHEDRAL || filter == unpack_filter::COLOR )
		return stride == 4 || stride == 8;

	return filter == unpack_filter::QUATERNION ? stride == 8 : stride % 4 == 0;

}

void models::unpack_filtered ( unpack_filter filter, int32_t count, int32_t stride, uint8_t* out ) {

	if ( filter == unpack_filter::NONE )
		return;

	if ( filter == unpack_filter::EXPONENTIAL ) {

		for ( int64_t at = 0; at < static_cast < int64_t > ( count ) * stride; at += 4 ) {

			int32_t value = 0;

			stock::bytes_copy ( &value, out + at, 4 );

			int32_t power = stock::clamp ( value >> 24, -100, 100 );
			uint32_t bits = static_cast < uint32_t > ( power + 127 ) << 23;
			float scale = 0.0f;

			stock::bytes_copy ( &scale, &bits, 4 );
			scale *= static_cast < float > ( static_cast < int32_t > ( static_cast < uint32_t > ( value ) << 8 ) >> 8 );
			stock::bytes_copy ( out + at, &scale, 4 );

		}

		return;

	}

	bool wide = stride == 8;
	bool bare = filter == unpack_filter::COLOR;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* at = out + static_cast < int64_t > ( i ) * stride;
		int32_t part [ 4 ] = { };

		for ( int32_t k = 0; k < 4; k++ ) {

			uint32_t raw = wide ? at [ k * 2 ] | static_cast < uint32_t > ( at [ k * 2 + 1 ] ) << 8 : at [ k ];

			part [ k ] = bare && ( k == 0 || k == 3 ) ? static_cast < int32_t > ( raw ) : wide ? static_cast < int16_t > ( raw ) : static_cast < int8_t > ( raw );

		}

		if ( bare )
			unpack_color ( part, wide ? 65535.0f : 255.0f );
		else if ( filter == unpack_filter::OCTAHEDRAL )
			unpack_octahedral ( part, wide ? 32767.0f : 127.0f );
		else
			unpack_quaternion ( part );

		for ( int32_t k = 0; k < 4; k++ ) {

			at [ wide ? k * 2 : k ] = static_cast < uint8_t > ( part [ k ] );

			if ( wide )
				at [ k * 2 + 1 ] = static_cast < uint8_t > ( part [ k ] >> 8 );

		}

	}

}

void models::unpack_octahedral ( int32_t in [ 4 ], float most ) {

	float one = static_cast < float > ( in [ 2 ] == 0 ? 1 : in [ 2 ] );
	float x = static_cast < float > ( in [ 0 ] ) / one;
	float y = static_cast < float > ( in [ 1 ] ) / one;
	float z = 1.0f - stock::abs ( x ) - stock::abs ( y );
	float under = stock::max ( -z, 0.0f );

	x += x < 0.0f ? under : -under;
	y += y < 0.0f ? under : -under;

	float length = stock::sqrt ( x * x + y * y + z * z );
	float scale = length > 0.0f ? most / length : 0.0f;

	in [ 0 ] = stock::round_to_int32 ( x * scale );
	in [ 1 ] = stock::round_to_int32 ( y * scale );
	in [ 2 ] = stock::round_to_int32 ( z * scale );

}

void models::unpack_quaternion ( int32_t in [ 4 ] ) {

	int32_t largest = in [ 3 ] & 3;
	float scale = 1.0f / ( static_cast < float > ( in [ 3 ] | 3 ) * stock::sqrt_two_float );
	float x = static_cast < float > ( in [ 0 ] ) * scale;
	float y = static_cast < float > ( in [ 1 ] ) * scale;
	float z = static_cast < float > ( in [ 2 ] ) * scale;
	float w = stock::sqrt ( stock::max ( 1.0f - x * x - y * y - z * z, 0.0f ) );

	in [ ( largest + 1 ) & 3 ] = stock::round_to_int32 ( x * 32767.0f );
	in [ ( largest + 2 ) & 3 ] = stock::round_to_int32 ( y * 32767.0f );
	in [ ( largest + 3 ) & 3 ] = stock::round_to_int32 ( z * 32767.0f );
	in [ largest ] = stock::round_to_int32 ( w * 32767.0f );

}

void models::unpack_color ( int32_t in [ 4 ], float most ) {

	int32_t full = 1;

	while ( full < in [ 3 ] )
		full = full * 2 + 1;

	int32_t alpha = in [ 3 ] & ( full >> 1 );
	int32_t made [ 4 ] = { in [ 0 ] + in [ 1 ] - in [ 2 ], in [ 0 ] + in [ 2 ], in [ 0 ] - in [ 1 ] - in [ 2 ], alpha * 2 | ( alpha & 1 ) };

	for ( int32_t k = 0; k < 4; k++ )
		in [ k ] = stock::round_to_int32 ( static_cast < float > ( stock::clamp ( made [ k ], 0, full ) ) * most / static_cast < float > ( full ) );

}