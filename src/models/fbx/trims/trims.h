#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/fbx/document/document.h"
#include "models/fbx/objects/objects.h"
#include "models/fbx/surfaces/surfaces.h"
#include "models/forms/surfaces/surfaces.h"
#include "models/forms/trimming/trimming.h"

#define FBX_TRIM_CLOSE 0.0001

namespace models {

	struct fbx_edge {

		int32_t order = 0;
		stock::list < double > knots;
		stock::list < double > spots;
		form_spot ends [ 2 ];

	};

	bool fbx_trim ( fbx_file& file, int32_t object, bool& cut, stock::text& why );

	bool fbx_trim_quilt ( const fbx_document& from, const fbx_surface_side* sides, const fbx_value& points, form_quilt& out, stock::text& why );

	bool fbx_trim_loops ( const fbx_file& file, int32_t object, form_quilt& out, bool& flat, stock::text& why );

	bool fbx_edge_read ( const fbx_document& from, int32_t element, fbx_edge& out, bool& flat, stock::text& why );

	void fbx_edge_turn ( fbx_edge& edge );

	void fbx_edges_chain ( stock::list < fbx_edge >& edges, double close );

	bool fbx_trim_materials ( fbx_document& into, int32_t surface, int32_t trim );

}