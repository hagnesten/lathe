#include "image/blocks/packing/packing.h"
#include "image/blocks/astc/texels/texels.h"
#include "image/blocks/bc6/bc6.h"
#include "image/blocks/bc7/bc7.h"
#include "image/blocks/bright/bright.h"
#include "image/blocks/colors/colors.h"
#include "image/blocks/etc/etc.h"
#include "image/blocks/halves/halves.h"
#include "image/blocks/pairs/pairs.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/half/half.h"

int32_t image::packing_block_bytes ( block_kind kind ) {

	return kind == block_kind::COLOR || kind == block_kind::COLOR_CUT || kind == block_kind::ONE || kind == block_kind::HALVES ? 8 : 16;

}

int64_t image::packing_bytes ( block_kind kind, int32_t width, int32_t height ) {

	return static_cast < int64_t > ( ( width + 3 ) / 4 ) * ( ( height + 3 ) / 4 ) * packing_block_bytes ( kind );

}

bool image::packing_is_bright ( block_kind kind ) {

	return kind == block_kind::BRIGHT || kind == block_kind::BRIGHT_BELOW;

}

void image::packing_block ( const picture& from, block_kind kind, effort care, const square_shapes& shapes, int32_t x, int32_t y, uint8_t* out ) {

	uint8_t shown [ BLOCK_PIXELS * 4 ];
	uint16_t light [ BLOCK_PIXELS * 4 ];

	for ( int32_t i = 0; i < BLOCK_PIXELS; i++ ) {

		const uint8_t* pixel = from.row ( stock::min ( y + i / 4, from.height - 1 ) ) + stock::min ( x + i % 4, from.width - 1 ) * from.pixel_bytes ( );

		for ( int32_t c = 0; c < 4; c++ ) {

			if ( packing_is_bright ( kind ) )
				light [ i * 4 + c ] = stock::half_from_float ( load_float ( pixel + c * 4 ) );
			else
				shown [ i * 4 + c ] = pixel [ c ];

		}

	}

	switch ( kind ) {

		case block_kind::COLOR_ALPHA:

			pairs_single_encode ( shown + 3, 4, out );
			pairs_color_encode ( shown, false, out + 8 );

			break;

		case block_kind::TWO:

			pairs_single_encode ( shown, 4, out );
			pairs_single_encode ( shown + 1, 4, out + 8 );

			break;

		case block_kind::HALVES_ALPHA:

			halves_alpha_encode ( shown + 3, 4, out );
			halves_color_encode ( shown, care, out + 8 );

			break;

		case block_kind::HALVES: halves_color_encode ( shown, care, out ); break;
		case block_kind::ONE: pairs_single_encode ( shown, 4, out ); break;
		case block_kind::BRIGHT: bright_encode ( light, false, care, out ); break;
		case block_kind::BRIGHT_BELOW: bright_encode ( light, true, care, out ); break;
		case block_kind::FINE: modes_encode ( shown, care, out ); break;
		case block_kind::SQUARES: squares_encode ( shown, shapes, care, out ); break;
		default: pairs_color_encode ( shown, kind == block_kind::COLOR_CUT, out ); break;

	}

}

void image::packing_rows ( const picture& from, block_kind kind, effort care, int32_t first, int32_t count, uint8_t* out ) {

	int32_t across = ( from.width + 3 ) / 4;
	int32_t size = packing_block_bytes ( kind );
	square_shapes shapes ( kind == block_kind::SQUARES );

	for ( int32_t y = first; y < first + count; y++ )
		for ( int32_t x = 0; x < across; x++ )
			packing_block ( from, kind, care, shapes, x * 4, y * 4, out + ( static_cast < int64_t > ( y ) * across + x ) * size );

}

bool image::packing_pack ( const picture& from, block_kind kind, effort care, stock::list < uint8_t >& out ) {

	int64_t size = packing_bytes ( kind, from.width, from.height );

	if ( from.empty ( ) || from.form != ( packing_is_bright ( kind ) ? layout::RGBA32F : layout::RGBA8 ) || size > LATHE_INT32_MOST )
		return false;

	out.resize ( static_cast < int32_t > ( size ) );
	packing_rows ( from, kind, care, 0, ( from.height + 3 ) / 4, out.data ( ) );

	return true;

}

void image::packing_unblock ( const uint8_t* from, block_kind kind, uint16_t* rgba ) {

	for ( int32_t i = 0; i < BLOCK_PIXELS * 4; i++ )
		rgba [ i ] = i % 4 == 3 ? 255 : 0;

	switch ( kind ) {

		case block_kind::COLOR_ALPHA:

			bc1_colors ( from + 8, false, rgba );
			bc3_ramp ( from, 3, rgba );

			break;

		case block_kind::TWO:

			bc3_ramp ( from, 0, rgba );
			bc3_ramp ( from + 8, 1, rgba );

			break;

		case block_kind::BRIGHT:
		case block_kind::BRIGHT_BELOW: bc6_block ( from, bc6_layouts ( ), kind == block_kind::BRIGHT_BELOW, rgba ); break;
		case block_kind::HALVES_ALPHA:

			etc_colors ( from + 8, false, rgba );
			etc_alphas ( from, rgba );

			break;

		case block_kind::HALVES: etc_colors ( from, false, rgba ); break;
		case block_kind::ONE: bc3_ramp ( from, 0, rgba ); break;
		case block_kind::FINE: bc7_block ( from, rgba ); break;
		case block_kind::SQUARES: astc_block ( from, 4, 4, astc_finish::LINEAR, rgba ); break;
		default: bc1_colors ( from, true, rgba ); break;

	}

}