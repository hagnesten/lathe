#pragma once

#include "stock/essentials/integers/integers.h"

#define FORM_TINY 1.0e-12

namespace models {

	struct form_point {

		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

	};

	struct form_frame {

		form_point along = { 1.0, 0.0, 0.0 };
		form_point across = { 0.0, 1.0, 0.0 };
		form_point up = { 0.0, 0.0, 1.0 };
		form_point origin;

	};

	form_point form_add ( const form_point& a, const form_point& b, double by = 1.0 );

	form_point form_scaled ( const form_point& a, double by );

	form_point form_cross ( const form_point& a, const form_point& b );

	double form_dot ( const form_point& a, const form_point& b );

	double form_length ( const form_point& a );

	double form_apart ( const form_point& a, const form_point& b );

	bool form_finite ( const form_point& a );

	form_point form_unit ( const form_point& a );

	form_point form_side_of ( const form_point& up );

	form_point form_turned ( const form_frame& frame, const form_point& way );

	form_point form_placed ( const form_frame& frame, const form_point& point );

	form_point form_local ( const form_frame& frame, const form_point& point );

	form_frame form_inside ( const form_frame& outer, const form_frame& inner );

	form_frame form_undone ( const form_frame& frame );

	form_frame form_axes ( const form_point& origin, const form_point& up, const form_point& ahead );

	double form_handed ( const form_frame& frame );

	form_point form_spun ( const form_point& point, const form_point& origin, const form_point& axis, double angle );

}