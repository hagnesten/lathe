#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/fbx/document/document.h"
#include "models/fbx/objects/objects.h"
#include "models/forms/surfaces/surfaces.h"
#include "models/model/model.h"

#define FBX_SURFACE_ORDER_MOST 32
#define FBX_SURFACE_STEP 4
#define FBX_SURFACE_STEP_MOST 64
#define FBX_SURFACE_POINTS_MOST 4194304
#define FBX_SURFACE_WORK_MOST 268435456ll
#define FBX_SURFACE_CLOSED 1.0e-9
#define FBX_SURFACE_NUDGE 0.001

namespace models {

	struct fbx_surface_side {

		int32_t order = 0;
		int32_t held = 0;
		int32_t count = 0;
		int32_t step = FBX_SURFACE_STEP;
		double first = 0.0;
		double last = 0.0;
		stock::list < double > knots;
		stock::list < double > at;

	};

	struct fbx_surface_blend {

		int32_t first = 0;
		double value [ FBX_SURFACE_ORDER_MOST ] = { };
		double slope [ FBX_SURFACE_ORDER_MOST ] = { };

	};

	struct fbx_surface_spot {

		double place [ 3 ] = { 0.0, 0.0, 0.0 };
		double across [ 3 ] = { 0.0, 0.0, 0.0 };
		double along [ 3 ] = { 0.0, 0.0, 0.0 };

	};

	bool fbx_surfaces ( fbx_file& file, model& out, stock::text& why );

	bool fbx_surface_open ( const fbx_document& from, int32_t element, fbx_surface_side* sides, fbx_value& points, stock::text& why );

	bool fbx_surface ( fbx_file& file, int32_t object, stock::text& why );

	void fbx_surface_faces ( const fbx_document& from, const fbx_value& points, const fbx_surface_side* sides, const form_spot& at, fbx_surface_spot& out, double* normal );

	bool fbx_surface_side_read ( const fbx_document& from, int32_t geometry, int32_t which, fbx_surface_side& out, stock::text& why );

	void fbx_surface_blend_at ( const fbx_surface_side& side, double at, fbx_surface_blend& out );

	void fbx_surface_at ( const fbx_document& from, const fbx_value* points, const fbx_surface_side* sides, double u, double v, fbx_surface_spot& out );

	bool fbx_surface_normal ( const fbx_surface_spot& spot, double* out );

	bool fbx_surface_meets ( const double* a, const double* b, double reach );

	bool fbx_surface_list ( fbx_document& into, int32_t parent, const char* name, const stock::list < double >& reals, const stock::list < int64_t >& wholes );

	bool fbx_surface_layer ( fbx_document& into, int32_t geometry, const char* name, const char* data, const char* mapping, const stock::list < double >& reals, const stock::list < int64_t >& wholes );

	bool fbx_surface_word ( fbx_document& into, int32_t parent, const char* name, const char* value );

}