#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/forms/space/space.h"
#include "models/forms/curves/curves.h"
#include "models/forms/surfaces/surfaces.h"
#include "models/forms/facing/facing.h"

#define FORM_PATCH_LOOPS_MOST 1024
#define FORM_PATCH_SPOTS_MOST 16384
#define FORM_PATCH_CURVES_MOST 16384
#define FORM_PATCH_PIECES_MOST 256
#define FORM_PATCH_DEPTH 7
#define FORM_PATCH_REACH 0.001
#define FORM_PATCH_TRIM_REACH 0.0005
#define FORM_PATCH_TRIM_SHARE 0.002
#define FORM_PATCH_FINE_LOOPS 256
#define FORM_PATCH_VOTES 5

namespace models {

	struct form_trims {

		stock::list < int32_t > loops;
		stock::list < int32_t > orders;
		stock::list < int32_t > counts;
		stock::list < double > knots;
		stock::list < double > lows;
		stock::list < double > highs;
		stock::list < double > spots;

	};

	struct form_quilt {

		form_surface surface;
		double lows [ 2 ] = { 0.0, 0.0 };
		double highs [ 2 ] = { 0.0, 0.0 };
		bool narrowed [ 2 ] = { false, false };
		stock::list < stock::list < form_spot > > loops;

	};

	bool form_knots_whole ( const stock::list < double >& given, int32_t from, int32_t count, int32_t order, int32_t poles, stock::list < double >& out );

	bool form_quilt_ready ( form_quilt& one, const stock::list < double >& points, const stock::list < double >& weights, stock::text& why );

	bool form_quilt_trim ( form_quilt& one, const form_trims& trims, stock::text& why );

	bool form_quilt_curve ( const form_quilt& one, const form_curve& curve, double low, double high, double fine, stock::list < form_spot >& loop );

	void form_loop_settle ( const form_surface& surface, stock::list < form_spot >& loop );

	bool form_quilt_mesh ( const form_quilt& one, form_mesh& out, stock::text& why );

	bool form_loop_inside ( const stock::list < form_spot >& inner, const stock::list < form_spot >& outer );

	bool form_quilt_piece ( const form_quilt& one, const stock::list < int32_t >& loops, form_mesh& out );

	void form_quilt_ring ( const form_facing& state, const stock::list < form_spot >& loop, bool ahead, form_ring& out );

	void form_quilt_edge ( const form_facing& state, const form_spot& a, const form_point& from, const form_spot& b, const form_point& to, int32_t depth, form_ring& out );

	double form_line_apart ( const form_point& point, const form_point& a, const form_point& b );

	bool form_quilt_spread ( const form_quilt& one, const stock::list < double >& values, int32_t width, const form_spot& at, double* out );

}