#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/forms/weaving/weaving.h"
#include "models/model/model.h"

#define IGES_LINE 80
#define IGES_DATA 72
#define IGES_PARAMETERS 64
#define IGES_DEPTH_MOST 24
#define IGES_VALUES_MOST 67108864
#define IGES_NONE -1

namespace models {

	struct iges_value {

		double number = 0.0;
		int32_t place = 0;
		int32_t size = -1;

	};

	struct iges_entity {

		int32_t type = 0;
		int32_t data = 0;
		int32_t lines = 0;
		int32_t move = 0;
		int32_t color = 0;
		int32_t form = 0;
		int32_t status = 0;
		int32_t first = 0;
		int32_t count = 0;
		stock::text label;

	};

	struct iges_scene {

		stock::list < iges_entity > entities;
		stock::list < iges_value > values;
		stock::list < char > letters;
		form_weave weave;
		stock::table < int64_t, int32_t > shapes;
		double reach = 0.0;
		int64_t faces = 0;
		int64_t missed = 0;
		int64_t sheets = 0;
		stock::text why;

	};

	bool iges_load ( const stock::text& path, model& out, stock::text& why );

	bool iges_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	bool iges_lines ( const uint8_t* bytes, int64_t size, iges_scene& out, stock::text& why );

	int32_t iges_field ( const char* line, int32_t index );

	bool iges_number ( const char* letters, int32_t size, double& out );

	void iges_split ( iges_scene& in, const stock::list < char >& from, char comma, char end, int32_t& first, int32_t& count );

	void iges_unit ( iges_scene& in, int32_t first, int32_t count );

	int32_t iges_find ( const iges_scene& in, double pointer );

	double iges_real ( const iges_scene& in, int32_t entity, int32_t index, double fallback );

	int32_t iges_whole ( const iges_scene& in, int32_t entity, int32_t index );

	int32_t iges_link ( const iges_scene& in, int32_t entity, int32_t index );

	stock::text iges_words ( const iges_scene& in, int32_t entity, int32_t index );

	form_point iges_point ( const iges_scene& in, int32_t entity, int32_t index );

	form_frame iges_move ( const iges_scene& in, int32_t entity, int32_t depth );

	void iges_curve_move ( form_curve& curve, const form_frame& frame );

	bool iges_curve ( const iges_scene& in, int32_t entity, form_curve& out, double& first, double& last );

	bool iges_curve_conic ( const iges_scene& in, int32_t entity, form_curve& out, double& first, double& last );

	bool iges_curve_pieces ( const iges_scene& in, int32_t entity, form_curve& out );

	bool iges_walk ( const iges_scene& in, int32_t entity, int32_t depth, stock::list < form_point >& out );

	bool iges_surface ( const iges_scene& in, int32_t entity, form_surface& out );

	void iges_surface_move ( form_surface& surface, const form_frame& frame );

	bool iges_surface_limits ( const iges_scene& in, int32_t entity, const form_surface& surface, form_ring& out );

	bool iges_boundary ( const iges_scene& in, int32_t entity, const form_surface& surface, form_ring& out );

	int32_t iges_look ( iges_scene& in, int32_t entity, int32_t fallback );

	void iges_reach ( iges_scene& in );

	bool iges_face ( iges_scene& in, int32_t entity, int32_t look, bool turned, form_shape& shape );

	bool iges_loop ( const iges_scene& in, int32_t entity, form_ring& out );

	bool iges_shell ( iges_scene& in, int32_t entity, int32_t look, bool turned, form_shape& shape );

	bool iges_shown ( const iges_scene& in, int32_t entity, bool alone );

	bool iges_add ( iges_scene& in, int32_t entity, int32_t look, form_shape& shape );

	bool iges_copy ( iges_scene& in, int32_t entity, int32_t parent, const form_frame& frame, int32_t depth );

}