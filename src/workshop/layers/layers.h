#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/psd/reading/reading.h"
#include "workshop/actions/actions.h"
#include "workshop/filling/filling.h"

#define LAYERS_PIXELS 100
#define LAYERS_DEPTH_STEP 0.001
#define LAYERS_FILE_MOST 2147483647ll

namespace workshop {

	struct layers_work {

		image::psd_file file;
		stock::text relative;
		double pixels = LAYERS_PIXELS;
		int32_t sprites = 0;
		int32_t groups = 0;
		int32_t blended = 0;

	};

	void layers_register ( action_registry& registry );

	stock::text layers_part ( const image::psd_file& file, int32_t layer );

	bool layers_create ( action_context& at, const action_values& given, action_result& out );

	bool layers_read ( const action_context& at, const action_values& given, layers_work& work, stock::text& why );

	bool layers_make ( document& doc, layers_work& work, uint64_t top );

	void layers_sprite ( entity_filler& filled, layers_work& work, int32_t layer );

	stock::text layers_told ( const layers_work& work );

}