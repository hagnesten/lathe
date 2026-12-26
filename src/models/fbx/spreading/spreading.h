#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/fbx/document/document.h"
#include "models/fbx/objects/objects.h"
#include "models/fbx/surfaces/surfaces.h"
#include "models/forms/surfaces/surfaces.h"

#define FBX_SPREAD_WORK_MOST 2147483648ll
#define FBX_SPREAD_WIDEST 4

namespace models {

	struct fbx_net {

		const fbx_surface_side* sides = nullptr;
		fbx_value points;
		bool flips = false;
		int32_t under = -1;
		stock::list < form_spot > spots;
		stock::list < double > places;
		stock::list < double > normals;
		stock::list < int64_t > corners;

	};

	bool fbx_spread ( fbx_file& file, int32_t object, const fbx_net& net, stock::text& why );

	bool fbx_spread_values ( fbx_file& file, const fbx_net& net, const stock::list < double >& given, int32_t width, stock::list < double >& out, stock::text& why );

	bool fbx_spread_layer ( fbx_file& file, int32_t element, const fbx_net& net, const char* name, const char* data, const char* index, int32_t width, stock::list < double >& out, stock::text& why );

	bool fbx_spread_given ( const fbx_file& file, int32_t element, const fbx_net& net, const char* data, int32_t width, stock::list < double >& out, stock::text& why );

	bool fbx_spread_skins ( fbx_file& file, int32_t object, const fbx_net& net, stock::text& why );

	bool fbx_spread_shapes ( fbx_file& file, int32_t object, const fbx_net& net, stock::text& why );

	bool fbx_spread_shape ( fbx_file& file, int32_t element, const fbx_net& net, stock::text& why );

	bool fbx_spread_put ( fbx_file& file, int32_t element, const char* name, const stock::list < double >& reals, const stock::list < int64_t >& wholes, stock::text& why );

	void fbx_spread_hide ( fbx_document& into, int32_t element, const char* name );

}