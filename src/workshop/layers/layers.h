#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/psd/reading/reading.h"
#include "workshop/actions/actions.h"

#define LAYERS_PIXELS 100
#define LAYERS_DEPTH_STEP 0.001
#define LAYERS_FILE_MOST 2147483647ll

namespace workshop {

	void layers_register ( action_registry& registry );

	stock::text layers_part ( const image::psd_file& file, int32_t layer );

	bool layers_create ( action_context& at, const action_values& given, action_result& out );

}