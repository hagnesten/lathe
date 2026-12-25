#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/forms/space/space.h"
#include "models/forms/curves/curves.h"

#define FORM_LOOKS_SIDE 48
#define FORM_QUARTER_TURN 1.5707963267948966
#define FORM_AXIS_NEAR 1.0e-7
#define FORM_NUDGES 4

namespace models {

	enum struct form_surface_kind : uint8_t {

		PLANE,
		CYLINDER,
		CONE,
		SPHERE,
		TORUS,
		SPLINE,
		DRAWN,
		SPUN

	};

	struct form_spot {

		double u = 0.0;
		double v = 0.0;

	};

	struct form_touch {

		form_point point;
		form_point along;
		form_point across;
		form_point normal;

	};

	struct form_surface {

		form_surface_kind kind = form_surface_kind::PLANE;
		form_frame frame;
		double wide = 1.0;
		double tall = 0.0;
		int32_t degrees [ 2 ] = { 0, 0 };
		int32_t counts [ 2 ] = { 0, 0 };
		stock::list < double > knots [ 2 ];
		stock::list < form_point > poles;
		stock::list < double > weights;
		form_curve curve;
		form_point draw;
		double turns [ 2 ] = { 0.0, 0.0 };
		double lows [ 2 ] = { 0.0, 0.0 };
		double highs [ 2 ] = { 0.0, 0.0 };
		bool bounded [ 2 ] = { false, false };
		bool pinched [ 4 ] = { false, false, false, false };
		stock::list < form_point > looks;
		double size = 0.0;

	};

	bool form_surface_ready ( form_surface& one );

	void form_surface_ends ( form_surface& one );

	void form_surface_at ( const form_surface& one, const form_spot& at, form_touch& out );

	void form_surface_spline_at ( const form_surface& one, const form_spot& at, form_touch& out );

	bool form_surface_spline_faces ( const form_surface& one, const form_spot& at, form_touch& out );

	form_spot form_surface_find ( const form_surface& one, const form_point& point, const form_spot* near );

	form_spot form_surface_search ( const form_surface& one, const form_point& point, const form_spot* near );

	form_spot form_surface_close_in ( const form_surface& one, const form_point& point, form_spot from, double& apart );

	bool form_surface_pinch ( const form_surface& one, const form_point& point, const form_spot& at, double reach, int32_t& side );

	double form_near_turn ( double value, double near, double turn );

}