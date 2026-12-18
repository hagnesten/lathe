#pragma once

#include "stock/math/double_double/double_double.h"

namespace stock {

	double_double exp_reduced ( double_double reduced, int32_t steps, int32_t& exponent );

	double_double exp_parts ( double high, double low, int32_t& exponent );

	double_double log_parts ( double value, int32_t& exponent );

	double_double log_full ( double value );

	float exp ( float value );

	double exp ( double value );

	float exp2 ( float value );

	double exp2 ( double value );

	float log ( float value );

	double log ( double value );

	float log2 ( float value );

	double log2 ( double value );

	float log10 ( float value );

	double log10 ( double value );

	float pow ( float base, float power );

	double pow ( double base, double power );

}