#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/forms/weaving/weaving.h"
#include "models/records/records.h"
#include "models/model/model.h"

#define STEP_BODIES_COUNT 6
#define STEP_DEPTH_MOST 32
#define STEP_STYLE_LOOKS 4096
#define STEP_KNOTS_MOST 1048576

namespace models {

	struct step_edge {

		int32_t first = 0;
		int32_t count = 0;

	};

	struct step_use {

		int32_t child = RECORDS_NONE;
		stock::text name;
		form_frame frame;

	};

	struct step_scene {

		record_file file;
		form_weave weave;
		stock::table < int32_t, int32_t > looks;
		stock::table < int32_t, step_edge > edges;
		stock::list < form_point > walked;
		stock::table < int32_t, int32_t > shapes;
		stock::table < int32_t, stock::list < step_use > > uses;
		stock::table < int32_t, stock::list < int32_t > > beside;
		stock::table < int32_t, stock::text > names;
		stock::table < int32_t, bool > used;
		stock::table < int32_t, bool > hidden;
		double degree = 1.0;
		double reach = 0.0;
		int64_t missed = 0;
		int64_t sheets = 0;
		int64_t faces = 0;
		stock::text why;

	};

	bool step_load ( const stock::text& path, model& out, stock::text& why );

	bool step_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	double step_size ( const step_scene& in, int32_t unit, int32_t depth );

	void step_units ( step_scene& in );

	bool step_color ( const step_scene& in, int32_t value, int32_t depth, int32_t& budget, float* out );

	bool step_named_color ( const stock::text& name, float* out );

	void step_looks ( step_scene& in );

	bool step_point ( const step_scene& in, int32_t part, form_point& out );

	form_frame step_frame ( const step_scene& in, int32_t part );

	bool step_knots ( const step_scene& in, int32_t counts, int32_t values, stock::list < double >& out );

	bool step_curve ( const step_scene& in, int32_t part, int32_t depth, form_curve& out );

	bool step_curve_spline ( const step_scene& in, int32_t part, form_curve& out );

	bool step_surface ( const step_scene& in, int32_t part, int32_t depth, form_surface& out );

	bool step_surface_spline ( const step_scene& in, int32_t part, form_surface& out );

	bool step_edge_walk ( step_scene& in, int32_t part, step_edge& out );

	bool step_ring ( step_scene& in, int32_t loop, form_ring& out );

	bool step_face ( step_scene& in, int32_t face, int32_t look, bool turned, form_shape& shape );

	bool step_mesh ( step_scene& in, int32_t part, int32_t look, form_shape& shape );

	bool step_shell ( step_scene& in, int32_t shell, int32_t look, bool turned, int32_t depth, form_shape& shape );

	bool step_solid ( step_scene& in, int32_t item, int32_t look, form_shape& shape );

	bool step_holds ( const step_scene& in, int32_t part );

	void step_reach ( step_scene& in, int32_t part );

	int32_t step_look ( const step_scene& in, int32_t part, int32_t fallback );

	extern const char* const step_bodies [ STEP_BODIES_COUNT ];

	void step_hide ( step_scene& in, int32_t part, int32_t depth );

	void step_hiding ( step_scene& in );

	int32_t step_product ( const step_scene& in, int32_t relation );

	void step_products ( step_scene& in );

	bool step_place ( step_scene& in, int32_t shape, const stock::text& name, int32_t parent, const form_frame& frame, int32_t depth );

	bool step_items ( step_scene& in, int32_t shape, int32_t piece, const form_frame& frame, int32_t depth );

	stock::text step_said ( const step_scene& in );

}