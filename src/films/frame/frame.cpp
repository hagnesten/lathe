#include "films/frame/frame.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool films::frame_shape_fine ( const frame_shape& shape ) {

	return shape.width > 0 && shape.height > 0 && shape.width <= FRAME_SIDE_MOST && shape.height <= FRAME_SIDE_MOST && static_cast < int64_t > ( shape.width ) * shape.height <= FRAME_PIXELS_MOST && shape.chroma < frame_chroma::COUNT && shape.matrix < frame_matrix::COUNT;

}

bool films::frame_shape_same ( const frame_shape& a, const frame_shape& b ) {

	return a.width == b.width && a.height == b.height && a.chroma == b.chroma && a.matrix == b.matrix && a.wide == b.wide && a.alpha == b.alpha;

}

void films::frame_plane_size ( const frame_shape& shape, int32_t plane, int32_t& width, int32_t& height ) {

	bool color = plane == 1 || plane == 2;

	width = shape.width;
	height = shape.height;

	if ( ( color && shape.chroma == frame_chroma::NONE ) || ( plane == FRAME_ALPHA && !shape.alpha ) ) {

		width = 0;
		height = 0;

	}

	if ( color && ( shape.chroma == frame_chroma::HALF || shape.chroma == frame_chroma::HALF_WIDE ) )
		width = ( width + 1 ) / 2;

	if ( color && shape.chroma == frame_chroma::HALF )
		height = ( height + 1 ) / 2;

}

bool films::frame_make ( frame& out, const frame_shape& shape ) {

	if ( !frame_shape_fine ( shape ) )
		return false;

	out.shape = shape;
	out.opaque = !shape.alpha;

	for ( int32_t p = 0; p < FRAME_PLANES; p++ ) {

		frame_plane& plane = out.planes [ p ];

		frame_plane_size ( shape, p, plane.width, plane.height );
		plane.bytes.resize ( plane.width * plane.height );

	}

	return true;

}

films::frame_shape films::frame_level ( const frame_shape& shape, int32_t level ) {

	frame_shape made = shape;

	made.width = stock::max ( shape.width >> level, 1 );
	made.height = stock::max ( shape.height >> level, 1 );

	return made;

}

bool films::frame_halve ( const frame& from, frame& out ) {

	frame_shape shape = frame_level ( from.shape, 1 );

	if ( !frame_shape_same ( out.shape, shape ) && !frame_make ( out, shape ) )
		return false;

	out.opaque = from.opaque;

	for ( int32_t p = 0; p < FRAME_PLANES; p++ ) {

		const frame_plane& in = from.planes [ p ];
		frame_plane& to = out.planes [ p ];

		for ( int32_t y = 0; y < to.height; y++ ) {

			const uint8_t* above = in.bytes.data ( ) + static_cast < int64_t > ( stock::min ( y * 2, in.height - 1 ) ) * in.width;
			const uint8_t* below = in.bytes.data ( ) + static_cast < int64_t > ( stock::min ( y * 2 + 1, in.height - 1 ) ) * in.width;
			uint8_t* line = to.bytes.data ( ) + static_cast < int64_t > ( y ) * to.width;

			for ( int32_t x = 0; x < to.width; x++ ) {

				int32_t left = stock::min ( x * 2, in.width - 1 );
				int32_t right = stock::min ( x * 2 + 1, in.width - 1 );

				line [ x ] = static_cast < uint8_t > ( ( above [ left ] + above [ right ] + below [ left ] + below [ right ] + 2 ) >> 2 );

			}

		}

	}

	return true;

}

void films::frame_shares ( frame_matrix matrix, double& red, double& blue ) {

	red = matrix == frame_matrix::BT601 ? 0.299 : matrix == frame_matrix::BT709 ? 0.2126 : 0.2627;
	blue = matrix == frame_matrix::BT601 ? 0.114 : matrix == frame_matrix::BT709 ? 0.0722 : 0.0593;

}

films::frame_weights films::frame_weigh ( const frame_shape& shape ) {

	const double one = static_cast < double > ( 1 << FRAME_FIXED );
	frame_weights made;
	double red = 0.0;
	double blue = 0.0;

	frame_shares ( shape.matrix, red, blue );

	double light = shape.wide ? one : one * 255.0 / 219.0;
	double color = shape.wide ? one : one * 255.0 / 224.0;
	double green = 1.0 - red - blue;

	made.black = shape.wide ? 0 : 16;
	made.light = stock::round_to_int32 ( static_cast < float > ( light ) );
	made.red = stock::round_to_int32 ( static_cast < float > ( color * 2.0 * ( 1.0 - red ) ) );
	made.blue = stock::round_to_int32 ( static_cast < float > ( color * 2.0 * ( 1.0 - blue ) ) );
	made.green_red = stock::round_to_int32 ( static_cast < float > ( color * 2.0 * ( 1.0 - red ) * red / green ) );
	made.green_blue = stock::round_to_int32 ( static_cast < float > ( color * 2.0 * ( 1.0 - blue ) * blue / green ) );

	return made;

}

void films::frame_to_rgba ( const frame& from, uint8_t* rgba, int32_t first, int32_t last ) {

	const frame_weights by = frame_weigh ( from.shape );
	const int32_t half = 1 << ( FRAME_FIXED - 1 );
	int32_t width = from.shape.width;
	bool gray = from.shape.chroma == frame_chroma::NONE;
	stock::list < uint8_t > blues;
	stock::list < uint8_t > reds;

	blues.fill ( width, 128 );
	reds.fill ( width, 128 );

	for ( int32_t y = stock::max ( first, 0 ); y < last && y < from.shape.height; y++ ) {

		const uint8_t* light = from.planes [ 0 ].bytes.data ( ) + static_cast < int64_t > ( y ) * width;
		const uint8_t* alpha = from.shape.alpha && !from.opaque ? from.planes [ FRAME_ALPHA ].bytes.data ( ) + static_cast < int64_t > ( y ) * width : nullptr;
		uint8_t* out = rgba + static_cast < int64_t > ( y ) * width * 4;

		if ( !gray ) {

			frame_chroma_row ( from, 1, y, blues.data ( ) );
			frame_chroma_row ( from, 2, y, reds.data ( ) );

		}

		const uint8_t* blue = blues.data ( );
		const uint8_t* red = reds.data ( );

		for ( int32_t x = 0; x < width; x++ ) {

			int32_t l = ( light [ x ] - by.black ) * by.light + half;
			int32_t b = blue [ x ] - 128;
			int32_t r = red [ x ] - 128;

			out [ x * 4 ] = frame_byte ( ( l + r * by.red ) >> FRAME_FIXED );
			out [ x * 4 + 1 ] = frame_byte ( ( l - b * by.green_blue - r * by.green_red ) >> FRAME_FIXED );
			out [ x * 4 + 2 ] = frame_byte ( ( l + b * by.blue ) >> FRAME_FIXED );
			out [ x * 4 + 3 ] = 255;

		}

		for ( int32_t x = 0; alpha && x < width; x++ )
			out [ x * 4 + 3 ] = alpha [ x ];

	}

}

void films::frame_chroma_row ( const frame& from, int32_t plane, int32_t row, uint8_t* out ) {

	const frame_plane& at = from.planes [ plane ];
	int32_t width = from.shape.width;
	int32_t wide = at.width;

	if ( from.shape.chroma == frame_chroma::FULL ) {

		stock::bytes_copy ( out, at.bytes.data ( ) + static_cast < int64_t > ( row ) * wide, width );
		return;

	}

	bool half = from.shape.chroma == frame_chroma::HALF;
	int32_t near = half ? row / 2 : row;
	int32_t other = half ? stock::clamp ( near + ( row & 1 ? 1 : -1 ), 0, at.height - 1 ) : row;
	const uint8_t* a = at.bytes.data ( ) + static_cast < int64_t > ( near ) * wide;
	const uint8_t* b = at.bytes.data ( ) + static_cast < int64_t > ( other ) * wide;

	for ( int32_t x = 0; x + 1 < wide; x++ ) {

		int32_t here = a [ x ] * 3 + b [ x ];
		int32_t next = a [ x + 1 ] * 3 + b [ x + 1 ];

		out [ x * 2 ] = static_cast < uint8_t > ( ( here + 2 ) >> 2 );
		out [ x * 2 + 1 ] = static_cast < uint8_t > ( ( here + next + 4 ) >> 3 );

	}

	uint8_t end = static_cast < uint8_t > ( ( a [ wide - 1 ] * 3 + b [ wide - 1 ] + 2 ) >> 2 );

	for ( int32_t x = wide * 2 - 2; x < width; x++ )
		out [ x ] = end;

}

void films::frame_from_rgba ( const uint8_t* rgba, frame& into ) {

	const frame_shape& shape = into.shape;
	const bool halved = shape.chroma == frame_chroma::HALF || shape.chroma == frame_chroma::HALF_WIDE;
	const int32_t rows = shape.chroma == frame_chroma::HALF ? 2 : 1;
	const double black = shape.wide ? 0.0 : 16.0;
	const double light = shape.wide ? 1.0 : 219.0 / 255.0;
	const double color = shape.wide ? 1.0 : 224.0 / 255.0;
	int32_t width = shape.width;
	int32_t height = shape.height;
	double red = 0.0;
	double blue = 0.0;

	frame_shares ( shape.matrix, red, blue );

	const double green = 1.0 - red - blue;

	into.opaque = true;

	for ( int32_t y = 0; y < height; y++ ) {

		const uint8_t* in = rgba + static_cast < int64_t > ( y ) * width * 4;
		uint8_t* out = into.planes [ 0 ].bytes.data ( ) + static_cast < int64_t > ( y ) * width;

		for ( int32_t x = 0; x < width; x++ ) {

			out [ x ] = frame_byte ( black + light * ( red * in [ x * 4 ] + green * in [ x * 4 + 1 ] + blue * in [ x * 4 + 2 ] ) );
			into.opaque = into.opaque && in [ x * 4 + 3 ] == 255;

		}

		for ( int32_t x = 0; shape.alpha && x < width; x++ )
			into.planes [ FRAME_ALPHA ].bytes [ y * width + x ] = in [ x * 4 + 3 ];

	}

	for ( int32_t y = 0; y < into.planes [ 1 ].height; y++ ) {

		for ( int32_t x = 0; x < into.planes [ 1 ].width; x++ ) {

			int32_t sums [ 3 ] = { };
			int32_t parts = 0;

			for ( int32_t dy = 0; dy < rows; dy++ ) {

				const uint8_t* in = rgba + static_cast < int64_t > ( stock::min ( y * rows + dy, height - 1 ) ) * width * 4;

				for ( int32_t dx = halved ? -1 : 0; dx <= ( halved ? 1 : 0 ); dx++ ) {

					int32_t at = stock::clamp ( x * ( halved ? 2 : 1 ) + dx, 0, width - 1 );
					int32_t share = dx == 0 ? 2 : 1;

					for ( int32_t c = 0; c < 3; c++ )
						sums [ c ] += in [ at * 4 + c ] * share;

					parts += share;

				}

			}

			double r = static_cast < double > ( sums [ 0 ] ) / parts;
			double g = static_cast < double > ( sums [ 1 ] ) / parts;
			double b = static_cast < double > ( sums [ 2 ] ) / parts;
			double l = red * r + green * g + blue * b;

			into.planes [ 1 ].bytes [ y * into.planes [ 1 ].width + x ] = frame_byte ( 128.0 + color * ( b - l ) / ( 2.0 * ( 1.0 - blue ) ) );
			into.planes [ 2 ].bytes [ y * into.planes [ 2 ].width + x ] = frame_byte ( 128.0 + color * ( r - l ) / ( 2.0 * ( 1.0 - red ) ) );

		}

	}

}

uint8_t films::frame_byte ( int32_t value ) {

	return static_cast < uint8_t > ( value < 0 ? 0 : value > 255 ? 255 : value );

}

uint8_t films::frame_byte ( double value ) {

	return frame_byte ( stock::to_int32 ( stock::floor ( value + 0.5 ) ) );

}