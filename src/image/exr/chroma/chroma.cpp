#include "image/exr/chroma/chroma.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/half/half.h"

bool image::chroma_find ( const exr_part& part, exr_chroma& out, int32_t* chosen, int32_t& shown ) {

	if ( shown > 2 || !( part.channels [ chosen [ 0 ] ].name == "Y" || part.channels [ chosen [ 0 ] ].name.ends ( ".Y" ) ) )
		return false;

	const stock::text& light = part.channels [ chosen [ 0 ] ].name;
	stock::text layer = light.part ( 0, light.size ( ) - 1 );
	const char* names [ 2 ] = { "RY", "BY" };

	for ( int32_t i = 0; i < part.channels.count ( ); i++ )
		for ( int32_t k = 0; k < 2; k++ )
			if ( part.channels [ i ].name.size ( ) == layer.size ( ) + 2 && part.channels [ i ].name.starts ( layer.get ( ) ) && part.channels [ i ].name.ends ( names [ k ] ) )
				out.chosen [ k ] = i;

	if ( out.chosen [ 0 ] < 0 || out.chosen [ 1 ] < 0 )
		return false;

	const exr_channel& red = part.channels [ out.chosen [ 0 ] ];
	const exr_channel& blue = part.channels [ out.chosen [ 1 ] ];

	out.x_step = red.x_step;
	out.y_step = red.y_step;
	out.wide = exr_samples ( part.data.x, part.data.width, red.x_step );
	out.high = exr_samples ( part.data.y, part.data.height, red.y_step );

	if ( red.x_step != blue.x_step || red.y_step != blue.y_step || red.x_step > CHROMA_STEP_MOST || red.y_step > CHROMA_STEP_MOST || out.wide == 0 || out.high == 0 )
		return false;

	out.left = exr_down ( part.data.x + red.x_step - 1, red.x_step );
	out.top = exr_down ( part.data.y + red.y_step - 1, red.y_step );

	for ( stock::list < float >& plane : out.planes )
		plane.fill ( out.wide * out.high, 0.0f );

	chosen [ 3 ] = shown == 2 ? chosen [ 1 ] : -1;
	chosen [ 1 ] = chosen [ 0 ];
	chosen [ 0 ] = -1;
	chosen [ 2 ] = -1;
	shown += 2;

	return true;

}

void image::chroma_place ( const exr_part& part, const exr_box& box, const uint8_t* from, exr_chroma& into ) {

	for ( int32_t y = box.y; y < box.y + box.height; y++ ) {

		for ( int32_t c = 0; c < part.channels.count ( ); c++ ) {

			const exr_channel& one = part.channels [ c ];
			int32_t bytes = exr_sample_bytes ( one.kind );
			int32_t count = exr_samples ( y, 1, one.y_step ) * exr_samples ( box.x, box.width, one.x_step );

			for ( int32_t k = 0; k < 2; k++ ) {

				if ( into.chosen [ k ] != c || count == 0 )
					continue;

				int32_t row = exr_down ( y, into.y_step ) - into.top;
				int32_t column = exr_down ( box.x + into.x_step - 1, into.x_step ) - into.left;

				for ( int32_t i = 0; i < count; i++ )
					into.planes [ k ] [ row * into.wide + column + i ] = exr_value ( from + static_cast < int64_t > ( i ) * bytes, one.kind );

			}

			from += static_cast < int64_t > ( count ) * bytes;

		}

	}

}

void image::chroma_settle ( const exr_part& part, const exr_chroma& chroma, picture& into ) {

	float weights [ 3 ];
	int32_t channels = into.channels ( );

	chroma_weights ( part.primaries, weights );

	for ( int32_t y = stock::max ( part.data.y, part.shown.y ); y < stock::min ( part.data.y + part.data.height, part.shown.y + part.shown.height ); y++ ) {

		for ( int32_t x = stock::max ( part.data.x, part.shown.x ); x < stock::min ( part.data.x + part.data.width, part.shown.x + part.shown.width ); x++ ) {

			uint8_t* pixel = into.row ( y - part.shown.y ) + static_cast < int64_t > ( x - part.shown.x ) * channels * 4;
			float light = load_float ( pixel + 4 );
			float red = ( chroma_at ( chroma, 0, x, y ) + 1.0f ) * light;
			float blue = ( chroma_at ( chroma, 1, x, y ) + 1.0f ) * light;

			store_float ( pixel, red );
			store_float ( pixel + 4, ( light - red * weights [ 0 ] - blue * weights [ 2 ] ) / weights [ 1 ] );
			store_float ( pixel + 8, blue );

		}

	}

}

void image::chroma_weights ( const float* primaries, float* out ) {

	const float usual [ 3 ] = { 0.2126f, 0.7152f, 0.0722f };
	const float* red = primaries;
	const float* green = primaries + 2;
	const float* blue = primaries + 4;
	const float* white = primaries + 6;
	float whole = red [ 0 ] * ( blue [ 1 ] - green [ 1 ] ) + blue [ 0 ] * ( green [ 1 ] - red [ 1 ] ) + green [ 0 ] * ( red [ 1 ] - blue [ 1 ] );
	float x = white [ 0 ] / white [ 1 ];
	float y = ( 1.0f - white [ 0 ] - white [ 1 ] ) / white [ 1 ] + x + 1.0f;

	out [ 0 ] = red [ 1 ] * ( x * ( blue [ 1 ] - green [ 1 ] ) - green [ 0 ] * ( y * blue [ 1 ] - 1.0f ) + blue [ 0 ] * ( y * green [ 1 ] - 1.0f ) ) / whole;
	out [ 1 ] = green [ 1 ] * ( x * ( red [ 1 ] - blue [ 1 ] ) + red [ 0 ] * ( y * blue [ 1 ] - 1.0f ) - blue [ 0 ] * ( y * red [ 1 ] - 1.0f ) ) / whole;
	out [ 2 ] = 1.0f - out [ 0 ] - out [ 1 ];

	bool fine = true;

	for ( int32_t i = 0; i < 3; i++ )
		fine = fine && out [ i ] > 0.001f && out [ i ] < 1.0f;

	for ( int32_t i = 0; i < 3 && !fine; i++ )
		out [ i ] = usual [ i ];

}

float image::chroma_at ( const exr_chroma& chroma, int32_t which, int32_t x, int32_t y ) {

	int32_t column = exr_down ( x, chroma.x_step );
	int32_t row = exr_down ( y, chroma.y_step );
	float across = static_cast < float > ( x - column * chroma.x_step ) / static_cast < float > ( chroma.x_step );
	float down = static_cast < float > ( y - row * chroma.y_step ) / static_cast < float > ( chroma.y_step );
	int32_t left = stock::clamp ( column - chroma.left, 0, chroma.wide - 1 );
	int32_t right = stock::clamp ( column - chroma.left + 1, 0, chroma.wide - 1 );
	int32_t top = stock::clamp ( row - chroma.top, 0, chroma.high - 1 ) * chroma.wide;
	int32_t under = stock::clamp ( row - chroma.top + 1, 0, chroma.high - 1 ) * chroma.wide;
	const stock::list < float >& plane = chroma.planes [ which ];
	float high = plane [ top + left ] + ( plane [ top + right ] - plane [ top + left ] ) * across;
	float low = plane [ under + left ] + ( plane [ under + right ] - plane [ under + left ] ) * across;

	return high + ( low - high ) * down;

}

float image::exr_value ( const uint8_t* at, exr_sample kind ) {

	return kind == exr_sample::HALF ? stock::half_to_float ( stock::read_le16 ( at ) ) : kind == exr_sample::FLOAT32 ? load_float ( at ) : static_cast < float > ( stock::read_le32 ( at ) );

}

int32_t image::exr_down ( int32_t value, int32_t step ) {

	return value >= 0 ? value / step : -( ( step - 1 - value ) / step );

}