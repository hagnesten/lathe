#include "image/blocks/surface/surface.h"
#include "image/blocks/astc/texels/texels.h"
#include "image/blocks/bc6/bc6.h"
#include "image/blocks/bc7/bc7.h"
#include "image/blocks/colors/colors.h"
#include "image/blocks/etc/etc.h"
#include "image/blocks/uastc/uastc.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"

int32_t image::surface_block_bytes ( surface_kind kind ) {

	switch ( kind ) {

		case surface_kind::BC1:
		case surface_kind::BC4:
		case surface_kind::BC4_SIGNED:
		case surface_kind::ETC:
		case surface_kind::ETC_HOLES:
		case surface_kind::ETC_ONE:
		case surface_kind::ETC_ONE_SIGNED:
			return 8;

		default:
			return 16;

	}

}

image::layout image::surface_layout ( surface_kind kind ) {

	switch ( kind ) {

		case surface_kind::BC4:
		case surface_kind::BC4_SIGNED:
			return layout::GRAY8;

		case surface_kind::BC5:
		case surface_kind::BC5_SIGNED:
		case surface_kind::ETC:
			return layout::RGB8;

		case surface_kind::ETC_ONE:
		case surface_kind::ETC_ONE_SIGNED:
			return layout::GRAY16;

		case surface_kind::ETC_TWO:
		case surface_kind::ETC_TWO_SIGNED:
			return layout::RGB16;

		case surface_kind::BC6:
		case surface_kind::BC6_SIGNED:
			return layout::RGB32F;

		case surface_kind::ASTC_HALVES:
			return layout::RGBA32F;

		default:
			return layout::RGBA8;

	}

}

int64_t image::surface_bytes ( const surface_form& form, int32_t width, int32_t height ) {

	int64_t across = ( static_cast < int64_t > ( width ) + form.width - 1 ) / form.width;
	int64_t down = ( static_cast < int64_t > ( height ) + form.height - 1 ) / form.height;

	return across * down * surface_block_bytes ( form.kind );

}

void image::surface_blue ( uint16_t* rgba, int32_t most ) {

	float half = static_cast < float > ( most ) * 0.5f;

	for ( int32_t i = 0; i < 16; i++ ) {

		float x = static_cast < float > ( rgba [ i * 4 ] ) / half - 1.0f;
		float y = static_cast < float > ( rgba [ i * 4 + 1 ] ) / half - 1.0f;
		float z = stock::sqrt ( stock::max ( 1.0f - x * x - y * y, 0.0f ) );

		rgba [ i * 4 + 2 ] = static_cast < uint16_t > ( ( z + 1.0f ) * half + 0.5f );

	}

}

image::status image::surface_read ( const uint8_t* data, int64_t size, const surface_form& form, int32_t width, int32_t height, picture& into ) {

	if ( form.kind == surface_kind::NONE )
		return status::UNSUPPORTED;

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	if ( size < surface_bytes ( form, width, height ) )
		return status::TRUNCATED;

	if ( !into.create ( width, height, surface_layout ( form.kind ) ) )
		return status::NO_MEMORY;

	bc6_layouts layouts;
	uint16_t rgba [ SURFACE_TEXELS_MOST * 4 ];
	int32_t channels = into.channels ( );
	int32_t sample_bytes = layout_sample_bytes ( into.form );

	for ( int32_t top = 0; top < height; top += form.height )
		for ( int32_t left = 0; left < width; left += form.width ) {

			switch ( form.kind ) {

				case surface_kind::BC1:
					bc1_colors ( data, true, rgba );
					break;

				case surface_kind::BC2:
					bc1_colors ( data + 8, false, rgba );
					bc2_alphas ( data, rgba );
					break;

				case surface_kind::BC3:
					bc1_colors ( data + 8, false, rgba );
					bc3_ramp ( data, 3, rgba );
					break;

				case surface_kind::BC4:
					bc3_ramp ( data, 0, rgba );
					break;

				case surface_kind::BC4_SIGNED:
					bc4_signed_ramp ( data, 0, rgba );
					break;

				case surface_kind::BC5:
					bc3_ramp ( data, 0, rgba );
					bc3_ramp ( data + 8, 1, rgba );
					surface_blue ( rgba, 255 );
					break;

				case surface_kind::BC5_SIGNED:
					bc4_signed_ramp ( data, 0, rgba );
					bc4_signed_ramp ( data + 8, 1, rgba );
					surface_blue ( rgba, 255 );
					break;

				case surface_kind::BC6:
				case surface_kind::BC6_SIGNED:
					bc6_block ( data, layouts, form.kind == surface_kind::BC6_SIGNED, rgba );
					break;

				case surface_kind::BC7:
					bc7_block ( data, rgba );
					break;

				case surface_kind::ETC:
				case surface_kind::ETC_HOLES:
					etc_colors ( data, form.kind == surface_kind::ETC_HOLES, rgba );
					break;

				case surface_kind::ETC_ALPHA:
					etc_colors ( data + 8, false, rgba );
					etc_alphas ( data, rgba );
					break;

				case surface_kind::ETC_ONE:
				case surface_kind::ETC_ONE_SIGNED:
					etc_eleven_bits ( data, 0, form.kind == surface_kind::ETC_ONE_SIGNED, rgba );
					break;

				case surface_kind::ETC_TWO:
				case surface_kind::ETC_TWO_SIGNED:
					etc_eleven_bits ( data, 0, form.kind == surface_kind::ETC_TWO_SIGNED, rgba );
					etc_eleven_bits ( data + 8, 1, form.kind == surface_kind::ETC_TWO_SIGNED, rgba );
					surface_blue ( rgba, 65535 );
					break;

				case surface_kind::UASTC:
					uastc_block ( data, rgba );
					break;

				default:
					astc_block ( data, form.width, form.height, form.kind == surface_kind::ASTC_HALVES ? astc_finish::HALVES : form.kind == surface_kind::ASTC_SCREEN ? astc_finish::SCREEN : astc_finish::LINEAR, rgba );
					break;

			}

			data += surface_block_bytes ( form.kind );

			int32_t rows = stock::min ( form.height, height - top );
			int32_t columns = stock::min ( form.width, width - left );

			for ( int32_t y = 0; y < rows; y++ ) {

				uint8_t* out = into.row ( top + y ) + static_cast < int64_t > ( left ) * into.pixel_bytes ( );

				for ( int32_t x = 0; x < columns; x++ )
					for ( int32_t c = 0; c < channels; c++, out += sample_bytes ) {

						uint16_t value = rgba [ ( y * form.width + x ) * 4 + c ];

						if ( sample_bytes == 1 )
							*out = static_cast < uint8_t > ( value );
						else if ( sample_bytes == 2 )
							store16 ( out, value );
						else
							store_float ( out, stock::half_to_float ( value ) );

					}

			}

		}

	into.srgb = sample_bytes < 4;

	return status::OK;

}