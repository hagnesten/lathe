#include "image/stripes/stripes.h"
#include "image/transfer/transfer.h"
#include "stock/math/scalar/scalar.h"

bool image::stripes_find ( const uint8_t* rgba, int32_t width, int32_t height, stripe_look& out ) {

	stock::list < float > light;
	stock::list < uint8_t > marked;

	out = stripe_look ( );

	if ( !rgba || width < STRIPES_ACROSS || height < STRIPES_DOWN )
		return false;

	stripes_light ( rgba, width, height, light );

	for ( int32_t way = 0; way < STRIPES_WAYS; way++ ) {

		int32_t count = 0;

		marked.clear ( );
		marked.resize ( STRIPES_ACROSS * STRIPES_DOWN );

		if ( way != 1 )
			for ( int32_t y = 0; y < STRIPES_DOWN; y++ )
				stripes_walk ( light, 0, y, way, marked );

		if ( way != 0 )
			for ( int32_t x = way == 1 ? 0 : 1; x < STRIPES_ACROSS; x++ )
				stripes_walk ( light, x, way == 3 ? STRIPES_DOWN - 1 : 0, way, marked );

		for ( uint8_t one : marked )
			count += one;

		float share = static_cast < float > ( count ) / static_cast < float > ( marked.count ( ) );

		if ( share <= out.share )
			continue;

		out.share = share;
		out.way = way;

	}

	return true;

}

void image::stripes_light ( const uint8_t* rgba, int32_t width, int32_t height, stock::list < float >& out ) {

	out.resize ( STRIPES_ACROSS * STRIPES_DOWN );

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		int32_t column = i % STRIPES_ACROSS;
		int32_t row = i / STRIPES_ACROSS;
		int32_t left = column * width / STRIPES_ACROSS;
		int32_t right = ( column + 1 ) * width / STRIPES_ACROSS;
		int32_t top = row * height / STRIPES_DOWN;
		int32_t bottom = ( row + 1 ) * height / STRIPES_DOWN;
		float sum = 0.0f;

		for ( int32_t y = top; y < bottom; y++ ) {

			const uint8_t* at = rgba + ( static_cast < int64_t > ( y ) * width + left ) * 4;

			for ( int32_t x = left; x < right; x++, at += 4 )
				sum += 0.2126f * transfer_now.linear [ at [ 0 ] ] + 0.7152f * transfer_now.linear [ at [ 1 ] ] + 0.0722f * transfer_now.linear [ at [ 2 ] ];

		}

		out [ i ] = sum / static_cast < float > ( ( right - left ) * ( bottom - top ) );

	}

}

void image::stripes_walk ( const stock::list < float >& light, int32_t x, int32_t y, int32_t way, stock::list < uint8_t >& marked ) {

	int32_t across = way == 1 ? 0 : 1;
	int32_t down = way == 0 ? 0 : way == 3 ? -1 : 1;
	stock::list < float > along;
	stock::list < stripe_edge > edges;

	for ( int32_t column = x, row = y; column < STRIPES_ACROSS && row >= 0 && row < STRIPES_DOWN; column += across, row += down )
		along.push ( light [ row * STRIPES_ACROSS + column ] );

	stripes_edges ( along, edges );

	for ( int32_t i = 0; i < edges.count ( ); ) {

		int32_t last = stripes_even ( edges, i );

		if ( last - i + 1 < STRIPES_EDGES ) {

			i++;

			continue;

		}

		for ( int32_t k = edges [ i ].at; k <= edges [ last ].at; k++ )
			marked [ ( y + k * down ) * STRIPES_ACROSS + x + k * across ] = 1;

		i = last;

	}

}

void image::stripes_edges ( const stock::list < float >& along, stock::list < stripe_edge >& out ) {

	float low = along.empty ( ) ? 0.0f : along [ 0 ];
	float high = low;
	int32_t way = 0;

	for ( int32_t i = 1; i < along.count ( ); i++ ) {

		float value = along [ i ];
		bool fell = way >= 0 && high - value >= STRIPES_STEP && value < STRIPES_DARK;
		bool rose = way <= 0 && value - low >= STRIPES_STEP && low < STRIPES_DARK;

		if ( fell || rose ) {

			way = rose ? 1 : -1;
			low = value;
			high = value;
			out.push ( stripe_edge { i, rose } );

			continue;

		}

		low = way > 0 ? low : stock::min ( low, value );
		high = way < 0 ? high : stock::max ( high, value );

	}

}

int32_t image::stripes_even ( const stock::list < stripe_edge >& edges, int32_t from ) {

	int32_t last = from + 2;

	if ( last >= edges.count ( ) )
		return from;

	float pair = static_cast < float > ( edges [ last ].at - edges [ from ].at );

	while ( last + 1 < edges.count ( ) ) {

		float next = static_cast < float > ( edges [ last + 1 ].at - edges [ last - 1 ].at );

		if ( next > pair * STRIPES_EVEN || next * STRIPES_EVEN < pair )
			break;

		last++;

	}

	return last;

}

bool image::stripes_harmful ( const stripe_look& look ) {

	return look.share >= STRIPES_SHARE;

}