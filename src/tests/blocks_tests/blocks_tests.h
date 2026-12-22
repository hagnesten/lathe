#pragma once

#include "tests/suite/suite.h"
#include "image/blocks/surface/surface.h"

#define BLOCKS_NOISE 4096

namespace tests {

	struct block_writer {

		uint8_t bytes [ 16 ] = { };
		int32_t at = 0;

		void put ( uint32_t value, int32_t count );

	};

	bool block_texel ( const uint16_t* rgba, int32_t which, int32_t red, int32_t green, int32_t blue, int32_t alpha );

	void blocks_mix_two_colors ( check& report );

	void blocks_mix_one_channel ( check& report );

	void blocks_of_bc7_mix_by_weight ( check& report );

	void blocks_of_bc6_hold_bright_light ( check& report );

	void blocks_of_etc_add_steps ( check& report );

	void blocks_of_etc_have_three_more_forms ( check& report );

	void blocks_of_eac_step_one_channel ( check& report );

	void blocks_of_astc_pack_threes_and_fives ( check& report );

	void blocks_of_astc_widen_evenly ( check& report );

	void blocks_of_astc_mix_by_a_grid ( check& report );

	void blocks_of_astc_match_another_decoder ( check& report );

	void blocks_of_noise_never_harm ( check& report );

	void blocks_tests ( suite& into );

}