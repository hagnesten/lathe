#include "gpu/formats/formats.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/memory/bytes/bytes.h"

constinit const gpu::format_facts gpu::format_table [ static_cast < int32_t > ( gpu::format::COUNT ) ] = {

	{ "undefined", 0, 1, 1, 0, 0, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "r8_unorm", 1, 1, 1, 1, 8, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "r8_snorm", 1, 1, 1, 1, 8, format_number::SNORM, format_packing::CHANNELS, false, false, false },
	{ "r8_uint", 1, 1, 1, 1, 8, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "r8_sint", 1, 1, 1, 1, 8, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rg8_unorm", 2, 1, 1, 2, 8, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "rg8_snorm", 2, 1, 1, 2, 8, format_number::SNORM, format_packing::CHANNELS, false, false, false },
	{ "rg8_uint", 2, 1, 1, 2, 8, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rg8_sint", 2, 1, 1, 2, 8, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rgba8_unorm", 4, 1, 1, 4, 8, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "rgba8_snorm", 4, 1, 1, 4, 8, format_number::SNORM, format_packing::CHANNELS, false, false, false },
	{ "rgba8_uint", 4, 1, 1, 4, 8, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rgba8_sint", 4, 1, 1, 4, 8, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rgba8_srgb", 4, 1, 1, 4, 8, format_number::SRGB, format_packing::CHANNELS, false, false, false },
	{ "bgra8_unorm", 4, 1, 1, 4, 8, format_number::UNORM, format_packing::CHANNELS, true, false, false },
	{ "bgra8_srgb", 4, 1, 1, 4, 8, format_number::SRGB, format_packing::CHANNELS, true, false, false },
	{ "rgb10a2_unorm", 4, 1, 1, 4, 10, format_number::UNORM, format_packing::RGB10A2, false, false, false },
	{ "rgb10a2_uint", 4, 1, 1, 4, 10, format_number::UINT, format_packing::RGB10A2, false, false, false },
	{ "r16_unorm", 2, 1, 1, 1, 16, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "r16_snorm", 2, 1, 1, 1, 16, format_number::SNORM, format_packing::CHANNELS, false, false, false },
	{ "r16_uint", 2, 1, 1, 1, 16, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "r16_sint", 2, 1, 1, 1, 16, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "r16_float", 2, 1, 1, 1, 16, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "rg16_unorm", 4, 1, 1, 2, 16, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "rg16_snorm", 4, 1, 1, 2, 16, format_number::SNORM, format_packing::CHANNELS, false, false, false },
	{ "rg16_uint", 4, 1, 1, 2, 16, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rg16_sint", 4, 1, 1, 2, 16, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rg16_float", 4, 1, 1, 2, 16, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "rgba16_unorm", 8, 1, 1, 4, 16, format_number::UNORM, format_packing::CHANNELS, false, false, false },
	{ "rgba16_snorm", 8, 1, 1, 4, 16, format_number::SNORM, format_packing::CHANNELS, false, false, false },
	{ "rgba16_uint", 8, 1, 1, 4, 16, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rgba16_sint", 8, 1, 1, 4, 16, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rgba16_float", 8, 1, 1, 4, 16, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "r32_uint", 4, 1, 1, 1, 32, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "r32_sint", 4, 1, 1, 1, 32, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "r32_float", 4, 1, 1, 1, 32, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "rg32_uint", 8, 1, 1, 2, 32, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rg32_sint", 8, 1, 1, 2, 32, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rg32_float", 8, 1, 1, 2, 32, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "rgb32_uint", 12, 1, 1, 3, 32, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rgb32_sint", 12, 1, 1, 3, 32, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rgb32_float", 12, 1, 1, 3, 32, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "rgba32_uint", 16, 1, 1, 4, 32, format_number::UINT, format_packing::CHANNELS, false, false, false },
	{ "rgba32_sint", 16, 1, 1, 4, 32, format_number::SINT, format_packing::CHANNELS, false, false, false },
	{ "rgba32_float", 16, 1, 1, 4, 32, format_number::FLOAT, format_packing::CHANNELS, false, false, false },
	{ "rg11b10_float", 4, 1, 1, 3, 11, format_number::UFLOAT, format_packing::RG11B10, false, false, false },
	{ "rgb9e5_float", 4, 1, 1, 3, 9, format_number::UFLOAT, format_packing::RGB9E5, false, false, false },
	{ "d16_unorm", 2, 1, 1, 1, 16, format_number::DEPTH, format_packing::DEPTH_STENCIL, false, true, false },
	{ "d32_float", 4, 1, 1, 1, 32, format_number::DEPTH, format_packing::DEPTH_STENCIL, false, true, false },
	{ "d24_unorm_s8_uint", 4, 1, 1, 2, 24, format_number::DEPTH, format_packing::DEPTH_STENCIL, false, true, true },
	{ "d32_float_s8_uint", 8, 1, 1, 2, 32, format_number::DEPTH, format_packing::DEPTH_STENCIL, false, true, true },
	{ "bc1_unorm", 8, 4, 4, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "bc1_srgb", 8, 4, 4, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false },
	{ "bc2_unorm", 16, 4, 4, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "bc2_srgb", 16, 4, 4, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false },
	{ "bc3_unorm", 16, 4, 4, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "bc3_srgb", 16, 4, 4, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false },
	{ "bc4_unorm", 8, 4, 4, 1, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "bc4_snorm", 8, 4, 4, 1, 0, format_number::SNORM, format_packing::BLOCKS, false, false, false },
	{ "bc5_unorm", 16, 4, 4, 2, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "bc5_snorm", 16, 4, 4, 2, 0, format_number::SNORM, format_packing::BLOCKS, false, false, false },
	{ "bc6h_ufloat", 16, 4, 4, 3, 0, format_number::UFLOAT, format_packing::BLOCKS, false, false, false },
	{ "bc6h_sfloat", 16, 4, 4, 3, 0, format_number::FLOAT, format_packing::BLOCKS, false, false, false },
	{ "bc7_unorm", 16, 4, 4, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "bc7_srgb", 16, 4, 4, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false },
	{ "astc_4x4_unorm", 16, 4, 4, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "astc_4x4_srgb", 16, 4, 4, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false },
	{ "astc_6x6_unorm", 16, 6, 6, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "astc_6x6_srgb", 16, 6, 6, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false },
	{ "astc_8x8_unorm", 16, 8, 8, 4, 0, format_number::UNORM, format_packing::BLOCKS, false, false, false },
	{ "astc_8x8_srgb", 16, 8, 8, 4, 0, format_number::SRGB, format_packing::BLOCKS, false, false, false }

};

const gpu::format_facts& gpu::format_about ( format which ) {

	int32_t at = static_cast < int32_t > ( which );

	return format_table [ at >= 0 && at < static_cast < int32_t > ( format::COUNT ) ? at : 0 ];

}

const char* gpu::format_name ( format which ) {

	return format_about ( which ).name;

}

bool gpu::format_compressed ( format which ) {

	return format_about ( which ).packing == format_packing::BLOCKS;

}

bool gpu::format_is_depth ( format which ) {

	return format_about ( which ).depth;

}

bool gpu::format_is_integer ( format which ) {

	format_number number = format_about ( which ).number;

	return number == format_number::UINT || number == format_number::SINT;

}

gpu::format gpu::format_srgb_pair ( format which ) {

	switch ( which ) {

		case format::RGBA8_UNORM: return format::RGBA8_SRGB;
		case format::RGBA8_SRGB: return format::RGBA8_UNORM;
		case format::BGRA8_UNORM: return format::BGRA8_SRGB;
		case format::BGRA8_SRGB: return format::BGRA8_UNORM;
		case format::BC1_UNORM: return format::BC1_SRGB;
		case format::BC1_SRGB: return format::BC1_UNORM;
		case format::BC2_UNORM: return format::BC2_SRGB;
		case format::BC2_SRGB: return format::BC2_UNORM;
		case format::BC3_UNORM: return format::BC3_SRGB;
		case format::BC3_SRGB: return format::BC3_UNORM;
		case format::BC7_UNORM: return format::BC7_SRGB;
		case format::BC7_SRGB: return format::BC7_UNORM;
		case format::ASTC_4X4_UNORM: return format::ASTC_4X4_SRGB;
		case format::ASTC_4X4_SRGB: return format::ASTC_4X4_UNORM;
		case format::ASTC_6X6_UNORM: return format::ASTC_6X6_SRGB;
		case format::ASTC_6X6_SRGB: return format::ASTC_6X6_UNORM;
		case format::ASTC_8X8_UNORM: return format::ASTC_8X8_SRGB;
		case format::ASTC_8X8_SRGB: return format::ASTC_8X8_UNORM;
		default: return which;

	}

}

int64_t gpu::format_row_bytes ( format which, int32_t width ) {

	const format_facts& facts = format_about ( which );
	int64_t blocks = ( static_cast < int64_t > ( width ) + facts.block_width - 1 ) / facts.block_width;

	return blocks * facts.block_bytes;

}

int64_t gpu::format_area_bytes ( format which, int32_t width, int32_t height ) {

	const format_facts& facts = format_about ( which );
	int64_t rows = ( static_cast < int64_t > ( height ) + facts.block_height - 1 ) / facts.block_height;

	return rows * format_row_bytes ( which, width );

}

uint32_t gpu::format_unorm ( float value, int32_t bits ) {

	double most = static_cast < double > ( ( 1ull << bits ) - 1ull );
	double scaled = stock::clamp ( static_cast < double > ( value ), 0.0, 1.0 ) * most;

	return static_cast < uint32_t > ( stock::round_even ( scaled ) );

}

int32_t gpu::format_snorm ( float value, int32_t bits ) {

	double most = static_cast < double > ( ( 1ll << ( bits - 1 ) ) - 1ll );
	double scaled = stock::clamp ( static_cast < double > ( value ), -1.0, 1.0 ) * most;

	return static_cast < int32_t > ( stock::round_even ( scaled ) );

}

float gpu::format_srgb_encode ( float linear ) {

	double value = stock::clamp ( static_cast < double > ( linear ), 0.0, 1.0 );

	if ( value <= 0.0031308 )
		return static_cast < float > ( value * 12.92 );

	return static_cast < float > ( 1.055 * stock::pow ( value, 1.0 / 2.4 ) - 0.055 );

}

bool gpu::format_encode ( format which, const clear_value& value, uint8_t* out ) {

	const format_facts& facts = format_about ( which );

	stock::bytes_zero ( out, facts.block_bytes );

	if ( facts.packing == format_packing::BLOCKS || facts.depth || which == format::UNDEFINED )
		return false;

	if ( facts.packing == format_packing::RGB10A2 ) {

		uint32_t packed = 0;

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t bits = c < 3 ? 10 : 2;
			uint32_t part = facts.number == format_number::UINT ? value.natural [ c ] & ( ( 1u << bits ) - 1u ) : format_unorm ( value.real [ c ], bits );

			packed |= part << ( c * 10 );

		}

		stock::bytes_copy ( out, &packed, 4 );

		return true;

	}

	if ( facts.packing == format_packing::RG11B10 ) {

		uint32_t packed = stock::small_float_from_float ( value.real [ 0 ], 6 ) | ( stock::small_float_from_float ( value.real [ 1 ], 6 ) << 11 ) | ( stock::small_float_from_float ( value.real [ 2 ], 5 ) << 22 );

		stock::bytes_copy ( out, &packed, 4 );

		return true;

	}

	if ( facts.packing == format_packing::RGB9E5 ) {

		double most_value = 65408.0;
		double r = stock::clamp ( static_cast < double > ( value.real [ 0 ] ), 0.0, most_value );
		double g = stock::clamp ( static_cast < double > ( value.real [ 1 ] ), 0.0, most_value );
		double b = stock::clamp ( static_cast < double > ( value.real [ 2 ] ), 0.0, most_value );
		double largest = stock::max ( r, stock::max ( g, b ) );
		int32_t shared = 0;

		if ( largest > 0.0 ) {

			int32_t exponent = 0;

			stock::split_exponent ( largest, exponent );
			shared = stock::max < int32_t > ( -16, exponent - 1 ) + 1 + 15;

		}

		double scale = stock::scale_exponent ( 1.0, shared - 15 - 9 );

		if ( static_cast < uint32_t > ( stock::floor ( largest / scale + 0.5 ) ) == 512u ) {

			shared++;
			scale *= 2.0;

		}

		uint32_t packed = static_cast < uint32_t > ( stock::floor ( r / scale + 0.5 ) ) | ( static_cast < uint32_t > ( stock::floor ( g / scale + 0.5 ) ) << 9 ) | ( static_cast < uint32_t > ( stock::floor ( b / scale + 0.5 ) ) << 18 ) | ( static_cast < uint32_t > ( shared ) << 27 );

		stock::bytes_copy ( out, &packed, 4 );

		return true;

	}

	int32_t bytes = facts.channel_bits / 8;

	for ( int32_t c = 0; c < facts.channels; c++ ) {

		int32_t source = facts.swizzled && c < 3 ? 2 - c : c;
		uint32_t word = 0;

		switch ( facts.number ) {

			case format_number::UNORM:

				word = format_unorm ( value.real [ source ], facts.channel_bits );

				break;

			case format_number::SRGB:

				word = format_unorm ( source < 3 ? format_srgb_encode ( value.real [ source ] ) : value.real [ source ], facts.channel_bits );

				break;

			case format_number::SNORM:

				word = static_cast < uint32_t > ( format_snorm ( value.real [ source ], facts.channel_bits ) );

				break;

			case format_number::UINT:

				word = value.natural [ source ];

				break;

			case format_number::SINT:

				word = static_cast < uint32_t > ( value.whole [ source ] );

				break;

			case format_number::FLOAT:

				word = bytes == 2 ? static_cast < uint32_t > ( stock::half_from_float ( value.real [ source ] ) ) : stock::float_bits ( value.real [ source ] );

				break;

			default:

				return false;

		}

		stock::bytes_copy ( out + c * bytes, &word, bytes );

	}

	return true;

}

bool gpu::format_encode_depth ( format which, float depth, uint8_t* out ) {

	switch ( which ) {

		case format::D16_UNORM: {

			uint16_t word = static_cast < uint16_t > ( format_unorm ( depth, 16 ) );

			stock::bytes_copy ( out, &word, 2 );

			return true;

		}

		case format::D24_UNORM_S8_UINT: {

			uint32_t word = format_unorm ( depth, 24 );

			stock::bytes_copy ( out, &word, 4 );

			return true;

		}

		case format::D32_FLOAT:
		case format::D32_FLOAT_S8_UINT: {

			float word = depth;

			stock::bytes_copy ( out, &word, 4 );

			return true;

		}

		default:

			return false;

	}

}