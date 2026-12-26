#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define MIP_SHARPNESS 0.75f

namespace image {

	enum class filter : int32_t {

		BOX,
		BILINEAR,
		BICUBIC,
		LANCZOS

	};

	struct resize_axis {

		stock::list < int32_t > firsts;
		stock::list < int32_t > counts;
		stock::list < int32_t > starts;
		stock::list < float > weights;

	};

	struct plane {

		float* values = nullptr;
		int32_t width = 0;
		int32_t height = 0;

		plane ( ) = default;

		plane ( const plane& other ) = delete;

		~plane ( );

		plane& operator = ( const plane& other ) = delete;

		bool create ( int32_t wide, int32_t high );

		void take ( plane& other );

		float* row ( int32_t y );

		const float* row ( int32_t y ) const;

	};

	double filter_support ( filter how );

	double filter_weight ( filter how, double at );

	void resize_axis_make ( int32_t from, int32_t to, filter how, resize_axis& into );

	void resize_span ( const float* from, const resize_axis& axis, float* to );

	bool resize_columns ( const plane& from, const resize_axis& axis, plane& into );

	bool plane_from_picture ( const picture& from, int32_t wide, filter how, plane& into );

	bool plane_resize ( const plane& from, int32_t wide, int32_t high, filter how, plane& into );

	bool plane_to_picture ( const plane& from, layout form, bool srgb, bool premultiplied, picture& into );

	bool resize ( const picture& from, int32_t wide, int32_t high, filter how, picture& into );

	int32_t mip_count ( int32_t wide, int32_t high );

	bool mip_chain ( const picture& from, filter how, stock::list < picture >& levels );

	void mip_spread ( stock::list < picture >& levels );

	void mip_sharpen ( stock::list < picture >& levels );

	void mip_cover ( stock::list < picture >& levels, float cut );

	void mip_alphas ( const picture& level, int64_t* counts );

}