#include "image/texels/texels.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"

image::texel_form image::texels_plain ( int32_t channels, int32_t sample_bytes, bool blue_first, bool filler ) {

	texel_form made;

	made.kind = texel_kind::PLAIN;
	made.channels = channels;
	made.sample_bytes = sample_bytes;
	made.blue_first = blue_first;
	made.filler = filler;

	return made;

}

image::texel_form image::texels_halves ( int32_t channels ) {

	texel_form made = texels_plain ( channels, 2 );

	made.kind = texel_kind::HALVES;

	return made;

}

image::texel_form image::texels_masks ( int32_t bytes, uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha ) {

	texel_form made;

	made.kind = texel_kind::MASKS;
	made.channels = alpha ? 4 : 3;
	made.sample_bytes = bytes;
	made.masks [ 0 ] = red;
	made.masks [ 1 ] = green;
	made.masks [ 2 ] = blue;
	made.masks [ 3 ] = alpha;

	return made;

}

image::texel_form image::texels_blocks ( surface_kind kind, int32_t width, int32_t height ) {

	texel_form made;

	made.kind = texel_kind::BLOCKS;
	made.blocks.kind = kind;
	made.blocks.width = width;
	made.blocks.height = height;

	return made;

}

int64_t image::texels_bytes ( const texel_form& form, int32_t width, int32_t height ) {

	if ( form.kind == texel_kind::BLOCKS )
		return surface_bytes ( form.blocks, width, height );

	bool counted = form.kind == texel_kind::PLAIN || form.kind == texel_kind::HALVES;
	int32_t each = counted ? form.channels * form.sample_bytes : form.kind == texel_kind::MASKS ? form.sample_bytes : 4;

	return static_cast < int64_t > ( width ) * height * each;

}

image::layout image::texels_layout ( const texel_form& form ) {

	if ( form.kind == texel_kind::SMALL_FLOATS || form.kind == texel_kind::SHARED_EXPONENT )
		return layout::RGB32F;

	if ( form.kind == texel_kind::MASKS ) {

		bool wide = false;

		for ( uint32_t mask : form.masks )
			wide = wide || __builtin_popcount ( mask ) > 8;

		return layout_make ( form.channels, wide ? sample::BITS16 : sample::BITS8 );

	}

	int32_t channels = form.filler ? 3 : form.channels == 2 ? 3 : form.channels;

	if ( form.kind == texel_kind::HALVES || form.sample_bytes == 4 )
		return layout_make ( channels, sample::FLOAT32 );

	return layout_make ( channels, form.sample_bytes == 2 ? sample::BITS16 : sample::BITS8 );

}

void image::texels_float ( const texel_form& form, const uint8_t* from, float out [ 4 ] ) {

	if ( form.kind == texel_kind::SMALL_FLOATS ) {

		uint32_t bits = stock::read_le32 ( from );

		out [ 0 ] = stock::small_float_to_float ( bits & 0x7ff, 6 );
		out [ 1 ] = stock::small_float_to_float ( ( bits >> 11 ) & 0x7ff, 6 );
		out [ 2 ] = stock::small_float_to_float ( bits >> 22, 5 );

	} else if ( form.kind == texel_kind::SHARED_EXPONENT ) {

		uint32_t bits = stock::read_le32 ( from );
		float scale = stock::scale_exponent ( 1.0f, static_cast < int32_t > ( bits >> 27 ) - 24 );

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = static_cast < float > ( ( bits >> ( c * 9 ) ) & 0x1ff ) * scale;

	} else {

		for ( int32_t c = 0; c < form.channels; c++ )
			out [ c ] = form.kind == texel_kind::HALVES ? stock::half_to_float ( stock::read_le16 ( from + c * 2 ) ) : load_float ( from + c * 4 );

	}

}

void image::texels_whole ( const texel_form& form, const bmp_channel channels [ 4 ], const uint8_t* from, uint16_t out [ 4 ] ) {

	if ( form.kind == texel_kind::MASKS ) {

		uint32_t bits = 0;
		uint64_t most = layout_sample_bytes ( texels_layout ( form ) ) == 2 ? 65535 : 255;

		for ( int32_t i = 0; i < form.sample_bytes; i++ )
			bits |= static_cast < uint32_t > ( from [ i ] ) << ( i * 8 );

		for ( int32_t c = 0; c < form.channels; c++ ) {

			uint64_t full = ( 1ull << channels [ c ].bits ) - 1;

			out [ c ] = full ? static_cast < uint16_t > ( ( ( ( bits & channels [ c ].mask ) >> channels [ c ].shift ) * most + full / 2 ) / full ) : 0;

		}

		return;

	}

	for ( int32_t c = 0; c < form.channels; c++ )
		out [ c ] = form.sample_bytes == 2 ? stock::read_le16 ( from + c * 2 ) : from [ c ];

	if ( form.blue_first )
		stock::swap ( out [ 0 ], out [ 2 ] );

}

image::status image::texels_read ( const uint8_t* data, int64_t size, const texel_form& form, int32_t width, int32_t height, picture& into ) {

	if ( form.kind == texel_kind::NONE )
		return status::UNSUPPORTED;

	if ( form.kind == texel_kind::BLOCKS )
		return surface_read ( data, size, form.blocks, width, height, into );

	if ( !size_allowed ( width, height ) )
		return status::TOO_LARGE;

	if ( size < texels_bytes ( form, width, height ) )
		return status::TRUNCATED;

	bmp_channel channels [ 4 ];

	for ( int32_t c = 0; c < 4; c++ )
		if ( !bmp_channel_make ( form.masks [ c ], channels [ c ] ) )
			return status::BAD_HEADER;

	if ( !into.create ( width, height, texels_layout ( form ) ) )
		return status::NO_MEMORY;

	int64_t each = texels_bytes ( form, 1, 1 );
	int32_t sample_bytes = layout_sample_bytes ( into.form );
	int32_t count = into.channels ( );
	uint8_t* out = into.pixels;

	for ( int64_t i = static_cast < int64_t > ( width ) * height; i > 0; i--, data += each ) {

		float floats [ 4 ] = { };
		uint16_t wholes [ 4 ] = { };

		if ( sample_bytes == 4 )
			texels_float ( form, data, floats );
		else
			texels_whole ( form, channels, data, wholes );

		for ( int32_t c = 0; c < count; c++, out += sample_bytes ) {

			if ( sample_bytes == 4 )
				store_float ( out, floats [ c ] );
			else if ( sample_bytes == 2 )
				store16 ( out, wholes [ c ] );
			else
				*out = static_cast < uint8_t > ( wholes [ c ] );

		}

	}

	into.srgb = sample_bytes < 4;

	return status::OK;

}