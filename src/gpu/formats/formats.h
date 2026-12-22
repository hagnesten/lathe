#pragma once

#include "stock/essentials/integers/integers.h"

namespace gpu {

	enum class format : int32_t {

		UNDEFINED,
		R8_UNORM,
		R8_SNORM,
		R8_UINT,
		R8_SINT,
		RG8_UNORM,
		RG8_SNORM,
		RG8_UINT,
		RG8_SINT,
		RGBA8_UNORM,
		RGBA8_SNORM,
		RGBA8_UINT,
		RGBA8_SINT,
		RGBA8_SRGB,
		BGRA8_UNORM,
		BGRA8_SRGB,
		RGB10A2_UNORM,
		RGB10A2_UINT,
		R16_UNORM,
		R16_SNORM,
		R16_UINT,
		R16_SINT,
		R16_FLOAT,
		RG16_UNORM,
		RG16_SNORM,
		RG16_UINT,
		RG16_SINT,
		RG16_FLOAT,
		RGBA16_UNORM,
		RGBA16_SNORM,
		RGBA16_UINT,
		RGBA16_SINT,
		RGBA16_FLOAT,
		R32_UINT,
		R32_SINT,
		R32_FLOAT,
		RG32_UINT,
		RG32_SINT,
		RG32_FLOAT,
		RGB32_UINT,
		RGB32_SINT,
		RGB32_FLOAT,
		RGBA32_UINT,
		RGBA32_SINT,
		RGBA32_FLOAT,
		RG11B10_FLOAT,
		RGB9E5_FLOAT,
		D16_UNORM,
		D32_FLOAT,
		D24_UNORM_S8_UINT,
		D32_FLOAT_S8_UINT,
		BC1_UNORM,
		BC1_SRGB,
		BC2_UNORM,
		BC2_SRGB,
		BC3_UNORM,
		BC3_SRGB,
		BC4_UNORM,
		BC4_SNORM,
		BC5_UNORM,
		BC5_SNORM,
		BC6H_UFLOAT,
		BC6H_SFLOAT,
		BC7_UNORM,
		BC7_SRGB,
		ETC2_UNORM,
		ETC2_SRGB,
		ETC2_ALPHA_UNORM,
		ETC2_ALPHA_SRGB,
		ASTC_4X4_UNORM,
		ASTC_4X4_SRGB,
		ASTC_6X6_UNORM,
		ASTC_6X6_SRGB,
		ASTC_8X8_UNORM,
		ASTC_8X8_SRGB,
		COUNT

	};

	enum class format_number : int32_t {

		UNORM,
		SNORM,
		UINT,
		SINT,
		FLOAT,
		UFLOAT,
		SRGB,
		DEPTH

	};

	enum class format_packing : int32_t {

		CHANNELS,
		RGB10A2,
		RG11B10,
		RGB9E5,
		DEPTH_STENCIL,
		BLOCKS

	};

	struct format_facts {

		const char* name = "";
		int32_t block_bytes = 0;
		int32_t block_width = 1;
		int32_t block_height = 1;
		int32_t channels = 0;
		int32_t channel_bits = 0;
		format_number number = format_number::UNORM;
		format_packing packing = format_packing::CHANNELS;
		bool swizzled = false;
		bool depth = false;
		bool stencil = false;

	};

	struct clear_value {

		float real [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t whole [ 4 ] = { 0, 0, 0, 0 };
		uint32_t natural [ 4 ] = { 0, 0, 0, 0 };
		float depth = 0.0f;
		uint32_t stencil = 0;

	};

	extern const format_facts format_table [ static_cast < int32_t > ( format::COUNT ) ];

	const format_facts& format_about ( format which );

	const char* format_name ( format which );

	bool format_compressed ( format which );

	bool format_is_depth ( format which );

	bool format_is_integer ( format which );

	format format_srgb_pair ( format which );

	int64_t format_row_bytes ( format which, int32_t width );

	int64_t format_area_bytes ( format which, int32_t width, int32_t height );

	bool format_encode ( format which, const clear_value& value, uint8_t* out );

	bool format_encode_depth ( format which, float depth, uint8_t* out );

	uint32_t format_unorm ( float value, int32_t bits );

	int32_t format_snorm ( float value, int32_t bits );

	float format_srgb_encode ( float linear );

	float format_srgb_decode ( float stored );

	void format_srgb_light ( const float* shown, float* out );

	bool format_decode ( format which, const uint8_t* in, clear_value& out );

}