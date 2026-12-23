#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "gpu/device/device.h"
#include "gpu/surfaces/surfaces.h"

#define HDR_TESTS_WIDTH 4
#define HDR_TESTS_SURFACE_WIDTH 64
#define HDR_TESTS_SURFACE_HEIGHT 48

namespace tests {

	void hdr_surface_formats_follow_the_wanted_range ( check& report );

	void hdr_metadata_follows_the_display ( check& report );

	void hdr_encoding_math_matches_the_standards ( check& report );

	bool hdr_encode_on_card ( check& report, gpu::device on, gpu::color_range range, gpu::format into, const uint8_t* picture, float white, stock::list < float >& out );

	void hdr_encoding_look ( check& report, gpu::device on );

	void hdr_encoding_turns_sdr_pictures_into_hdr10_and_scrgb ( check& report );

	void hdr_encoding_matches_on_the_graphics_card ( check& report );

	void hdr_monitors_report_support_and_luminance ( check& report );

	void hdr_monitors_with_hdr_on_use_the_hdr10_space ( check& report );

	bool hdr_chain_frame ( gpu::device on, gpu::surface screen, const float* clear, const uint8_t* picture, float white, float* read );

	void hdr_swap_chains_show_hdr10_and_scrgb_on_a_hidden_window ( check& report );

	void hdr_setting_is_an_action_kept_with_the_appearance ( check& report );

	void hdr_tests ( suite& into );

}