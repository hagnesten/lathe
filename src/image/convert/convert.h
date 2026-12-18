#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"

#define CONVERT_LUMA_RED 0.2126f
#define CONVERT_LUMA_GREEN 0.7152f
#define CONVERT_LUMA_BLUE 0.0722f

namespace image {

	void convert_row_bytes ( const uint8_t* from, int32_t from_channels, uint8_t* to, int32_t to_channels, int32_t count );

	bool convert ( const picture& from, layout wanted, picture& into );

	bool convert_in_place ( picture& changed, layout wanted );

	bool recode ( picture& changed, bool encoded );

	bool to_linear ( picture& changed );

	bool to_srgb ( picture& changed );

	bool multiply_alpha ( picture& changed, bool forward );

	bool premultiply ( picture& changed );

	bool unpremultiply ( picture& changed );

	bool convert_for_file ( const picture& from, layout wanted, picture& into );

	bool alpha_all_zero ( const picture& from );

	bool alpha_all_opaque ( const picture& from );

	void alpha_fill_opaque ( picture& changed );

	bool colors_all_gray ( const picture& from );

}