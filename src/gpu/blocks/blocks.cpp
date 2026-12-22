#include "gpu/blocks/blocks.h"

gpu::format gpu::blocks_format ( image::block_kind kind, bool srgb ) {

	switch ( kind ) {

		case image::block_kind::COLOR:
		case image::block_kind::COLOR_CUT: return srgb ? format::BC1_SRGB : format::BC1_UNORM;
		case image::block_kind::COLOR_ALPHA: return srgb ? format::BC3_SRGB : format::BC3_UNORM;
		case image::block_kind::ONE: return format::BC4_UNORM;
		case image::block_kind::TWO: return format::BC5_UNORM;
		case image::block_kind::BRIGHT: return format::BC6H_UFLOAT;
		case image::block_kind::BRIGHT_BELOW: return format::BC6H_SFLOAT;
		case image::block_kind::FINE: return srgb ? format::BC7_SRGB : format::BC7_UNORM;
		case image::block_kind::HALVES: return srgb ? format::ETC2_SRGB : format::ETC2_UNORM;
		case image::block_kind::HALVES_ALPHA: return srgb ? format::ETC2_ALPHA_SRGB : format::ETC2_ALPHA_UNORM;
		case image::block_kind::SQUARES: return srgb ? format::ASTC_4X4_SRGB : format::ASTC_4X4_UNORM;
		default: return format::UNDEFINED;

	}

}

image::block_kind gpu::blocks_kind ( format which ) {

	for ( int32_t k = 0; k < static_cast < int32_t > ( image::block_kind::COUNT ); k++ ) {

		image::block_kind kind = static_cast < image::block_kind > ( k );

		if ( which != format::UNDEFINED && ( blocks_format ( kind, false ) == which || blocks_format ( kind, true ) == which ) )
			return kind;

	}

	return image::block_kind::COUNT;

}