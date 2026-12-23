#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"
#include "image/resize/resize.h"

namespace tests {

	void picture_fill_gray ( image::picture& made, int32_t wide, int32_t high, image::layout form, const float* values );

	float picture_gray_at ( const image::picture& from, int32_t x, int32_t y );

	double picture_resample ( const float* values, int32_t from, int32_t to, int32_t at, image::filter how );

	int32_t picture_round ( double value );

	void curve_functions_match_known_values ( check& report );

	void srgb_transfer_is_the_exact_curve ( check& report );

	void picture_layouts_describe_their_pixels ( check& report );

	void picture_copies_moves_and_compares ( check& report );

	void picture_converts_between_layouts ( check& report );

	void picture_gray_comes_from_linear_light ( check& report );

	void picture_changes_between_srgb_and_linear ( check& report );

	void alpha_premultiplies_in_linear_light ( check& report );

	void pictures_flip_and_rotate ( check& report );

	void pictures_crop_paste_and_pad ( check& report );

	void resize_box_averages_in_linear_light ( check& report );

	void resize_filters_weigh_like_their_kernels ( check& report );

	void resize_keeps_flat_and_same_size_pictures ( check& report );

	void mip_chain_halves_down_to_one_pixel ( check& report );

	void mip_spread_gives_clear_pixels_the_color_beside_them ( check& report );

	void mip_cover_keeps_the_share_that_is_cut_out ( check& report );

	void picture_tests ( suite& into );

}