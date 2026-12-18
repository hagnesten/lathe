#pragma once

#include "tests/suite/suite.h"
#include "gpu/frames/frames.h"

namespace tests {

	uint8_t gpu_pattern ( int64_t at, uint32_t seed );

	gpu::buffer gpu_readback_buffer ( gpu::device on, int64_t size );

	void half_floats_convert_exactly ( check& report );

	void gpu_handles_catch_stale_values ( check& report );

	void gpu_formats_know_their_sizes_and_encode_known_values ( check& report );

	void gpu_buffers_round_trip_through_upload_and_readback ( check& report );

	void gpu_textures_round_trip_every_mip_and_layer ( check& report );

	void gpu_every_color_format_clears_and_reads_back ( check& report );

	void gpu_depth_formats_clear_and_read_back ( check& report );

	void gpu_destroyed_objects_wait_for_the_gpu ( check& report );

	void gpu_bad_resources_and_copies_are_refused ( check& report );

	void gpu_resources_tests ( suite& into );

}