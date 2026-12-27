#pragma once

#include "stock/essentials/integers/integers.h"
#include "models/model/model.h"

#define DETAILS_SHADOW_TEXELS 0.5f

namespace graphics {

	extern const char* const details_source;

	struct detail_settings {

		float error = 1.0f;
		float fade = 0.25f;
		bool hide = true;

	};

	struct detail_view {

		float deep [ 4 ] = { };
		float deeper = 0.0f;
		float allowed = 0.0f;
		float fade = 0.0f;
		float eye [ 3 ] = { };
		bool pictured = false;

	};

	struct detail_pick {

		int32_t first_index = 0;
		int32_t index_count = 0;
		int32_t level = 0;
		float share = 0.0f;

	};

	void details_view ( const float* view_projection, float pixels_high, float error, float fade, detail_view& out );

	void details_picture ( const float* eye, detail_view& out );

	float details_allowed ( const detail_view& view, const float* model, const float* low, const float* high );

	int32_t details_pick ( const models::model_part& part, float allowed, float fade, detail_pick* out );

}