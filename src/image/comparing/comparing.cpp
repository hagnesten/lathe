#include "image/comparing/comparing.h"
#include "image/transfer/transfer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/roots/roots.h"
#include "stock/math/scalar/scalar.h"

bool image::comparing_run ( const picture& wanted, const picture& got, const comparing_rules& rules, comparing_result& out, picture* shown ) {

	stock::list < float > seen [ 4 ];
	int64_t off = 0;
	int64_t looked = 0;

	out = comparing_result ( );

	if ( wanted.empty ( ) || wanted.width != got.width || wanted.height != got.height || wanted.form != layout::RGBA8 || got.form != layout::RGBA8 )
		return false;

	if ( shown && !shown->create ( wanted.width, wanted.height, layout::RGBA8 ) )
		return false;

	comparing_blur ( wanted, COMPARING_FINE, seen [ 0 ] );
	comparing_blur ( got, COMPARING_FINE, seen [ 1 ] );
	comparing_blur ( wanted, COMPARING_WIDE, seen [ 2 ] );
	comparing_blur ( got, COMPARING_WIDE, seen [ 3 ] );

	for ( int32_t y = 0; y < wanted.height; y++ ) {

		for ( int32_t x = 0; x < wanted.width; x++ ) {

			int32_t at = ( y * wanted.width + x ) * 3;
			bool left = comparing_left ( rules, x, y );
			float labs [ 4 ] [ 3 ];

			for ( int32_t i = 0; i < 4; i++ )
				comparing_lab ( seen [ i ].data ( ) + at, labs [ i ] );

			float light = labs [ 0 ] [ 0 ] - labs [ 1 ] [ 0 ];
			float red = labs [ 2 ] [ 1 ] - labs [ 3 ] [ 1 ];
			float blue = labs [ 2 ] [ 2 ] - labs [ 3 ] [ 2 ];
			float far = stock::sqrt ( light * light + red * red + blue * blue );

			if ( !left ) {

				looked++;
				off += far > rules.far ? 1 : 0;

			}

			if ( !left && far > out.most ) {

				out.most = far;
				out.x = x;
				out.y = y;

			}

			if ( shown )
				comparing_mark ( wanted, far, rules.far, left, x, y, *shown );

		}

	}

	out.share = looked > 0 ? static_cast < double > ( off ) / static_cast < double > ( looked ) : 0.0;

	return true;

}

bool image::comparing_left ( const comparing_rules& rules, int32_t x, int32_t y ) {

	for ( const comparing_area& one : rules.leave )
		if ( x >= one.x && y >= one.y && x < one.x + one.width && y < one.y + one.height )
			return true;

	return false;

}

void image::comparing_blur ( const picture& from, float spread, stock::list < float >& out ) {

	stock::list < float > across;
	float weights [ COMPARING_REACH * 2 + 1 ];
	float sum = 0.0f;
	int32_t row = from.width * 3;

	for ( int32_t i = -COMPARING_REACH; i <= COMPARING_REACH; i++ ) {

		weights [ i + COMPARING_REACH ] = stock::exp ( -static_cast < float > ( i * i ) / ( 2.0f * spread * spread ) );
		sum += weights [ i + COMPARING_REACH ];

	}

	for ( float& weight : weights )
		weight /= sum;

	across.resize ( row * from.height );
	out.resize ( row * from.height );

	for ( int32_t y = 0; y < from.height; y++ ) {

		const uint8_t* pixels = from.row ( y );

		for ( int32_t x = 0; x < from.width; x++ ) {

			float held [ 3 ] = { };

			for ( int32_t i = -COMPARING_REACH; i <= COMPARING_REACH; i++ ) {

				const uint8_t* pixel = pixels + stock::clamp ( x + i, 0, from.width - 1 ) * 4;

				for ( int32_t c = 0; c < 3; c++ )
					held [ c ] += transfer_now.linear [ pixel [ c ] ] * weights [ i + COMPARING_REACH ];

			}

			for ( int32_t c = 0; c < 3; c++ )
				across [ y * row + x * 3 + c ] = held [ c ];

		}

	}

	for ( int32_t y = 0; y < from.height; y++ ) {

		for ( int32_t i = -COMPARING_REACH; i <= COMPARING_REACH; i++ ) {

			const float* line = across.data ( ) + stock::clamp ( y + i, 0, from.height - 1 ) * row;
			float* into = out.data ( ) + y * row;
			float weight = weights [ i + COMPARING_REACH ];

			for ( int32_t x = 0; x < row; x++ )
				into [ x ] = ( i == -COMPARING_REACH ? 0.0f : into [ x ] ) + line [ x ] * weight;

		}

	}

}

void image::comparing_lab ( const float* linear, float* out ) {

	float l = stock::cbrt ( 0.4122214708f * linear [ 0 ] + 0.5363325363f * linear [ 1 ] + 0.0514459929f * linear [ 2 ] );
	float m = stock::cbrt ( 0.2119034982f * linear [ 0 ] + 0.6806995451f * linear [ 1 ] + 0.1073969566f * linear [ 2 ] );
	float s = stock::cbrt ( 0.0883024619f * linear [ 0 ] + 0.2817188376f * linear [ 1 ] + 0.6299787005f * linear [ 2 ] );

	out [ 0 ] = 0.2104542553f * l + 0.7936177850f * m - 0.0040720468f * s;
	out [ 1 ] = 1.9779984951f * l - 2.4285922050f * m + 0.4505937099f * s;
	out [ 2 ] = 0.0259040371f * l + 0.7827717662f * m - 0.8086757660f * s;

}

void image::comparing_mark ( const picture& wanted, float off, float far, bool left, int32_t x, int32_t y, picture& into ) {

	const uint8_t* from = wanted.row ( y ) + x * 4;
	uint8_t* to = into.row ( y ) + x * 4;
	int32_t gray = ( from [ 0 ] * 2 + from [ 1 ] * 5 + from [ 2 ] ) / 24;
	float strong = stock::clamp ( ( off - far ) * 4.0f, 0.0f, 1.0f );

	to [ 0 ] = static_cast < uint8_t > ( gray );
	to [ 1 ] = static_cast < uint8_t > ( gray );
	to [ 2 ] = static_cast < uint8_t > ( left ? gray + 90 : gray );
	to [ 3 ] = 255;

	if ( left || off <= far )
		return;

	to [ 0 ] = 255;
	to [ 1 ] = static_cast < uint8_t > ( 60.0f + strong * 195.0f );
	to [ 2 ] = static_cast < uint8_t > ( strong * 160.0f );

}