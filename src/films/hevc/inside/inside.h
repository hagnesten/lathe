#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

#define HEVC_LINE 129
#define HEVC_RAY 100
#define HEVC_RAY_START 33

namespace films {

	void hevc_inside_draw ( hevc_decoder& of, const hevc_task& task );

	void hevc_inside_gather ( const hevc_decoder& of, const hevc_task& task, uint16_t* line );

	bool hevc_inside_open ( const hevc_decoder& of, int32_t x, int32_t y, int32_t to_x, int32_t to_y );

	void hevc_inside_smooth ( const hevc_decoder& of, const hevc_task& task, uint16_t* line );

	void hevc_inside_flat ( const uint16_t* line, int32_t size, uint16_t* out, int32_t stride );

	void hevc_inside_even ( const uint16_t* line, int32_t size, bool edges, uint16_t* out, int32_t stride );

	void hevc_inside_ray ( const uint16_t* line, int32_t size, int32_t mode, bool edges, int32_t most, uint16_t* out, int32_t stride );

}