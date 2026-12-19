#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"

#define BLENDING_MODES 28
#define BLENDING_LUM_RED 0.3f
#define BLENDING_LUM_GREEN 0.59f
#define BLENDING_LUM_BLUE 0.11f

namespace image {

	enum class blend_mode : uint8_t {

		NORMAL,
		MULTIPLY,
		SCREEN,
		OVERLAY,
		DARKEN,
		LIGHTEN,
		COLOR_DODGE,
		COLOR_BURN,
		HARD_LIGHT,
		SOFT_LIGHT,
		DIFFERENCE,
		EXCLUSION,
		HUE,
		SATURATION,
		COLOR,
		LUMINOSITY,
		ADDITION,
		SUBTRACT,
		DIVIDE,
		LINEAR_BURN,
		DARKER_COLOR,
		LIGHTER_COLOR,
		VIVID_LIGHT,
		LINEAR_LIGHT,
		PIN_LIGHT,
		HARD_MIX,
		DISSOLVE,
		PASS_THROUGH

	};

	const char* blending_name ( blend_mode mode );

	float blending_channel ( blend_mode mode, float back, float front );

	float blending_dodge ( float back, float front );

	float blending_burn ( float back, float front );

	float blending_lum ( const float* color );

	float blending_sat ( const float* color );

	void blending_clip ( float* color );

	void blending_set_lum ( const float* color, float lum, float* out );

	void blending_set_sat ( const float* color, float sat, float* out );

	void blending_mix ( blend_mode mode, const float* back, const float* front, float* out );

	uint8_t blending_byte ( float value );

	void blending_pixel ( blend_mode mode, uint8_t* back, const uint8_t* front, float opacity );

	void blending_draw ( picture& onto, const picture& from, int32_t x, int32_t y, blend_mode mode, float opacity );

}