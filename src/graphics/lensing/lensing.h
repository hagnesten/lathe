#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "gpu/device/device.h"
#include "gpu/resources/resources.h"

#define LENSING_LEAST 2
#define LENSING_MOST 128

namespace graphics {

	struct post_drawer;

	struct focus_settings;

	extern const char* const lensing_shader_source;

	bool lensing_begin ( post_drawer& drawer, const char* source );

	void lensing_end ( post_drawer& drawer );

	bool lensing_wanted ( const focus_settings& settings );

	stock::vector2 lensing_place ( int32_t index, int32_t count, int32_t blades );

	void lensing_shift ( const focus_settings& settings, stock::vector2 place, const float* view_projection, const float* eye, float* out, float* out_eye );

	bool lensing_add ( post_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, bool first, int32_t count, gpu::texture& into );

}