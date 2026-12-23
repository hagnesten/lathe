#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "image/picture/picture.h"
#include "workshop/actions/actions.h"

#define PLACEHOLDING_FOLDER "placeholders"
#define PLACEHOLDING_PIXELS 256
#define PLACEHOLDING_LEAST 16
#define PLACEHOLDING_MOST 2048

namespace workshop {

	struct placeholder_shape {

		const char* kind = nullptr;
		const char* title = nullptr;
		int32_t corners = 0;
		float turn = 0.0f;
		float inner = 1.0f;
		stock::vector2 half;
		float round = 0.0f;

	};

	extern const placeholder_shape placeholding_shapes [ ];

	extern const int32_t placeholding_count;

	void placeholding_register ( action_registry& registry );

	const placeholder_shape* placeholding_find ( const char* kind );

	void placeholding_corners ( const placeholder_shape& shape, stock::list < stock::vector2 >& out );

	float placeholding_away ( const placeholder_shape& shape, const stock::list < stock::vector2 >& corners, stock::vector2 at );

	bool placeholding_draw ( const placeholder_shape& shape, int32_t pixels, image::picture& out );

	bool placeholding_make ( action_context& at, const action_values& given, action_result& out );

}