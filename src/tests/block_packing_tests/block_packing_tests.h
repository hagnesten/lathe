#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "image/blocks/packing/packing.h"
#include "image/blocks/surface/surface.h"

#define BLOCK_PACKING_SIDE 256
#define BLOCK_PACKING_CARD_SHARE 0.03f
#define BLOCK_PACKING_CARD_KINDS 9

namespace tests {

	extern const char* const block_packing_read_source;

	image::surface_kind block_packing_surface ( image::block_kind kind );

	bool block_packing_shown ( const uint8_t* from, int64_t size, image::block_kind kind, int32_t width, int32_t height, image::picture& into );

	void block_packing_scene ( image::picture& into, bool clear );

	double block_packing_apart ( const image::picture& a, const image::picture& b, int32_t channels );

	double block_packing_packed_apart ( const image::picture& from, image::block_kind kind, image::effort care, int32_t channels );

	float block_packing_room ( image::block_kind kind, const uint8_t* block, int32_t channel );

	bool block_packing_on_device ( check& report, gpu::device on, gpu::format form, const stock::list < uint8_t >& bytes, stock::list < float >& out );

	void block_packing_random ( image::block_kind kind, stock::list < uint8_t >& out );

	void block_packing_flat_colors_stay ( check& report );

	void block_packing_more_care_is_never_worse ( check& report );

	void block_packing_keep_bright_light ( check& report );

	void block_packing_cut_edges_stay_clear ( check& report );

	void block_packing_halves_write_what_they_measured ( check& report );

	void block_packing_halves_keep_pictures ( check& report );

	void block_packing_squares_write_what_they_measured ( check& report );

	void block_packing_squares_keep_pictures ( check& report );

	void block_packing_match_on_the_graphics_card ( check& report );

	void block_packing_tests ( suite& into );

}