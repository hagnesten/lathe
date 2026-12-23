#pragma once

#include "stock/essentials/integers/integers.h"

namespace films {

	struct av1_part_chances {

		uint16_t sign [ 3 ] = { };
		uint16_t class_of [ 12 ] = { };
		uint16_t half [ 3 ] = { };
		uint16_t bits [ 10 ] [ 3 ] = { };
		uint16_t small_part [ 2 ] [ 5 ] = { };
		uint16_t part [ 5 ] = { };
		uint16_t small_fine [ 3 ] = { };
		uint16_t fine [ 3 ] = { };

	};

	struct av1_move_chances {

		uint16_t joint [ 5 ] = { };
		av1_part_chances parts [ 2 ];

	};

	struct av1_level_chances {

		uint16_t none [ 5 ] [ 13 ] [ 3 ] = { };
		uint16_t end_16 [ 2 ] [ 2 ] [ 6 ] = { };
		uint16_t end_32 [ 2 ] [ 2 ] [ 7 ] = { };
		uint16_t end_64 [ 2 ] [ 2 ] [ 8 ] = { };
		uint16_t end_128 [ 2 ] [ 2 ] [ 9 ] = { };
		uint16_t end_256 [ 2 ] [ 2 ] [ 10 ] = { };
		uint16_t end_512 [ 2 ] [ 11 ] = { };
		uint16_t end_1024 [ 2 ] [ 12 ] = { };
		uint16_t end_more [ 5 ] [ 2 ] [ 9 ] [ 3 ] = { };
		uint16_t sign [ 2 ] [ 3 ] [ 3 ] = { };
		uint16_t last [ 5 ] [ 2 ] [ 4 ] [ 4 ] = { };
		uint16_t base [ 5 ] [ 2 ] [ 42 ] [ 5 ] = { };
		uint16_t more [ 5 ] [ 2 ] [ 21 ] [ 5 ] = { };

	};

	struct av1_chances {

		uint16_t key_mode [ 5 ] [ 5 ] [ 14 ] = { };
		uint16_t mode [ 4 ] [ 14 ] = { };
		uint16_t color_mode [ 13 ] [ 14 ] = { };
		uint16_t color_mode_shared [ 13 ] [ 15 ] = { };
		uint16_t tilt [ 8 ] [ 8 ] = { };
		uint16_t copying [ 3 ] = { };
		uint16_t split_8 [ 4 ] [ 5 ] = { };
		uint16_t split_more [ 3 ] [ 4 ] [ 11 ] = { };
		uint16_t split_128 [ 4 ] [ 9 ] = { };
		uint16_t size_8 [ 3 ] [ 3 ] = { };
		uint16_t size_more [ 3 ] [ 3 ] [ 4 ] = { };
		uint16_t size_split [ 21 ] [ 3 ] = { };
		uint16_t filled_mode [ 6 ] = { };
		uint16_t filled [ 22 ] [ 3 ] = { };
		uint16_t segment [ 3 ] [ 9 ] = { };
		uint16_t segment_same [ 3 ] [ 3 ] = { };
		uint16_t new_move [ 6 ] [ 3 ] = { };
		uint16_t still_move [ 2 ] [ 3 ] = { };
		uint16_t near_move [ 6 ] [ 3 ] = { };
		uint16_t further [ 3 ] [ 3 ] = { };
		uint16_t is_inter [ 4 ] [ 3 ] = { };
		uint16_t paired [ 5 ] [ 3 ] = { };
		uint16_t skip_pair [ 3 ] [ 3 ] = { };
		uint16_t skip [ 3 ] [ 3 ] = { };
		uint16_t pair_ref [ 3 ] [ 3 ] [ 3 ] = { };
		uint16_t pair_back [ 3 ] [ 2 ] [ 3 ] = { };
		uint16_t single_ref [ 3 ] [ 6 ] [ 3 ] = { };
		uint16_t pair_mode [ 8 ] [ 9 ] = { };
		uint16_t filter [ 16 ] [ 4 ] = { };
		uint16_t motion [ 22 ] [ 4 ] = { };
		uint16_t palette_size [ 2 ] [ 7 ] [ 8 ] = { };
		uint16_t palette_color [ 2 ] [ 7 ] [ 5 ] [ 9 ] = { };
		uint16_t palette [ 7 ] [ 3 ] [ 3 ] = { };
		uint16_t palette_uv [ 2 ] [ 3 ] = { };
		uint16_t quant_step [ 5 ] = { };
		uint16_t smooth_step [ 5 ] [ 5 ] = { };
		uint16_t type_intra_7 [ 2 ] [ 13 ] [ 8 ] = { };
		uint16_t type_intra_5 [ 3 ] [ 13 ] [ 6 ] = { };
		uint16_t type_inter_16 [ 2 ] [ 17 ] = { };
		uint16_t type_inter_12 [ 13 ] = { };
		uint16_t type_inter_2 [ 4 ] [ 3 ] = { };
		uint16_t pair_even [ 6 ] [ 3 ] = { };
		uint16_t pair_group [ 6 ] [ 3 ] = { };
		uint16_t pair_kind [ 22 ] [ 3 ] = { };
		uint16_t blend [ 3 ] [ 3 ] = { };
		uint16_t blend_mode [ 3 ] [ 5 ] = { };
		uint16_t wedge [ 22 ] [ 17 ] = { };
		uint16_t blend_wedge [ 22 ] [ 3 ] = { };
		uint16_t overlap [ 22 ] [ 3 ] = { };
		uint16_t pair_way [ 5 ] [ 3 ] = { };
		uint16_t one_way_ref [ 3 ] [ 3 ] [ 3 ] = { };
		uint16_t share_signs [ 9 ] = { };
		uint16_t share [ 6 ] [ 17 ] = { };
		uint16_t wiener [ 3 ] = { };
		uint16_t boxed [ 3 ] = { };
		uint16_t mended [ 4 ] = { };
		av1_move_chances moves [ 2 ];
		av1_level_chances levels;

	};

}