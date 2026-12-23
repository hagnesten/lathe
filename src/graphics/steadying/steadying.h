#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/post/post.h"

#define STEADYING_STEPS 8
#define STEADYING_ROUNDS 4
#define STEADYING_NEAR 4.6f

namespace graphics {

	extern const char* const steadying_shader_source;

	struct steady_eye {

		uint64_t camera = 0;
		int64_t used = 0;
		gpu::texture pictures [ 2 ];
		int32_t width = 0;
		int32_t height = 0;
		int32_t now = 0;
		int32_t gathered = 0;
		int32_t step = 0;
		int32_t places = 0;
		double time = 0.0;
		double origin [ 3 ] = { };
		float view_projection [ 16 ] = { };

	};

	struct steady_frame {

		gpu::texture light;
		gpu::texture depth;
		gpu::texture own;
		gpu::texture marks;
		const float* view_projection = nullptr;
		const double* origin = nullptr;
		double time = 0.0;
		double moved_over = 0.0;
		float gain = 1.0f;

	};

	bool steadying_eye_ready ( post_drawer& drawer, steady_eye& eye, int32_t width, int32_t height );

	void steadying_eye_drop ( post_drawer& drawer, steady_eye& eye );

	void steadying_place ( int32_t step, float& x, float& y );

	int32_t steadying_steps ( const steady_eye& eye, int32_t width );

	float steadying_share ( float larger );

	void steadying_shift ( const steady_eye& eye, int32_t width, int32_t height, const float* view_projection, float* out );

	void steadying_back ( const float* now, const double* now_origin, const float* before, const double* before_origin, float* out );

	bool steadying_mix ( post_drawer& drawer, gpu::commands list, const steady_frame& from, steady_eye& eye );

}