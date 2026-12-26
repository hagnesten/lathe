#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/forms/space/space.h"

#define FORM_DEGREE_MOST 25
#define FORM_POLES_MOST 1048576
#define FORM_WALK_DEPTH 12
#define FORM_WALK_POINTS 65536
#define FORM_WALK_PIECES 4096
#define FORM_TURN_STEP 0.2617993877991494
#define FORM_WHOLE_TURN 6.283185307179586
#define FORM_SEARCH_STEPS 24
#define FORM_ROUND_SHARE 0.001

namespace models {

	enum struct form_curve_kind : uint8_t {

		LINE,
		ELLIPSE,
		PARABOLA,
		HYPERBOLA,
		SPLINE,
		CHAIN

	};

	struct form_spline {

		int32_t degree = 0;
		stock::list < double > knots;
		stock::list < form_point > poles;
		stock::list < double > weights;

	};

	struct form_basis {

		int32_t first = 0;
		double value [ FORM_DEGREE_MOST + 1 ] = { };
		double slope [ FORM_DEGREE_MOST + 1 ] = { };

	};

	struct form_curve {

		form_curve_kind kind = form_curve_kind::LINE;
		form_frame frame;
		double wide = 1.0;
		double tall = 1.0;
		form_spline spline;
		bool closed = false;

	};

	bool form_knots_fine ( const stock::list < double >& knots, int32_t degree, int32_t poles );

	void form_basis_at ( const stock::list < double >& knots, int32_t degree, int32_t poles, double at, form_basis& out );

	bool form_curve_fine ( const form_curve& one );

	void form_curve_range ( const form_curve& one, double& first, double& last );

	double form_curve_turn ( const form_curve& one );

	form_point form_curve_at ( const form_curve& one, double at );

	double form_curve_find ( const form_curve& one, const form_point& point );

	void form_curve_stops ( const form_curve& one, double first, double last, int32_t pieces, stock::list < double >& out );

	void form_curve_walk ( const form_curve& one, double first, double last, double reach, stock::list < form_point >& out );

	void form_curve_split ( const form_curve& one, double first, double last, const form_point& a, const form_point& b, double reach, int32_t depth, stock::list < form_point >& out );

}