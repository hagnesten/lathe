#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

namespace models {

	struct fbx_showing {

		bool ever = false;
		bool gone = false;

	};

	bool fbx_hide ( fbx_file& file, model& out, stock::text& why );

	bool fbx_showing_read ( const fbx_file& file, int32_t object, fbx_showing& out, stock::text& why );

	bool fbx_levels_is ( const fbx_file& file, int32_t object );

	int32_t fbx_levels_hide ( fbx_file& file, int32_t object );

	void fbx_remark ( model& out, int32_t count, const char* one, const char* many );

}