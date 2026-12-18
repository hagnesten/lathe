#pragma once

#include "stock/math/double_double/double_double.h"

namespace stock {

	void hyperbolic_parts ( double size, double_double& grow, double_double& shrink );

	float sinh ( float value );

	double sinh ( double value );

	float cosh ( float value );

	double cosh ( double value );

	float tanh ( float value );

	double tanh ( double value );

}