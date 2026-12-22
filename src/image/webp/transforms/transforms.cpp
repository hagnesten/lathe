#include "image/webp/transforms/transforms.h"
#include "image/webp/lossless/lossless.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool image::webp_transform_read ( stock::inflate_bits& bits, int32_t width, int32_t height, webp_transform& out ) {

	uint32_t value = 0;

	if ( !bits.take ( 2, value ) )
		return false;

	out.kind = static_cast < webp_transform_kind > ( value );
	out.width = width;

	if ( out.kind == webp_transform_kind::GREEN )
		return true;

	if ( out.kind != webp_transform_kind::PALETTE ) {

		if ( !bits.take ( 3, value ) )
			return false;

		out.bits = static_cast < int32_t > ( value ) + 2;

		return webp_entropy ( bits, webp_blocks ( width, out.bits ), webp_blocks ( height, out.bits ), false, out.values );

	}

	if ( !bits.take ( 8, value ) )
		return false;

	int32_t colors = static_cast < int32_t > ( value ) + 1;

	out.bits = colors <= 2 ? 3 : colors <= 4 ? 2 : colors <= 16 ? 1 : 0;

	if ( !webp_entropy ( bits, colors, 1, false, out.values ) )
		return false;

	for ( int32_t i = 1; i < colors; i++ )
		out.values [ i ] = webp_add ( out.values [ i ], out.values [ i - 1 ] );

	return true;

}

void image::webp_transform_undo ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels ) {

	switch ( transform.kind ) {

		case webp_transform_kind::PREDICTION:
			webp_undo_prediction ( transform, height, pixels );

			break;

		case webp_transform_kind::COLOR:
			webp_undo_color ( transform, height, pixels );

			break;

		case webp_transform_kind::GREEN:
			for ( uint32_t& pixel : pixels )
				pixel = webp_add ( pixel, ( pixel >> 8 & 255 ) * 0x00010001u );

			break;

		case webp_transform_kind::PALETTE:
			webp_undo_palette ( transform, height, pixels );

			break;

	}

}

void image::webp_undo_prediction ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels ) {

	int32_t across = webp_blocks ( transform.width, transform.bits );
	uint32_t* pixel = pixels.data ( );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < transform.width; x++, pixel++ ) {

			int32_t mode = static_cast < int32_t > ( transform.values [ ( y >> transform.bits ) * across + ( x >> transform.bits ) ] >> 8 & 15 );
			uint32_t guess = WEBP_OPAQUE;

			if ( x == 0 && y > 0 )
				guess = pixel [ -transform.width ];
			else if ( x > 0 )
				guess = y == 0 ? pixel [ -1 ] : webp_guess ( mode, pixel [ -1 ], pixel - transform.width );

			*pixel = webp_add ( *pixel, guess );

		}

	}

}

void image::webp_undo_color ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels ) {

	int32_t across = webp_blocks ( transform.width, transform.bits );
	uint32_t* pixel = pixels.data ( );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < transform.width; x++, pixel++ ) {

			uint32_t factors = transform.values [ ( y >> transform.bits ) * across + ( x >> transform.bits ) ];
			uint32_t green = *pixel >> 8;
			uint32_t red = ( ( *pixel >> 16 ) + static_cast < uint32_t > ( webp_shift ( factors, green ) ) ) & 255;
			uint32_t blue = ( *pixel + static_cast < uint32_t > ( webp_shift ( factors >> 8, green ) + webp_shift ( factors >> 16, red ) ) ) & 255;

			*pixel = ( *pixel & 0xFF00FF00u ) | red << 16 | blue;

		}

	}

}

void image::webp_undo_palette ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels ) {

	int32_t across = webp_blocks ( transform.width, transform.bits );
	int32_t depth = 8 >> transform.bits;
	int32_t inside = ( 1 << transform.bits ) - 1;
	stock::list < uint32_t > out;

	out.reserve ( transform.width * height );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < transform.width; x++ ) {

			uint32_t packed = pixels [ y * across + ( x >> transform.bits ) ] >> 8 & 255;
			int32_t index = static_cast < int32_t > ( packed >> ( ( x & inside ) * depth ) & ( ( 1u << depth ) - 1u ) );

			out.push ( index < transform.values.count ( ) ? static_cast < uint32_t > ( transform.values [ index ] ) : 0u );

		}

	}

	pixels = stock::move ( out );

}

uint32_t image::webp_guess ( int32_t mode, uint32_t left, const uint32_t* above ) {

	uint32_t corner = above [ -1 ];
	uint32_t top = above [ 0 ];
	uint32_t right = above [ 1 ];

	switch ( mode ) {

		case 1:
			return left;

		case 2:
			return top;

		case 3:
			return right;

		case 4:
			return corner;

		case 5:
			return webp_average ( webp_average ( left, right ), top );

		case 6:
			return webp_average ( left, corner );

		case 7:
			return webp_average ( left, top );

		case 8:
			return webp_average ( corner, top );

		case 9:
			return webp_average ( top, right );

		case 10:
			return webp_average ( webp_average ( left, corner ), webp_average ( top, right ) );

		case 11:
			return webp_nearer ( left, top, corner );

		case 12:
			return webp_slope ( left, top, corner );

		case 13:
			return webp_half_slope ( webp_average ( left, top ), corner );

		default:
			return WEBP_OPAQUE;

	}

}

uint32_t image::webp_add ( uint32_t a, uint32_t b ) {

	return ( ( ( a & 0xFF00FF00u ) + ( b & 0xFF00FF00u ) ) & 0xFF00FF00u ) | ( ( ( a & 0x00FF00FFu ) + ( b & 0x00FF00FFu ) ) & 0x00FF00FFu );

}

uint32_t image::webp_average ( uint32_t a, uint32_t b ) {

	return ( ( a ^ b ) >> 1 & 0x7F7F7F7Fu ) + ( a & b );

}

uint32_t image::webp_nearer ( uint32_t left, uint32_t above, uint32_t corner ) {

	int32_t from_left = 0;
	int32_t from_above = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 ) {

		int32_t c = static_cast < int32_t > ( corner >> shift & 255 );

		from_left += stock::abs ( static_cast < int32_t > ( above >> shift & 255 ) - c );
		from_above += stock::abs ( static_cast < int32_t > ( left >> shift & 255 ) - c );

	}

	return from_left < from_above ? left : above;

}

uint32_t image::webp_slope ( uint32_t left, uint32_t above, uint32_t corner ) {

	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 )
		made |= static_cast < uint32_t > ( stock::clamp ( static_cast < int32_t > ( left >> shift & 255 ) + static_cast < int32_t > ( above >> shift & 255 ) - static_cast < int32_t > ( corner >> shift & 255 ), 0, 255 ) ) << shift;

	return made;

}

uint32_t image::webp_half_slope ( uint32_t middle, uint32_t corner ) {

	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 32; shift += 8 ) {

		int32_t m = static_cast < int32_t > ( middle >> shift & 255 );

		made |= static_cast < uint32_t > ( stock::clamp ( m + ( m - static_cast < int32_t > ( corner >> shift & 255 ) ) / 2, 0, 255 ) ) << shift;

	}

	return made;

}

int32_t image::webp_shift ( uint32_t factor, uint32_t channel ) {

	return static_cast < int8_t > ( factor ) * static_cast < int8_t > ( channel ) >> 5;

}