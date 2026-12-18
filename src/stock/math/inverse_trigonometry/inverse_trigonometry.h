#pragma once

#include "stock/math/double_double/double_double.h"

namespace stock {

	double_double atan_unit ( double_double ratio );

	double_double atan_ratio ( double_double above, double_double beside );

	float atan ( float value );

	double atan ( double value );

	float atan2 ( float y, float x );

	double atan2 ( double y, double x );

	float asin ( float value );

	double asin ( double value );

	float acos ( float value );

	double acos ( double value );

}